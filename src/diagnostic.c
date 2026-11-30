#include "diagnostic.h"
#include "dos_mapper.h"
#include "draw.h"
#include "msx-music.h"
#include "psg.h"
#include "font/font_mgl_sample6.h"
#include "../out/build_version.h"

enum { BLACK, NAVY, BLUE, RED, WHITE, GREY };

const u8 g_diagnostic_palette[32] = {
	0x00,0, 0x02,0, 0x04,1, 0x50,0, 0x77,7, 0x33,3,
	0x00,0, 0x00,0, 0x00,0, 0x00,0, 0x00,0, 0x00,0,
	0x00,0, 0x00,0, 0x00,0, 0x00,0
};

u8 g_mapper_ok;
u8 g_psg_ok;
u8 g_fm_ok;

static void text(u16 x, u16 y, const c8* message)
{
	Print_SetPosition(x, y);
	Print_DrawText(message);
}

static void row(u16 y, const c8* label, bool present, Language language)
{
	text(32, y, label);
	Print_SetColor(present ? WHITE : RED, NAVY);
	text(181, y, present ? "OK" : (language == LANGUAGE_ENGLISH ? "FAIL" : "FALHA"));
	Print_SetColor(WHITE, NAVY);
}

bool Diagnostic_Run(Language language)
{
	if (DOSMapper_Init())
	{
		u8 segments = DOSMapper_GetVarTable()->NumSeg;
		g_mapper_ok = segments == 0 || segments >= 32;
	}
	g_psg_ok = PSG_DetectDevice(0);
	g_fm_ok = MSXMusic_Detect() != MSXMUSIC_NOTFOUND;

	VDP_SetMode(VDP_MODE_SCREEN5);
	VDP_EnableDisplay(TRUE);
	VDP_DisableSprite();
	VDP_SetColor(BLACK);
	VDP_SetPalette(g_diagnostic_palette);
	VDP_CommandHMMV(0, 0, 256, 212, 0x00);
	Draw_FillBox(8, 8, 247, 181, NAVY, VDP_OP_IMP);
	Draw_Box(8, 8, 247, 181, BLUE, VDP_OP_IMP);
	Draw_FillBox(16, 16, 239, 42, RED, VDP_OP_IMP);
	Draw_FillBox(21, 20, 23, 38, WHITE, VDP_OP_IMP);
	Draw_FillBox(29, 20, 31, 38, WHITE, VDP_OP_IMP);
	Draw_FillBox(224, 20, 226, 38, WHITE, VDP_OP_IMP);
	Draw_FillBox(232, 20, 234, 38, WHITE, VDP_OP_IMP);
	Draw_FillBox(16, 157, 239, 172, BLUE, VDP_OP_IMP);
	Print_SetBitmapFont(g_Font_MGL_Sample6);
	Print_SetMode(PRINT_MODE_BITMAP_TRANS);
	Print_SetColor(WHITE, RED);
	text(87, 21, "ALCATRAZ");
	text(language == LANGUAGE_ENGLISH ? 64 : 54, 31,
		language == LANGUAGE_ENGLISH ? "THE IMPOSSIBLE ESCAPE" : "A FUGA IMPOSSIVEL");
	Print_SetColor(WHITE, NAVY);
	text(32, 52, language == LANGUAGE_ENGLISH ? "SYSTEM CHECK" : "VERIFICACAO DO SISTEMA");
	row(68, "MSX 2", TRUE, language);
	row(79, "MSX-DOS 2", TRUE, language);
	row(90, "MAPPER 512 KB", g_mapper_ok, language);
	row(101, "PSG", g_psg_ok, language);
	row(112, "FM / MSX-MUSIC", g_fm_ok, language);
	text(32, 142, g_mapper_ok && g_psg_ok && g_fm_ok
		? (language == LANGUAGE_ENGLISH ? "SYSTEM COMPATIBLE" : "SISTEMA COMPATIVEL")
		: (language == LANGUAGE_ENGLISH ? "REQUIREMENTS NOT MET" : "REQUISITOS NAO ATENDIDOS"));
	Print_SetColor(WHITE, BLUE);
	text(20, 161, language == LANGUAGE_ENGLISH
		? "ENTER: OPEN  ESC: EXIT  V" ALCATRAZ_VERSION
		: "ENTER: ABRIR  ESC: SAIR  V" ALCATRAZ_VERSION);
	while (!Keyboard_IsKeyPressed(KEY_ESC) &&
		!(g_mapper_ok && g_psg_ok && g_fm_ok && Keyboard_IsKeyPressed(KEY_RETURN)))
		Halt();
	if (Keyboard_IsKeyPressed(KEY_ESC))
	{
		VDP_CommandWait();
		BIOS_InterSlotCall(g_EXPTBL[0], R_INITXT);
		DOS_Exit(g_mapper_ok && g_psg_ok && g_fm_ok ? 0 : 1);
		return FALSE;
	}
	while (Keyboard_IsKeyPressed(KEY_RETURN))
		Halt();
	return TRUE;
}
