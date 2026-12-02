#include "game.h"
#include "game_input.h"
#include "game_model.h"
#include "game_ui.h"
#include "game_debug.h"
#include "audio.h"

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

static void report_audio_error(Language language)
{
	GameUI_AudioStatus(language, Audio_GetError(), 0);
}

static void play_result_effect(GameResult result)
{
	static const u8 effects[RESULT_UNKNOWN + 1] = {
		[RESULT_LOOK] = AUDIO_EFFECT_CONNECT + 1,
		[RESULT_INVENTORY] = AUDIO_EFFECT_TAKE + 1,
		[RESULT_MOVED] = AUDIO_EFFECT_STEP + 1,
		[RESULT_TAKEN] = AUDIO_EFFECT_TAKE + 1,
		[RESULT_DROPPED] = AUDIO_EFFECT_DROP + 1,
		[RESULT_EXAMINE_BED] = AUDIO_EFFECT_CONNECT + 1,
		[RESULT_EXAMINE_ITEM] = AUDIO_EFFECT_CONNECT + 1,
		[RESULT_TORN] = AUDIO_EFFECT_TEAR + 1,
		[RESULT_TIED] = AUDIO_EFFECT_TIE + 1,
		[RESULT_GUARD_LEFT] = AUDIO_EFFECT_TALK + 1,
		[RESULT_ROPE_TIED] = AUDIO_EFFECT_TIE + 1,
		[RESULT_ROPE_HIT] = AUDIO_EFFECT_THROW + 1,
		[RESULT_KEY_FOUND] = AUDIO_EFFECT_TIE + 1,
		[RESULT_GATE_OPEN] = AUDIO_EFFECT_GATE + 1,
		[RESULT_PRISONER_TRADE] = AUDIO_EFFECT_TALK + 1,
		[RESULT_GUARD_PAID] = AUDIO_EFFECT_TALK + 1,
		[RESULT_SAW_CONNECTED] = AUDIO_EFFECT_CONNECT + 1,
		[RESULT_DOOR_CUT] = AUDIO_EFFECT_CUT + 1,
		[RESULT_EARTH_DUG] = AUDIO_EFFECT_DROP + 1,
		[RESULT_CLOTHES_FIT] = AUDIO_EFFECT_TIE + 1,
		[RESULT_SHOT] = AUDIO_EFFECT_DROP + 1,
		[RESULT_EXAMINE_DOGS] = AUDIO_EFFECT_CONNECT + 1,
		[RESULT_ITEM_INSTALLED] = AUDIO_EFFECT_CONNECT + 1,
		[RESULT_PART_REMOVED] = AUDIO_EFFECT_TAKE + 1,
		[RESULT_LANTERN_ON] = AUDIO_EFFECT_CONNECT + 1,
		[RESULT_NEWSPAPER_SET] = AUDIO_EFFECT_TIE + 1,
		[RESULT_NEWSPAPER_BURNED] = AUDIO_EFFECT_TEAR + 1,
		[RESULT_FIRE_OUT] = AUDIO_EFFECT_TEAR + 1,
		[RESULT_ALARM_DISABLED] = AUDIO_EFFECT_CONNECT + 1,
		[RESULT_BEAM_REDIRECTED] = AUDIO_EFFECT_CONNECT + 1,
		[RESULT_RECORDER_ON] = AUDIO_EFFECT_CONNECT + 1,
		[RESULT_JAILER_LEFT] = AUDIO_EFFECT_TALK + 1,
		[RESULT_ROPE_SECURED] = AUDIO_EFFECT_TIE + 1,
		[RESULT_WASTED] = AUDIO_EFFECT_TEAR + 1,
		[RESULT_USELESS] = AUDIO_EFFECT_TEAR + 1,
		[RESULT_BAD_FOOD] = AUDIO_EFFECT_TAKE + 1,
		[RESULT_LOST] = AUDIO_EFFECT_THROW + 1,
		[RESULT_BROKEN] = AUDIO_EFFECT_DROP + 1,
		[RESULT_WHY] = AUDIO_EFFECT_TEAR + 1,
		[RESULT_TIDY_BED] = AUDIO_EFFECT_TIE + 1,
		[RESULT_CONVERSATION] = AUDIO_EFFECT_TALK + 1
	};
	if (GameModel_IsFatal(result))
		Audio_PlayEffect(AUDIO_EFFECT_DEATH);
	else if (result == RESULT_ESCAPED)
		Audio_PlayEffect(AUDIO_EFFECT_ESCAPE);
	else if (effects[result])
		Audio_PlayEffect((AudioEffect)(effects[result] - 1));
}

static void update_saw_motor(const GameState* state, GameResult result)
{
	Audio_SetSawMotor(!GameModel_IsFatal(result) && result != RESULT_ESCAPED &&
		state->room == ROOM_DOOR && state->saw_connected && state->saw_powered &&
		state->items[ITEM_SAW] == ITEM_CARRIED);
}

static void show_map(const GameState* state, Language language,
	const c8* input, bool show_objects)
{
	u8 key;
	bool legend = FALSE;

	GameUI_Map(state, language, show_objects);
	for (;;)
	{
		key = GameInput_Read();
		if (key != GAME_INPUT_NONE)
		{
			if (show_objects && key == GAME_INPUT_MAP)
			{
				while (Keyboard_IsKeyPressed(KEY_TAB))
				{
					Audio_Update();
					Halt();
				}
				GameInput_Reset();
				legend = !legend;
				if (legend)
					GameUI_MapLegend(language);
				else
					GameUI_Map(state, language, TRUE);
				continue;
			}
			break;
		}
		Audio_Update();
		Halt();
	}
	while (Keyboard_IsKeyPressed(KEY_ESC))
	{
		Audio_Update();
		Halt();
	}
	GameUI_Init(state, language);
	GameUI_Input(input);
}

static void reset_game(GameState* state, Language language, c8* input, u8* length)
{
	GameModel_Init(state);
	*length = 0;
	input[0] = 0;
	GameUI_Init(state, language);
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
			reset_game(state, language, input, length);
			GameInput_Reset();
			return TRUE;
		}
		Audio_Update();
		Halt();
	}
}

bool Game_Run(Language language)
{
	GameState state;
	c8 input[31];
	u8 length = 0;
	u8 key;
	u8 reported_audio_error = AUDIO_ERROR_NONE;
	GameResult result;

	input[0] = 0;
	Audio_Initialize();
	GameModel_Init(&state);
	GameUI_Init(&state, language);
	GameInput_Reset();
	for (;;)
	{
		Audio_Update();
		if (Audio_GetError() != AUDIO_ERROR_NONE &&
			reported_audio_error != Audio_GetError())
		{
			report_audio_error(language);
			reported_audio_error = Audio_GetError();
		}
		key = GameInput_Read();
		if (key == GAME_INPUT_ESCAPE)
		{
			Audio_Shutdown();
			return FALSE;
		}
		if (key == GAME_INPUT_BACKSPACE && length)
		{
			input[--length] = 0;
			GameUI_Input(input);
		}
		else if (key == GAME_INPUT_MAP)
			show_map(&state, language, input, FALSE);
		else if (key == GAME_INPUT_ENTER)
		{
			if (is_command(input, "REBOOT"))
			{
				Audio_Shutdown();
				if (Audio_GetError() != AUDIO_ERROR_NONE &&
					reported_audio_error != Audio_GetError())
				{
					report_audio_error(language);
					reported_audio_error = Audio_GetError();
					length = 0;
					input[0] = 0;
					GameUI_Input(input);
					continue;
				}
				return TRUE;
			}
			if (is_command(input, language == LANGUAGE_ENGLISH ? "RESTART" : "REINICIAR"))
			{
				Audio_Shutdown();
				reset_game(&state, language, input, &length);
				reported_audio_error = Audio_GetError();
				if (reported_audio_error != AUDIO_ERROR_NONE)
					report_audio_error(language);
				continue;
			}
			if (is_command(input, "DEBUG AUTO"))
			{
				GameDebug_Autoplay(&state, language);
				update_saw_motor(&state, RESULT_EMPTY);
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
				show_map(&state, language, input, FALSE);
				continue;
			}
			if (is_command(input, "DEBUG OBJETOS") ||
				is_command(input, "DEBUG OBJECTS"))
			{
				length = 0;
				input[0] = 0;
				if (state.map_revealed)
					show_map(&state, language, input, TRUE);
				else
				{
					GameUI_DebugObjectsUnavailable(language);
					GameUI_Input(input);
				}
				continue;
			}
			if (is_command(input, "DEBUG ROOM"))
			{
				state.room_revealed = !state.room_revealed;
				GameUI_RoomTitle(&state, language);
				length = 0;
				input[0] = 0;
				GameUI_Input(input);
				continue;
			}
			if (is_command(input, "DEBUG MUSIC"))
			{
				if (Audio_PlayMusic("ALCATRAZ.MUS", TRUE))
					GameUI_AudioStatus(language, AUDIO_ERROR_NONE, 1);
				else
					report_audio_error(language);
				reported_audio_error = Audio_GetError();
				length = 0;
				input[0] = 0;
				GameUI_Input(input);
				continue;
			}
			if (is_command(input, "DEBUG STOP"))
			{
				Audio_StopMusic();
				GameUI_AudioStatus(language, Audio_GetError(), 0);
				reported_audio_error = Audio_GetError();
				length = 0;
				input[0] = 0;
				GameUI_Input(input);
				continue;
			}
			if (is_command(input, "DEBUG SFX"))
			{
				Audio_PlayEffect(AUDIO_EFFECT_ESCAPE);
				GameUI_AudioStatus(language, AUDIO_ERROR_NONE, 2);
				length = 0;
				input[0] = 0;
				GameUI_Input(input);
				continue;
			}
			if (is_map_command(input, language))
			{
				length = 0;
				input[0] = 0;
				show_map(&state, language, input, FALSE);
				continue;
			}
			result = GameModel_Command(&state, language, input);
			update_saw_motor(&state, result);
			GameUI_Scene(&state, language);
			GameUI_Inventory(&state, language);
			GameUI_Result(&state, language, result);
			play_result_effect(result);
			length = 0;
			input[0] = 0;
			GameUI_Input(input);
			if (GameModel_IsFatal(result) &&
				!restart_after_death(&state, language, input, &length))
			{
				Audio_Shutdown();
				return FALSE;
			}
		}
		else if (key >= GAME_INPUT_NORTH && key <= GAME_INPUT_WEST)
		{
			const c8* direction = key == GAME_INPUT_NORTH ? "N" :
				key == GAME_INPUT_SOUTH ? "S" : key == GAME_INPUT_EAST ?
				(language == LANGUAGE_ENGLISH ? "E" : "L") :
				(language == LANGUAGE_ENGLISH ? "W" : "O");
			result = GameModel_Command(&state, language, direction);
			update_saw_motor(&state, result);
			if (result == RESULT_MOVED)
				GameUI_Scene(&state, language);
			GameUI_Result(&state, language, result);
			play_result_effect(result);
			if (GameModel_IsFatal(result) &&
				!restart_after_death(&state, language, input, &length))
			{
				Audio_Shutdown();
				return FALSE;
			}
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
