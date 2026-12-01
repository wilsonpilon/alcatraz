import shutil
import subprocess
import tempfile
import unittest
from pathlib import Path


ROOT = Path(__file__).resolve().parent.parent


@unittest.skipUnless(shutil.which("gcc"), "gcc required to test the audio player")
class AudioFormatTest(unittest.TestCase):
    def test_v1_header_streaming_and_malformed_tracks(self):
        with tempfile.TemporaryDirectory(prefix="alcatraz-audio-") as directory:
            work = Path(directory)
            (work / "msxgl.h").write_text(
                "#include <stdint.h>\n"
                "typedef uint8_t u8;\ntypedef uint16_t u16;\n"
                "typedef uint32_t u32;\ntypedef int32_t i32;\n"
                "typedef char c8;\ntypedef uint8_t bool;\n"
                "#define TRUE 1\n#define FALSE 0\n",
                encoding="ascii",
            )
            (work / "dos.h").write_text(
                '#include "msxgl.h"\n'
                "#define HANDLE_INVALID 0xFF\n#define O_RDONLY 1\n"
                "#define DOS_SUCCESS 0\n#define SEEK_SET 0\n#define SEEK_END 2\n"
                "u8 DOS_FOpen(const c8*, u8);\n"
                "u16 DOS_FRead(u8, void*, u16);\n"
                "u8 DOS_FClose(u8);\n"
                "u32 DOS_FSeek(u8, i32, u8);\nu8 DOS_GetLastError(void);\n",
                encoding="ascii",
            )
            (work / "psg.h").write_text(
                '#include "msxgl.h"\n'
                "#define PSG_REG_TONE_C 4\n#define PSG_REG_TONEC_C 5\n"
                "#define PSG_REG_MIXER 7\n#define PSG_REG_AMP_A 8\n"
                "#define PSG_REG_AMP_B 9\n#define PSG_REG_AMP_C 10\n"
                "#define PSG_REG_IO_PORT_B 15\n"
                "#define PSG_F_TC 0x04\n#define PSG_F_NC 0x20\n"
                "#define PSG_F_IA 0x40\n#define PSG_F_IB 0x80\n"
                "u8 PSG_GetRegister(u8);\nvoid PSG_SetRegister(u8, u8);\n",
                encoding="ascii",
            )
            (work / "msx-music.h").write_text(
                '#include "msxgl.h"\n'
                "#define MSXMUSIC_REG_RHYTHM 0x0E\n"
                "#define MSXMUSIC_REG_FREQ_9 0x18\n"
                "#define MSXMUSIC_REG_CTRL_1 0x20\n"
                "#define MSXMUSIC_REG_CTRL_9 0x28\n"
                "#define MSXMUSIC_REG_INST_9 0x38\n"
                "void MSXMusic_SetRegister(u8, u8);\n",
                encoding="ascii",
            )
            (work / "vdp.h").write_text(
                '#include "msxgl.h"\n'
                "void VDP_ReadVRAM_128K(u16, u8, u8*, u16);\n"
                "void VDP_WriteVRAM_128K(const u8*, u16, u8, u16);\n",
                encoding="ascii",
            )
            (work / "test.c").write_text(
                r"""
#include <string.h>
#include "audio.h"
#include "dos.h"
#include "psg.h"

static u8 file_data[6000];
static u16 file_size;
static u16 file_position;
static u8 file_open;
static u8 last_error;
static u8 psg[16];
static u8 fm[64];
static u16 psg_writes;
static u16 fm_writes;
static u16 file_reads;
static u16 file_seeks;
static u8 fail_read;
static u8 vram[32768];

u8 DOS_FOpen(const c8* path, u8 mode)
{
    (void)path;
    (void)mode;
    file_open = 1;
    file_position = 0;
    last_error = DOS_SUCCESS;
    return 1;
}

u16 DOS_FRead(u8 handle, void* buffer, u16 count)
{
    u16 available;
    ++file_reads;
    if (fail_read)
        return 0xFFFF;
    if (handle != 1 || !file_open)
        return 0xFFFF;
    available = file_size - file_position;
    if (count > available)
        count = available;
    memcpy(buffer, file_data + file_position, count);
    file_position += count;
    return count;
}

u8 DOS_FClose(u8 handle)
{
    if (handle != 1 || !file_open)
        return 1;
    file_open = 0;
    return DOS_SUCCESS;
}

u32 DOS_FSeek(u8 handle, i32 offset, u8 mode)
{
    i32 position;
    ++file_seeks;
    if (handle != 1 || !file_open)
    {
        last_error = 1;
        return 0xFFFFFFFFUL;
    }
    position = mode == SEEK_END ? (i32)file_size + offset : offset;
    if (position < 0 || position > (i32)sizeof(file_data))
    {
        last_error = 1;
        return 0xFFFFFFFFUL;
    }
    file_position = (u16)position;
    last_error = DOS_SUCCESS;
    return (u32)position;
}

u8 DOS_GetLastError(void) { return last_error; }
u8 PSG_GetRegister(u8 reg) { return psg[reg]; }
void PSG_SetRegister(u8 reg, u8 value) { psg[reg] = value; ++psg_writes; }
void MSXMusic_SetRegister(u8 reg, u8 value) { fm[reg] = value; ++fm_writes; }
void VDP_ReadVRAM_128K(u16 addr, u8 bank, u8* dest, u16 count)
{
    (void)bank;
    memcpy(dest, vram + addr, count);
}
void VDP_WriteVRAM_128K(const u8* src, u16 addr, u8 bank, u16 count)
{
    (void)bank;
    memcpy(vram + addr, src, count);
}

static void reset_player(void)
{
    Audio_StopMusic();
    memset(psg, 0, sizeof(psg));
    memset(fm, 0, sizeof(fm));
    psg[PSG_REG_MIXER] = PSG_F_IA | PSG_F_IB;
    Audio_Initialize();
    psg_writes = 0;
    fm_writes = 0;
    fail_read = 0;
}

static void make_track(const u8* events, u16 size)
{
    memcpy(file_data, "ALCM", 4);
    file_data[4] = 1;
    file_data[5] = 0;
    file_data[6] = (u8)size;
    file_data[7] = (u8)(size >> 8);
    if (size)
        memcpy(file_data + 8, events, size);
    file_size = size + 8;
}

static int rejected_at_open(void)
{
    reset_player();
    if (Audio_PlayMusic("track.mus", FALSE))
        return 1;
    return Audio_GetError() == AUDIO_ERROR_FORMAT ? 0 : 2;
}

static int rejected_during_playback(const u8* events, u16 size)
{
    reset_player();
    make_track(events, size);
    if (!Audio_PlayMusic("track.mus", FALSE))
        return 1;
    Audio_Update();
    return Audio_GetError() == AUDIO_ERROR_FORMAT ? 0 : 2;
}

int main(void)
{
    static const u8 valid[] = { 1, 0, 0x55, 0, 1, 1, 1, 0x33, 0xFF };
    static const u8 loop[] = { 1, 0, 0x66, 0xFF };
    static const u8 early_end[] = { 0xFF, 0 };
    static const u8 invalid_opcode[] = { 3, 0xFF };
    static const u8 zero_wait[] = { 0, 0, 0xFF };
    static const u8 missing_end[] = { 1, 0, 0x44 };
    static const u8 incomplete_event[] = { 1, 0 };
    static const u8 psg_effect_channel[] = { 1, 4, 0, 0xFF };
    static const u8 psg_mixer[] = { 1, 7, 0, 0xFF };
    static const u8 fm_effect_channel[] = { 2, 0x18, 0, 0xFF };
    static const u8 music_with_noise[] = {
        1, 6, 17, 1, 7, 0x12, 2, 0x20, 0x15,
        1, 0, 0x44, 0, 1, 1, 0, 0x55, 0, 1, 0xFF
    };
    u8 many_events[100];
    u8 cached_events[166];
    u8 cache_buffer[80];
    u8 i;
    u16 reads_before, seeks_before;

    Audio_Initialize();
    make_track(valid, sizeof(valid));
    if (!Audio_PlayMusic("track.mus", FALSE))
        return 1;
    Audio_Update();
    if (psg[0] != 0x55 || Audio_GetError() != AUDIO_ERROR_NONE)
        return 2;
    Audio_Update();
    if (psg[1] != 0x33 || Audio_GetError() != AUDIO_ERROR_NONE)
        return 3;

    reset_player();
    make_track(loop, sizeof(loop));
    if (!Audio_PlayMusic("track.mus", TRUE))
        return 4;
    Audio_Update();
    if (psg[0] != 0x66 || psg_writes < 2 ||
        Audio_GetError() != AUDIO_ERROR_NONE)
        return 5;

    reset_player();
    make_track(valid, sizeof(valid));
    file_data[0] = 'X';
    if (rejected_at_open())
        return 6;

    reset_player();
    make_track(valid, sizeof(valid));
    file_data[4] = 2;
    if (rejected_at_open())
        return 7;

    reset_player();
    make_track(valid, sizeof(valid));
    file_data[5] = 1;
    if (rejected_at_open())
        return 8;

    reset_player();
    make_track(valid, sizeof(valid));
    file_data[file_size++] = 0;
    if (rejected_at_open())
        return 9;

    reset_player();
    make_track(NULL, 0);
    if (rejected_at_open())
        return 10;

    reset_player();
    make_track(valid, sizeof(valid));
    file_size = 4;
    if (rejected_at_open())
        return 11;

    reset_player();
    make_track(valid, sizeof(valid));
    --file_size;
    if (rejected_at_open())
        return 12;

    if (rejected_during_playback(early_end, sizeof(early_end)))
        return 13;
    if (rejected_during_playback(invalid_opcode, sizeof(invalid_opcode)))
        return 14;
    if (rejected_during_playback(zero_wait, sizeof(zero_wait)))
        return 15;
    if (rejected_during_playback(missing_end, sizeof(missing_end)))
        return 16;
    if (rejected_during_playback(incomplete_event, sizeof(incomplete_event)))
        return 17;
    if (rejected_during_playback(psg_effect_channel, sizeof(psg_effect_channel)))
        return 18;
    if (rejected_during_playback(fm_effect_channel, sizeof(fm_effect_channel)))
        return 19;

    reset_player();
    make_track(psg_mixer, sizeof(psg_mixer));
    if (!Audio_PlayMusic("track.mus", FALSE))
        return 20;
    Audio_Update();
    if ((psg[PSG_REG_MIXER] &
        (PSG_F_TC | PSG_F_NC | PSG_F_IA | PSG_F_IB)) !=
        (PSG_F_TC | PSG_F_NC | PSG_F_IA | PSG_F_IB))
        return 21;

    for (i = 0; i < 33; ++i)
    {
        many_events[i * 3] = 1;
        many_events[i * 3 + 1] = 0;
        many_events[i * 3 + 2] = i;
    }
    many_events[99] = 0xFF;
    reset_player();
    make_track(many_events, sizeof(many_events));
    if (!Audio_PlayMusic("track.mus", FALSE))
        return 22;
    Audio_Update();
    if (Audio_GetError() != AUDIO_ERROR_NONE)
        return 23;
    Audio_Update();
    if (Audio_GetError() != AUDIO_ERROR_NONE || psg[0] != 32)
        return 24;

    for (i = 0; i < 33; ++i)
    {
        cached_events[i * 5] = 1;
        cached_events[i * 5 + 1] = 0;
        cached_events[i * 5 + 2] = i;
        cached_events[i * 5 + 3] = 0;
        cached_events[i * 5 + 4] = 1;
    }
    cached_events[165] = 0xFF;
    reset_player();
    make_track(cached_events, sizeof(cached_events));
    if (!Audio_PlayMusic("track.mus", TRUE) ||
        !Audio_CacheMusic(cache_buffer, sizeof(cache_buffer)) || file_open)
        return 25;
    reads_before = file_reads;
    seeks_before = file_seeks;
    for (i = 0; i < 70; ++i)
    {
        Audio_Update();
        if (psg[0] != i % 33 || Audio_GetError() != AUDIO_ERROR_NONE)
            return 26;
    }
    if (file_reads != reads_before || file_seeks != seeks_before)
        return 27;

    reset_player();
    make_track(valid, sizeof(valid));
    if (!Audio_PlayMusic("track.mus", TRUE))
        return 28;
    fail_read = 1;
    if (Audio_CacheMusic(cache_buffer, sizeof(cache_buffer)) ||
        Audio_GetError() != AUDIO_ERROR_IO || file_open)
        return 29;

    reset_player();
    make_track(NULL, 0);
    file_data[6] = 1;
    file_data[7] = 22;
    file_size = 8 + 5633;
    if (!Audio_PlayMusic("track.mus", TRUE))
        return 30;
    if (Audio_CacheMusic(cache_buffer, sizeof(cache_buffer)) ||
        Audio_GetError() != AUDIO_ERROR_CAPACITY || file_open)
        return 31;

    reset_player();
    psg[6] = 17;
    psg[PSG_REG_MIXER] = PSG_F_IA | PSG_F_IB | 0x12;
    fm[0x20] = 0x15;
    Audio_PlayEffect(AUDIO_EFFECT_STEP);
    if (((u16)psg[5] << 8 | psg[4]) < 500 || !psg[10] || !(fm[0x28] & 0x10))
        return 32;
    for (i = 0; i < 12; ++i) Audio_Update();
    if (psg[10] || (fm[0x28] & 0x10))
        return 33;
    Audio_PlayEffect(AUDIO_EFFECT_TAKE);
    if (!psg[10] || !(fm[0x28] & 0x10))
        return 47;
    for (i = 0; i < 4; ++i) Audio_Update();
    if (psg[10] || (fm[0x28] & 0x10))
        return 34;
    Audio_PlayEffect(AUDIO_EFFECT_DROP);
    if (!psg[10] || !(fm[0x28] & 0x10))
        return 48;
    for (i = 0; i < 6; ++i) Audio_Update();
    if (psg[10] || (fm[0x28] & 0x10))
        return 35;
    Audio_PlayEffect(AUDIO_EFFECT_CONNECT);
    if (!psg[10] || !(fm[0x28] & 0x10))
        return 49;
    for (i = 0; i < 2; ++i) Audio_Update();
    if (psg[10] || (fm[0x28] & 0x10))
        return 36;

    Audio_SetSawMotor(TRUE);
    for (i = 0; i < 100; ++i) Audio_Update();
    if (!psg[10] || !(fm[0x28] & 0x10))
        return 37;
    Audio_PlayEffect(AUDIO_EFFECT_CUT);
    if (psg[4] != 200 || psg[5] != 0 || psg[10] != 7)
        return 50;
    Audio_Update();
    Audio_Update();
    if (psg[4] != 4 || psg[5] != 1)
        return 51;
    for (i = 0; i < 22; ++i) Audio_Update();
    if (psg[10] != 5 || !(fm[0x28] & 0x10))
        return 38;
    Audio_PlayEffect(AUDIO_EFFECT_TAKE);
    for (i = 0; i < 4; ++i) Audio_Update();
    if (psg[10] != 5 || !(fm[0x28] & 0x10))
        return 39;
    Audio_PlayEffect(AUDIO_EFFECT_CUT);
    Audio_SetSawMotor(FALSE);
    if (psg[10] || (fm[0x28] & 0x10))
        return 40;
    if (psg[6] != 17 || (psg[PSG_REG_MIXER] & ~(PSG_F_TC | PSG_F_NC)) !=
        (PSG_F_IA | PSG_F_IB | 0x12) || fm[0x20] != 0x15)
        return 42;
    Audio_SetSawMotor(TRUE);
    Audio_Shutdown();
    Audio_Update();
    if (psg[10] || (fm[0x28] & 0x10))
        return 41;

    reset_player();
    make_track(music_with_noise, sizeof(music_with_noise));
    if (!Audio_PlayMusic("track.mus", TRUE))
        return 43;
    Audio_Update();
    Audio_SetSawMotor(TRUE);
    Audio_PlayEffect(AUDIO_EFFECT_CUT);
    for (i = 0; i < 50; ++i)
    {
        Audio_Update();
        if (psg[6] != 17 || fm[0x20] != 0x15 ||
            (psg[PSG_REG_MIXER] & ~(PSG_F_TC | PSG_F_NC)) !=
            (PSG_F_IA | PSG_F_IB | 0x12))
            return 44;
    }
    if (psg[10] != 5 || !(fm[0x28] & 0x10) ||
        (psg[0] != 0x44 && psg[0] != 0x55))
        return 45;
    Audio_SetSawMotor(FALSE);
    if (psg[10] || (fm[0x28] & 0x10) || fm[0x20] != 0x15)
        return 46;

    for (i = AUDIO_EFFECT_GATE; i <= AUDIO_EFFECT_TALK; ++i)
    {
        static const u16 initial_periods[] = {700, 300, 220, 460, 430};
        u8 tick;
        u8 duration = (i == AUDIO_EFFECT_GATE || i == AUDIO_EFFECT_TALK) ? 24 : 12;
        Audio_SetSawMotor(TRUE);
        Audio_PlayEffect((AudioEffect)i);
        if (!psg[10] || !(fm[0x28] & 0x10) ||
            (((u16)psg[5] << 8) | psg[4]) != initial_periods[i - AUDIO_EFFECT_GATE])
            return 52;
        for (tick = 1; tick <= duration; ++tick)
        {
            Audio_Update();
            if (psg[6] != 17 || fm[0x20] != 0x15 ||
                (psg[PSG_REG_MIXER] & ~(PSG_F_TC | PSG_F_NC)) !=
                (PSG_F_IA | PSG_F_IB | 0x12))
                return 53;
            if (i == AUDIO_EFFECT_TALK && tick == 3 &&
                (psg[10] || (fm[0x28] & 0x10)))
                return 54;
            if (i == AUDIO_EFFECT_TALK && tick == 6 &&
                (!psg[10] || !(fm[0x28] & 0x10)))
                return 55;
            if (i != AUDIO_EFFECT_TALK && tick == 3 &&
                (((u16)psg[5] << 8) | psg[4]) == initial_periods[i - AUDIO_EFFECT_GATE])
                return 58;
        }
        if (psg[10] != 5 || !(fm[0x28] & 0x10)) return 56;
        Audio_SetSawMotor(FALSE);
        if (psg[10] || (fm[0x28] & 0x10)) return 57;
    }
    return 0;
}
""",
                encoding="ascii",
            )
            binary = work / "test-audio.exe"
            subprocess.run(
                [
                    "gcc", "-std=c99", "-Wall", "-Wextra", "-Werror",
                    "-I", str(work), "-I", str(ROOT / "src"),
                    str(ROOT / "src" / "audio.c"), str(work / "test.c"),
                    "-o", str(binary),
                ],
                check=True,
            )
            subprocess.run([str(binary)], check=True, cwd=work)


if __name__ == "__main__":
    unittest.main()
