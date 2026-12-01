#pragma once

#include "msxgl.h"
#include "language.h"

enum
{
	OPENING_EXIT,
	OPENING_ERROR,
	OPENING_REBOOT
};

bool LoadSC5(const c8* filename);
u8 Opening_Show(Language language);
