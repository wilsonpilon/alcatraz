#include "game.h"
#include "game_input.h"
#include "game_model.h"
#include "game_ui.h"
#include "game_debug.h"

static bool is_command(const c8* input, const c8* command)
{
	u8 i = 0;
	while (command[i] && input[i] == command[i])
		++i;
	return command[i] == 0 && input[i] == 0;
}

static bool is_map_command(const c8* input, Language language)
{
	return is_command(input, language == LANGUAGE_ENGLISH ? "MAP" : "MAPA");
}

static void show_map(const GameState* state, Language language, const c8* input)
{
	GameUI_Map(state, language);
	while (GameInput_Read() == GAME_INPUT_NONE)
		Halt();
	while (Keyboard_IsKeyPressed(KEY_ESC))
		Halt();
	GameUI_Init(state, language);
	GameUI_Input(input);
}

static bool restart_after_death(GameState* state, Language language,
	c8* input, u8* length)
{
	u8 key;
	for (;;)
	{
		key = GameInput_Read();
		if (key == GAME_INPUT_ESCAPE || key == 'N')
			return FALSE;
		if (key == (language == LANGUAGE_ENGLISH ? 'Y' : 'S'))
		{
			GameModel_Init(state);
			*length = 0;
			input[0] = 0;
			GameUI_Init(state, language);
			GameInput_Reset();
			return TRUE;
		}
		Halt();
	}
}

void Game_Run(Language language)
{
	GameState state;
	c8 input[31];
	u8 length = 0;
	u8 key;
	GameResult result;

	input[0] = 0;
	GameModel_Init(&state);
	GameUI_Init(&state, language);
	GameInput_Reset();
	for (;;)
	{
		key = GameInput_Read();
		if (key == GAME_INPUT_ESCAPE)
			return;
		if (key == GAME_INPUT_BACKSPACE && length)
		{
			input[--length] = 0;
			GameUI_Input(input);
		}
		else if (key == GAME_INPUT_MAP)
			show_map(&state, language, input);
		else if (key == GAME_INPUT_ENTER)
		{
			if (is_command(input, "DEBUG AUTO"))
			{
				GameDebug_Autoplay(&state, language);
				length = 0;
				input[0] = 0;
				GameUI_Input(input);
				GameInput_Reset();
				continue;
			}
			if (is_command(input, "DEBUG MAPA") || is_command(input, "DEBUG MAP"))
			{
				state.map_revealed = !state.map_revealed;
				length = 0;
				input[0] = 0;
				show_map(&state, language, input);
				continue;
			}
			if (is_map_command(input, language))
			{
				length = 0;
				input[0] = 0;
				show_map(&state, language, input);
				continue;
			}
			result = GameModel_Command(&state, language, input);
			GameUI_Scene(&state, language);
			GameUI_Inventory(&state, language);
			GameUI_Result(&state, language, result);
			length = 0;
			input[0] = 0;
			GameUI_Input(input);
			if (GameModel_IsFatal(result) &&
				!restart_after_death(&state, language, input, &length))
				return;
		}
		else if (key >= GAME_INPUT_NORTH && key <= GAME_INPUT_WEST)
		{
			const c8* direction = key == GAME_INPUT_NORTH ? "N" :
				key == GAME_INPUT_SOUTH ? "S" : key == GAME_INPUT_EAST ?
				(language == LANGUAGE_ENGLISH ? "E" : "L") :
				(language == LANGUAGE_ENGLISH ? "W" : "O");
			result = GameModel_Command(&state, language, direction);
			if (result == RESULT_MOVED)
				GameUI_Scene(&state, language);
			GameUI_Result(&state, language, result);
			if (GameModel_IsFatal(result) &&
				!restart_after_death(&state, language, input, &length))
				return;
		}
		else if (key >= GAME_INPUT_CHARACTER && key <= 'Z')
		{
			if (length < sizeof(input) - 1)
			{
				input[length++] = key;
				input[length] = 0;
				GameUI_Input(input);
			}
			else
				GameUI_Result(&state, language, RESULT_INPUT_FULL);
		}
		Halt();
	}
}
