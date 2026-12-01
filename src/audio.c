#include "audio.h"
#include "dos.h"
#include "msx-music.h"
#include "psg.h"
#include "vdp.h"

#define AUDIO_FILE_HEADER_SIZE 8
#define AUDIO_FILE_VERSION 1
#define AUDIO_BUFFER_SIZE 64
#define AUDIO_COMMAND_BUDGET 32
#define AUDIO_CACHE_START 27136
#define AUDIO_CACHE_SIZE 5632

enum
{
	AUDIO_CMD_WAIT,
	AUDIO_CMD_PSG,
	AUDIO_CMD_FM,
	AUDIO_CMD_END = 0xFF
};

enum
{
	AUDIO_FX_NONE,
	AUDIO_FX_STEP,
	AUDIO_FX_DEATH,
	AUDIO_FX_ESCAPE,
	AUDIO_FX_TAKE,
	AUDIO_FX_DROP,
	AUDIO_FX_CONNECT,
	AUDIO_FX_CUT,
	AUDIO_FX_GATE,
	AUDIO_FX_THROW,
	AUDIO_FX_TEAR,
	AUDIO_FX_TIE,
	AUDIO_FX_TALK
};

static u8 g_music_handle = HANDLE_INVALID;
static u8 g_music_buffer[AUDIO_BUFFER_SIZE];
static u8 g_music_index;
static u8 g_music_size;
static u16 g_music_data_size;
static u16 g_music_remaining;
static u16 g_music_cache_position;
static bool g_music_cached;
static u8 g_music_wait;
static bool g_music_loop;
static AudioError g_audio_error;
static u8 g_effect;
static u8 g_effect_age;
static u8 g_effect_phase;
static bool g_saw_motor;
static u8 g_motor_age;

static void release_music_channels(void)
{
	u8 channel;
	PSG_SetRegister(PSG_REG_AMP_A, 0);
	PSG_SetRegister(PSG_REG_AMP_B, 0);
	for (channel = 0; channel < 8; ++channel)
		MSXMusic_SetRegister(MSXMUSIC_REG_CTRL_1 + channel, 0);
}

static void release_effect_channels(void)
{
	u8 mixer = PSG_GetRegister(PSG_REG_MIXER);
	PSG_SetRegister(PSG_REG_AMP_C, 0);
	PSG_SetRegister(PSG_REG_MIXER, mixer | PSG_F_TC | PSG_F_NC);
	MSXMusic_SetRegister(MSXMUSIC_REG_CTRL_9, 0);
	MSXMusic_SetRegister(MSXMUSIC_REG_INST_9, 0x1F);
	g_effect = AUDIO_FX_NONE;
}

static void close_music_file(void)
{
	if (g_music_handle != HANDLE_INVALID)
	{
		u8 error = DOS_FClose(g_music_handle);
		g_music_handle = HANDLE_INVALID;
		if (error != DOS_SUCCESS && g_audio_error == AUDIO_ERROR_NONE)
			g_audio_error = AUDIO_ERROR_IO;
	}
	g_music_index = 0;
	g_music_size = 0;
	g_music_data_size = 0;
	g_music_remaining = 0;
	g_music_wait = 0;
	g_music_cached = FALSE;
	g_music_cache_position = 0;
}

static void stop_with_error(AudioError error)
{
	g_audio_error = error;
	close_music_file();
	release_music_channels();
}

static bool read_byte(u8* value)
{
	if (g_music_remaining == 0)
	{
		stop_with_error(AUDIO_ERROR_FORMAT);
		return FALSE;
	}
	if (g_music_index >= g_music_size)
	{
		u16 count;
		if (g_music_cached)
		{
			count = g_music_remaining > AUDIO_BUFFER_SIZE ?
				AUDIO_BUFFER_SIZE : g_music_remaining;
			VDP_ReadVRAM_128K(AUDIO_CACHE_START + g_music_cache_position,
				0, g_music_buffer, count);
			g_music_cache_position += count;
		}
		else
			count = DOS_FRead(g_music_handle, g_music_buffer, AUDIO_BUFFER_SIZE);
		if (count == 0xFFFF)
		{
			stop_with_error(AUDIO_ERROR_IO);
			return FALSE;
		}
		if (count == 0)
		{
			stop_with_error(AUDIO_ERROR_FORMAT);
			return FALSE;
		}
		g_music_index = 0;
		g_music_size = (u8)count;
	}
	*value = g_music_buffer[g_music_index++];
	--g_music_remaining;
	return TRUE;
}

static void rewind_music(void)
{
	if (g_music_cached)
		g_music_cache_position = 0;
	else
	{
		u32 position = DOS_FSeek(g_music_handle, AUDIO_FILE_HEADER_SIZE, SEEK_SET);
		if (position != AUDIO_FILE_HEADER_SIZE ||
			DOS_GetLastError() != DOS_SUCCESS)
		{
			stop_with_error(AUDIO_ERROR_IO);
			return;
		}
	}
	g_music_index = 0;
	g_music_size = 0;
	g_music_remaining = g_music_data_size;
}

static bool write_music_register(u8 chip, u8 reg, u8 value)
{
	if (chip == AUDIO_CMD_PSG)
	{
		if (reg > PSG_REG_AMP_B || reg == PSG_REG_TONE_C ||
			reg == PSG_REG_TONEC_C)
		{
			stop_with_error(AUDIO_ERROR_FORMAT);
			return FALSE;
		}
		if (reg == PSG_REG_MIXER)
		{
			value &= ~(PSG_F_TC | PSG_F_NC | PSG_F_IA | PSG_F_IB);
			value |= PSG_GetRegister(PSG_REG_MIXER) &
				(PSG_F_TC | PSG_F_NC | PSG_F_IA | PSG_F_IB);
		}
		PSG_SetRegister(reg, value);
		return TRUE;
	}

	if (reg > 0x3F || reg == MSXMUSIC_REG_FREQ_9 ||
		reg == MSXMUSIC_REG_CTRL_9 || reg == MSXMUSIC_REG_INST_9 ||
		reg == MSXMUSIC_REG_RHYTHM)
	{
		stop_with_error(AUDIO_ERROR_FORMAT);
		return FALSE;
	}
	MSXMusic_SetRegister(reg, value);
	return TRUE;
}

static void update_music(void)
{
	u8 command, reg, value, count;

	if (g_music_handle == HANDLE_INVALID && !g_music_cached)
		return;
	if (g_music_wait && --g_music_wait)
	{
		return;
	}

	for (count = 0; count < AUDIO_COMMAND_BUDGET; ++count)
	{
		if (!read_byte(&command))
			return;
		if (command == AUDIO_CMD_WAIT)
		{
			if (!read_byte(&g_music_wait))
				return;
			if (g_music_wait == 0)
			{
				stop_with_error(AUDIO_ERROR_FORMAT);
				return;
			}
			return;
		}
		if (command == AUDIO_CMD_PSG || command == AUDIO_CMD_FM)
		{
			if (!read_byte(&reg) || !read_byte(&value))
				return;
			if (!write_music_register(command, reg, value))
				return;
			continue;
		}
		if (command == AUDIO_CMD_END)
		{
			if (g_music_remaining != 0)
			{
				stop_with_error(AUDIO_ERROR_FORMAT);
				return;
			}
			if (!g_music_loop)
			{
				Audio_StopMusic();
				return;
			}
			rewind_music();
			if (g_music_handle == HANDLE_INVALID && !g_music_cached)
				return;
			continue;
		}
		stop_with_error(AUDIO_ERROR_FORMAT);
		return;
	}
}

static void set_effect_note(u8 pitch, u8 volume)
{
	static const u8 periods[] = { 48, 36, 27, 20 };
	static const u8 fm_freq[] = { 0x80, 0xA0, 0xC0, 0xE0 };
	u8 mixer;
	u8 high;
	u16 period = periods[pitch];

	PSG_SetRegister(PSG_REG_TONE_C, (u8)period);
	PSG_SetRegister(PSG_REG_TONEC_C, (u8)(period >> 8));
	PSG_SetRegister(PSG_REG_AMP_C, volume);
	mixer = PSG_GetRegister(PSG_REG_MIXER);
	mixer &= ~PSG_F_TC;
	mixer |= PSG_F_NC;
	PSG_SetRegister(PSG_REG_MIXER, mixer);

	MSXMusic_SetRegister(MSXMUSIC_REG_INST_9, (u8)(0x10 | (15 - volume)));
	MSXMusic_SetRegister(MSXMUSIC_REG_FREQ_9, fm_freq[pitch]);
	high = (u8)(0x15 | ((fm_freq[pitch] >> 8) & 1));
	MSXMusic_SetRegister(MSXMUSIC_REG_CTRL_9, high);
}

static void set_effect_tone(u16 period, u8 volume, u8 instrument, u8 block)
{
	u8 mixer;
	PSG_SetRegister(PSG_REG_TONE_C, (u8)period);
	PSG_SetRegister(PSG_REG_TONEC_C, (u8)(period >> 8));
	PSG_SetRegister(PSG_REG_AMP_C, volume);
	mixer = PSG_GetRegister(PSG_REG_MIXER);
	PSG_SetRegister(PSG_REG_MIXER, (mixer & ~PSG_F_TC) | PSG_F_NC);
	MSXMusic_SetRegister(MSXMUSIC_REG_INST_9, (instrument << 4) | (15 - volume));
	MSXMusic_SetRegister(MSXMUSIC_REG_FREQ_9, 0x80);
	MSXMusic_SetRegister(MSXMUSIC_REG_CTRL_9, 0x11 | (block << 1));
}

static void sound_motor(void)
{
	set_effect_tone((g_motor_age & 4) ? 660 : 620, 5, 13, 1);
}

void Audio_Initialize(void)
{
	g_music_handle = HANDLE_INVALID;
	g_music_index = 0;
	g_music_size = 0;
	g_music_data_size = 0;
	g_music_remaining = 0;
	g_music_wait = 0;
	g_music_cached = FALSE;
	g_music_cache_position = 0;
	g_music_loop = FALSE;
	g_audio_error = AUDIO_ERROR_NONE;
	g_effect = AUDIO_FX_NONE;
	g_effect_age = 0;
	g_effect_phase = 0;
	g_saw_motor = FALSE;
	g_motor_age = 0;
	release_effect_channels();
	release_music_channels();
}

bool Audio_PlayMusic(const c8* path, bool loop)
{
	u8 header[AUDIO_FILE_HEADER_SIZE];
	u16 header_size;
	u16 data_size;
	u32 file_size;
	u32 position;

	g_audio_error = AUDIO_ERROR_NONE;
	Audio_StopMusic();
	if (g_audio_error != AUDIO_ERROR_NONE)
		return FALSE;
	g_music_handle = DOS_FOpen(path, O_RDONLY);
	if (g_music_handle == HANDLE_INVALID)
	{
		g_audio_error = AUDIO_ERROR_OPEN;
		return FALSE;
	}
	header_size = DOS_FRead(g_music_handle, header, AUDIO_FILE_HEADER_SIZE);
	if (header_size != AUDIO_FILE_HEADER_SIZE)
	{
		g_audio_error = header_size == 0xFFFF ?
			AUDIO_ERROR_IO : AUDIO_ERROR_FORMAT;
		close_music_file();
		return FALSE;
	}
	if (header[0] != 'A' || header[1] != 'L' ||
		header[2] != 'C' || header[3] != 'M' ||
		header[4] != AUDIO_FILE_VERSION || header[5] != 0)
	{
		g_audio_error = AUDIO_ERROR_FORMAT;
		close_music_file();
		return FALSE;
	}
	data_size = (u16)header[6] | ((u16)header[7] << 8);
	if (data_size == 0)
	{
		g_audio_error = AUDIO_ERROR_FORMAT;
		close_music_file();
		return FALSE;
	}
	file_size = DOS_FSeek(g_music_handle, 0, SEEK_END);
	if (file_size == 0xFFFFFFFFUL || DOS_GetLastError() != DOS_SUCCESS)
	{
		g_audio_error = AUDIO_ERROR_IO;
		close_music_file();
		return FALSE;
	}
	if (file_size != (u32)AUDIO_FILE_HEADER_SIZE + data_size)
	{
		g_audio_error = AUDIO_ERROR_FORMAT;
		close_music_file();
		return FALSE;
	}
	position = DOS_FSeek(g_music_handle, AUDIO_FILE_HEADER_SIZE, SEEK_SET);
	if (position != AUDIO_FILE_HEADER_SIZE ||
		DOS_GetLastError() != DOS_SUCCESS)
	{
		g_audio_error = AUDIO_ERROR_IO;
		close_music_file();
		return FALSE;
	}
	g_music_data_size = data_size;
	g_music_remaining = data_size;
	g_music_index = 0;
	g_music_size = 0;
	g_music_loop = loop;
	return TRUE;
}

bool Audio_CacheMusic(u8* buffer, u16 size)
{
	u16 position = 0;
	u16 count;
	u8 error;

	if (!buffer || !size || g_music_handle == HANDLE_INVALID || g_music_index || g_music_size ||
		g_music_remaining != g_music_data_size)
	{
		stop_with_error(AUDIO_ERROR_IO);
		return FALSE;
	}
	if (g_music_data_size > AUDIO_CACHE_SIZE)
	{
		stop_with_error(AUDIO_ERROR_CAPACITY);
		return FALSE;
	}
	while (position < g_music_data_size)
	{
		count = g_music_data_size - position;
		if (count > size)
			count = size;
		if (DOS_FRead(g_music_handle, buffer, count) != count)
		{
			stop_with_error(AUDIO_ERROR_IO);
			return FALSE;
		}
		VDP_WriteVRAM_128K(buffer, AUDIO_CACHE_START + position, 0, count);
		position += count;
	}
	error = DOS_FClose(g_music_handle);
	g_music_handle = HANDLE_INVALID;
	if (error != DOS_SUCCESS)
	{
		stop_with_error(AUDIO_ERROR_IO);
		return FALSE;
	}
	g_music_cached = TRUE;
	g_music_cache_position = 0;
	return TRUE;
}

void Audio_StopMusic(void)
{
	close_music_file();
	release_music_channels();
}

void Audio_Shutdown(void)
{
	Audio_StopMusic();
	g_saw_motor = FALSE;
	release_effect_channels();
}

void Audio_SetSawMotor(bool enabled)
{
	if (g_saw_motor == enabled)
		return;
	g_saw_motor = enabled;
	g_motor_age = 0;
	if (enabled)
	{
		if (g_effect == AUDIO_FX_NONE)
			sound_motor();
	}
	else if (g_effect == AUDIO_FX_NONE || g_effect == AUDIO_FX_CUT)
		release_effect_channels();
}

static void sound_effect(u8 phase)
{
	switch (g_effect)
	{
	case AUDIO_FX_STEP:
		set_effect_tone((phase & 1) ? 850 : 680,
			(phase & 1) ? 3 : 7, 13, 1);
		break;
	case AUDIO_FX_TAKE:
		set_effect_tone(phase ? 320 : 380, 5, 15, 3);
		break;
	case AUDIO_FX_DROP:
		set_effect_tone(phase ? 900 : 560, phase ? 3 : 8, 13, 1);
		break;
	case AUDIO_FX_CONNECT:
		set_effect_tone(300, 5, 15, 2);
		break;
	case AUDIO_FX_CUT:
		set_effect_tone((phase & 1) ? 260 : 200,
			(phase & 1) ? 5 : 7, 15, 2);
		break;
	case AUDIO_FX_GATE:
		set_effect_tone((phase & 1) ? 570 : 700, 6, 13, 1);
		break;
	case AUDIO_FX_THROW:
		set_effect_tone(300 + (u16)phase * 120, phase == 3 ? 7 : 4, 13, 1);
		break;
	case AUDIO_FX_TEAR:
		set_effect_tone((phase & 1) ? 320 : 220, 4, 15, 2);
		break;
	case AUDIO_FX_TIE:
		set_effect_tone((phase & 1) ? 610 : 460, 4, 15, 1);
		break;
	case AUDIO_FX_TALK:
		if (phase & 1)
		{
			PSG_SetRegister(PSG_REG_AMP_C, 0);
			MSXMusic_SetRegister(MSXMUSIC_REG_CTRL_9, 0);
		}
		else
			set_effect_tone((phase & 2) ? 550 : 430, 5, 6,
				(phase & 2) ? 2 : 1);
		break;
	case AUDIO_FX_DEATH:
		set_effect_note(3 - phase, 10 - phase * 2);
		break;
	case AUDIO_FX_ESCAPE:
		set_effect_note(phase, 10 - phase * 2);
		break;
	}
}

void Audio_PlayEffect(AudioEffect effect)
{
	g_effect = (u8)effect + 1;
	g_effect_age = 0;
	g_effect_phase = 0;
	MSXMusic_SetRegister(MSXMUSIC_REG_CTRL_9, 0);
	sound_effect(0);
}

static void update_effect(void)
{
	u8 phase;
	u8 duration;
	if (g_effect == AUDIO_FX_NONE)
	{
		if (g_saw_motor && !(++g_motor_age & 3))
			sound_motor();
		return;
	}
	++g_effect_age;
	switch (g_effect)
	{
	case AUDIO_FX_TAKE: duration = 4; phase = g_effect_age / 2; break;
	case AUDIO_FX_DROP: duration = 6; phase = g_effect_age / 3; break;
	case AUDIO_FX_CONNECT: duration = 2; phase = 0; break;
	case AUDIO_FX_CUT: duration = 24; phase = g_effect_age / 2; break;
	case AUDIO_FX_GATE:
	case AUDIO_FX_TALK: duration = 24; phase = g_effect_age / 3; break;
	case AUDIO_FX_TEAR: duration = 12; phase = g_effect_age / 2; break;
	default: duration = 12; phase = g_effect_age / 3; break;
	}
	if (g_effect_age >= duration)
	{
		release_effect_channels();
		if (g_saw_motor)
		{
			g_motor_age = 0;
			sound_motor();
		}
		return;
	}
	if (phase != g_effect_phase)
	{
		sound_effect(phase);
		g_effect_phase = phase;
	}
}

void Audio_Update(void)
{
	update_music();
	update_effect();
}

AudioError Audio_GetError(void)
{
	return g_audio_error;
}
