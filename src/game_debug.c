#include "game_debug.h"

#include "dos.h"
#include "game_input.h"
#include "game_ui.h"

#define DEBUG_TEXT_SIZE 26

static void wait_for_escape_release(void)
{
	while (Keyboard_IsKeyPressed(KEY_ESC))
		Halt();
	GameInput_Reset();
}

static bool wait_for_room_advance(Language language)
{
	u8 key;
	GameUI_DebugPrompt(language);
	for (;;)
	{
		key = GameInput_Read();
		if (key == GAME_INPUT_ESCAPE)
		{
			wait_for_escape_release();
			return FALSE;
		}
		if (key != GAME_INPUT_NONE)
			return TRUE;
		Halt();
	}
}

void GameDebug_Autoplay(GameState* state, Language language)
{
	u8 record[2 + 2 * DEBUG_TEXT_SIZE];
	const c8* command;
	u8 handle;
	u8 previous_room;
	GameResult result;

	if (state->room != ROOM_CELL)
	{
		GameUI_DebugFailure(language);
		return;
	}

	handle = DOS_FOpen("ALCATRAZ.DBG", O_RDONLY);
	if (handle == 0xFF)
	{
		GameUI_DebugFailure(language);
		return;
	}

	GameInput_Reset();
	for (;;)
	{
		if (Keyboard_IsKeyPressed(KEY_ESC))
		{
			wait_for_escape_release();
			break;
		}
		if (DOS_FRead(handle, record, sizeof(record)) != sizeof(record))
		{
			while (GameInput_Read() != GAME_INPUT_ESCAPE)
				Halt();
			wait_for_escape_release();
			break;
		}

		command = (const c8*)record + 2 +
			(language == LANGUAGE_ENGLISH ? DEBUG_TEXT_SIZE : 0);
		previous_room = state->room;
		result = GameModel_Command(state, language, command);
		GameUI_Scene(state, language);
		GameUI_Inventory(state, language);
		GameUI_Result(state, language, result);
		if (result != record[0] || state->room != record[1])
		{
			GameUI_DebugFailure(language);
			break;
		}

		if (state->room != previous_room && !wait_for_room_advance(language))
			break;
		Halt();
	}
	DOS_FClose(handle);
}
