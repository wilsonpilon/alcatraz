#include "msxgl.h"
#include "dos.h"
#include "diagnostic.h"
#include "disprosoft.h"
#include "language.h"
#include "opening.h"

static void exit_to_dos(u8 status)
{
	VDP_CommandWait();
	VDP_SetDefaultPalette();
	BIOS_InterSlotCall(g_EXPTBL[0], R_INITXT);
	DOS_Exit(status);
}

void main(void)
{
	DOS_Version version = { 0, 0 };
	Language language;

	if (DOS_GetVersion(&version) < 2 || (version.Kernel >> 8) < 2)
	{
		DOS_StringOutput("ALCATRAZ requer MSX-DOS 2.\r\n$");
		DOS_Exit(1);
		return;
	}
	if (Sys_GetMSXVersion() < MSXVER_2)
	{
		DOS_StringOutput("ALCATRAZ requer MSX 2 ou superior.\r\n$");
		DOS_Exit(1);
		return;
	}
	if (!Disprosoft_Show())
	{
		BIOS_InterSlotCall(g_EXPTBL[0], R_INITXT);
		DOS_StringOutput("Falha ao desenhar a abertura Disprosoft.\r\n$");
		DOS_Exit(1);
		return;
	}
	if (!Language_Select(&language))
	{
		exit_to_dos(0);
		return;
	}
	if (!Diagnostic_Run(language))
		return;
	exit_to_dos(Opening_Show(language));
}
