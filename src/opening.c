#include "opening.h"
#include "audio.h"
#include "diagnostic.h"
#include "dos.h"
#include "draw.h"
#include "opening_shots.h"
#include "title_logo.h"
#include "game.h"
#include "../out/opening_palette.h"

extern const u8 g_Font_MGL_Sample6[];

#define BUFFER_SIZE 512
static u8 g_Buffer[BUFFER_SIZE];

bool LoadSC5(const c8* filename)
{
	u8 handle = DOS_FOpen(filename, O_RDONLY);
	u16 vramAddr = 0;
	u16 remaining = 27136;
	bool success = FALSE;

	if (handle == 0xFF)
		return FALSE;
	if (DOS_FRead(handle, g_Buffer, 7) != 7 ||
		g_Buffer[0] != 0xFE || g_Buffer[1] != 0 || g_Buffer[2] != 0 ||
		((u16)g_Buffer[3] | ((u16)g_Buffer[4] << 8)) < 27135)
		goto done;

	while (remaining)
	{
		u16 count = remaining > BUFFER_SIZE ? BUFFER_SIZE : remaining;
		if (DOS_FRead(handle, g_Buffer, count) != count)
			goto done;
		VDP_WriteVRAM_128K(g_Buffer, vramAddr, 0, count);
		vramAddr += count;
		remaining -= count;
	}
	success = TRUE;
done:
	if (DOS_FClose(handle) != DOS_ERR_NONE)
		success = FALSE;
	return success;
}

static void title_line(u16 x, u16 y, const c8* message)
{
	Print_SetPosition(x, y);
	while (*message)
	{
		if (*message == ' ')
			Print_Space();
		else
			Print_DrawChar(*message);
		++message;
	}
}

static void title_text(u16 x, u16 y, const c8* message)
{
	Print_SetColor(OPENING_BLACK, OPENING_BLACK);
	title_line(x + 1, y + 1, message);
	Print_SetColor(OPENING_WHITE, OPENING_BLACK);
	title_line(x, y, message);
}

static bool show_title(Language language)
{
	if (!TitleLogo_Draw(OPENING_BLACK, OPENING_ACCENT))
		return FALSE;
	Print_SetBitmapFont(g_Font_MGL_Sample6);
	Print_SetMode(PRINT_MODE_BITMAP_TRANS);
	title_text(language == LANGUAGE_ENGLISH ? 44 : 41, 20,
		language == LANGUAGE_ENGLISH ? "Program by Wilson F. Martins" : "Programa de Wilson F. Martins");
	title_text(language == LANGUAGE_ENGLISH ? 35 : 32, 30,
		language == LANGUAGE_ENGLISH ? "Remake by Wilson \"Barney\" Pilon" : "Remake por Wilson \"Barney\" Pilon");
	Draw_FillBox(language == LANGUAGE_ENGLISH ? 60 : 72, 92,
		language == LANGUAGE_ENGLISH ? 196 : 184, 104, OPENING_BLACK, VDP_OP_IMP);
	title_text(language == LANGUAGE_ENGLISH ? 65 : 77, 94,
		language == LANGUAGE_ENGLISH ? "THE IMPOSSIBLE ESCAPE" : "A FUGA IMPOSSIVEL");
	Draw_FillBox(35, 181, 222, 195, OPENING_BLACK, VDP_OP_IMP);
	Draw_LineH(35, 222, 181, OPENING_ACCENT, VDP_OP_IMP);
	Draw_LineH(35, 222, 195, OPENING_ACCENT, VDP_OP_IMP);
	title_text(language == LANGUAGE_ENGLISH ? 62 : 47, 184,
		language == LANGUAGE_ENGLISH ? "Press [SPACE] to start" : "Tecle [ESPACO] para comecar");
	VDP_CommandWait();
	return TRUE;
}

static void show_opening_audio_error(Language language, AudioError error)
{
	const c8* message;
	if (error == AUDIO_ERROR_OPEN)
		message = language == LANGUAGE_ENGLISH ?
			"CHECK OPENING.MUS" : "VERIFIQUE OPENING.MUS";
	else if (error == AUDIO_ERROR_IO)
		message = language == LANGUAGE_ENGLISH ?
			"OPENING MUSIC READ ERROR" : "ERRO AO LER MUSICA";
	else if (error == AUDIO_ERROR_CAPACITY)
		message = language == LANGUAGE_ENGLISH ?
			"OPENING MUSIC TOO LARGE" : "MUSICA GRANDE DEMAIS";
	else
		message = language == LANGUAGE_ENGLISH ?
			"INVALID OPENING MUSIC DATA" : "DADOS DA MUSICA INVALIDOS";
	Print_SetColor(OPENING_ACCENT, OPENING_BLACK);
	Print_SetPosition(50, 168);
	Print_DrawText(message);
	VDP_CommandWait();
}

static void update_title_music(Language language, bool* error_reported)
{
	Audio_Update();
	if (!*error_reported && Audio_GetError() != AUDIO_ERROR_NONE)
	{
		show_opening_audio_error(language, Audio_GetError());
		*error_reported = TRUE;
	}
}

u8 Opening_Show(Language language)
{
	bool audio_error_reported = FALSE;
	VDP_EnableDisplay(FALSE);
	if (!LoadSC5("ALCATRAZ.SC5"))
	{
		VDP_SetPalette(g_diagnostic_palette);
		VDP_CommandHMMV(0, 0, 256, 212, 0x00);
		Print_SetColor(4, 0);
		Print_SetPosition(20, 80);
		Print_DrawText(language == LANGUAGE_ENGLISH ? "ERROR READING ALCATRAZ.SC5" : "ERRO AO LER ALCATRAZ.SC5");
		Print_SetPosition(20, 96);
		Print_DrawText(language == LANGUAGE_ENGLISH ? "ESC: EXIT" : "ESC: SAIR");
		VDP_EnableDisplay(TRUE);
		while (!Keyboard_IsKeyPressed(KEY_ESC))
			Halt();
		return OPENING_ERROR;
	}
	VDP_SetPalette(g_opening_palette);
	/* Keep clean text bands in the off-screen page at y + 256. */
	VDP_CommandHMMM(0, 20, 0, 276, 256, 19);
	VDP_CommandHMMM(0, 181, 0, 437, 256, 15);
	VDP_CommandWait();
	VDP_EnableDisplay(TRUE);
	if (!show_title(language))
		return OPENING_EXIT;
	Audio_Initialize();
	VDP_CommandHMMM(35, 166, 35, 422, 188, 12);
	VDP_CommandWait();
	Draw_FillBox(35, 166, 222, 177, OPENING_BLACK, VDP_OP_IMP);
	VDP_CommandWait();
	Print_SetColor(OPENING_WHITE, OPENING_BLACK);
	Print_SetPosition(50, 168);
	Print_DrawText(language == LANGUAGE_ENGLISH ?
		"LOADING MUSIC..." : "CARREGANDO MUSICA...");
	VDP_CommandWait();
	if (!Audio_PlayMusic("OPENING.MUS", TRUE) ||
		!Audio_CacheMusic(g_Buffer, sizeof(g_Buffer)))
	{
		VDP_CommandHMMM(35, 422, 35, 166, 188, 12);
		VDP_CommandWait();
		show_opening_audio_error(language, Audio_GetError());
		audio_error_reported = TRUE;
	}
	else
	{
		VDP_CommandHMMM(35, 422, 35, 166, 188, 12);
		VDP_CommandWait();
	}
	while (Keyboard_IsKeyPressed(KEY_SPACE) && !Keyboard_IsKeyPressed(KEY_ESC))
	{
		update_title_music(language, &audio_error_reported);
		Halt();
	}
	while (!Keyboard_IsKeyPressed(KEY_SPACE) && !Keyboard_IsKeyPressed(KEY_ESC))
	{
		update_title_music(language, &audio_error_reported);
		Halt();
	}
	Audio_StopMusic();
	if (Keyboard_IsKeyPressed(KEY_ESC))
	{
		Audio_Shutdown();
		return OPENING_EXIT;
	}
	VDP_CommandHMMM(0, 276, 0, 20, 256, 19);
	VDP_CommandHMMM(0, 437, 0, 181, 256, 15);
	VDP_CommandWait();
	if (OpeningShots_Play())
	{
		Audio_Shutdown();
		if (Game_Run(language))
			return OPENING_REBOOT;
	}
	else
		Audio_Shutdown();
	return OPENING_EXIT;
}
