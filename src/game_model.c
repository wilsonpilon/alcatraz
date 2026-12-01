#include "game_model.h"
#include "game_map.h"

static bool matches(const c8* value, const c8* expected)
{
	while (*value && *value == *expected)
	{
		++value;
		++expected;
	}
	return *value == *expected;
}

static bool equals(const c8* value, const c8* pt, const c8* en, Language language)
{
	return matches(value, language == LANGUAGE_ENGLISH ? en : pt);
}

static void mark_visited(GameState* state, u8 room)
{
	state->visited[(room - 1) >> 3] |= 1 << ((room - 1) & 7);
}

void GameModel_Init(GameState* state)
{
	u8 i;
	for (i = 0; i < ITEM_COUNT; ++i)
		state->items[i] = ITEM_ABSENT;
	state->room = ROOM_CELL;
	state->items[ITEM_SHEET] = ROOM_CELL;
	state->items[ITEM_BLANKET] = ROOM_PRISONER;
	state->items[ITEM_MONEY] = ROOM_MONEY;
	state->items[ITEM_SAW] = ROOM_SAW;
	state->items[ITEM_LANTERN] = ROOM_LANTERN;
	state->items[ITEM_BATTERY] = ROOM_BATTERY;
	state->items[ITEM_CARDS] = ROOM_CARDS;
	state->items[ITEM_MATCHES] = ROOM_MATCHES;
	state->items[ITEM_NEWSPAPER] = ROOM_NEWSPAPER;
	state->items[ITEM_WATER] = ROOM_WATER;
	state->items[ITEM_MIRROR] = ROOM_MIRROR;
	state->items[ITEM_TAPE] = ROOM_TAPE;
	state->items[ITEM_RECORDER] = ROOM_RECORDER;
	state->items[ITEM_SHOVEL] = ROOM_SHOVEL;
	state->items[ITEM_REVOLVER] = ROOM_REVOLVER;
	state->items[ITEM_BONE] = ROOM_BONE;
	state->items[ITEM_BEVERAGE] = ROOM_BEVERAGE;
	state->items[ITEM_CLOTHES] = ROOM_CLOTHES;
	state->guard_gone = FALSE;
	state->rope_cast = FALSE;
	state->gate_open = FALSE;
	state->prisoner_gate_open = FALSE;
	state->prisoner_helped = FALSE;
	state->money_guard_paid = FALSE;
	state->saw_connected = FALSE;
	state->saw_powered = FALSE;
	state->door_open = FALSE;
	state->battery_in_lantern = FALSE;
	state->lantern_on = FALSE;
	state->newspaper_under_door = FALSE;
	state->newspaper_door_open = FALSE;
	state->fire_out = FALSE;
	state->alarm_disabled = FALSE;
	state->beam_redirected = FALSE;
	state->recorder_battery = FALSE;
	state->recorder_tape = FALSE;
	state->recorder_playing = FALSE;
	state->dogs_asleep = FALSE;
	state->jailer_gone = FALSE;
	state->rope_in_well = FALSE;
	state->earth_dug = FALSE;
	state->escaped = FALSE;
	state->map_revealed = FALSE;
	state->room_revealed = FALSE;
	for (i = 0; i < sizeof(state->visited); ++i)
		state->visited[i] = 0;
	mark_visited(state, ROOM_CELL);
}

bool GameModel_IsVisited(const GameState* state, u8 room)
{
	return (state->visited[(room - 1) >> 3] >> ((room - 1) & 7)) & 1;
}

static bool visible(const GameState* state, GameItem item)
{
	return state->items[item] == ITEM_CARRIED || state->items[item] == state->room;
}

static u8 carried_count(const GameState* state)
{
	u8 count = 0;
	u8 i;
	for (i = 0; i < ITEM_COUNT; ++i)
		if (state->items[i] == ITEM_CARRIED)
			++count;
	return count;
}

enum { PERSON_NONE, PERSON_GUARD, PERSON_PRISONER, PERSON_JAILER, PERSON_DOGS };

static u8 person_kind(const c8* object, Language language)
{
	if (equals(object, "GUARDA", "OFFICER", language) ||
		(language == LANGUAGE_ENGLISH && matches(object, "GUARD")))
		return PERSON_GUARD;
	if (equals(object, "PRESIDIARIO", "PRISONER", language) ||
		(language == LANGUAGE_ENGLISH && matches(object, "PRISIONER")))
		return PERSON_PRISONER;
	if (equals(object, "CARCEREIRO", "JAILER", language) ||
		(language == LANGUAGE_ENGLISH && matches(object, "JAILOR")))
		return PERSON_JAILER;
	if (equals(object, "CAES", "DOGS", language))
		return PERSON_DOGS;
	return PERSON_NONE;
}

static bool person_present(const GameState* state, u8 person)
{
	switch (person)
	{
	case PERSON_GUARD:
		return (state->room == ROOM_GUARD && !state->guard_gone) ||
			(state->room == ROOM_MONEY_GUARD && !state->money_guard_paid);
	case PERSON_PRISONER:
		return state->room == ROOM_PRISONER;
	case PERSON_JAILER:
		return state->room == ROOM_JAILER && !state->jailer_gone;
	case PERSON_DOGS:
		return state->room == ROOM_DOGS;
	default:
		return FALSE;
	}
}

static c8 current_passage(const GameState* state, GameDirection direction)
{
	c8 passage = GameMap_Passage(state->room, direction);
	if (state->room == ROOM_EARTH && direction == GAME_SOUTH &&
		state->earth_dug)
		return '0';
	if (state->room == ROOM_DOOR && direction == GAME_NORTH && state->door_open)
		return '0';
	if (state->room == ROOM_NEWSPAPER_DOOR && direction == GAME_NORTH &&
		state->newspaper_door_open)
		return '0';
	if (state->room == ROOM_FIRE && direction == GAME_NORTH && state->fire_out)
		return '0';
	if (state->room == ROOM_ALARM && direction == GAME_NORTH &&
		state->alarm_disabled)
		return '0';
	if (state->room == ROOM_LIGHT_BEAM && direction == GAME_WEST &&
		state->beam_redirected)
		return '0';
	if (state->room == ROOM_JAILER && direction == GAME_EAST &&
		state->jailer_gone)
		return '0';
	return passage;
}

static GameResult check_move(const GameState* state, GameDirection direction)
{
	c8 passage = current_passage(state, direction);
	u8 destination = GameMap_Destination(state->room, direction);
	if (!destination)
		return RESULT_WALL;
	if (state->room == ROOM_GUARD && direction == GAME_WEST && !state->gate_open)
		return RESULT_BARS_CLOSED;
	if (state->room == ROOM_PRISONER_GATE && direction == GAME_WEST &&
		!state->prisoner_gate_open)
		return RESULT_BARS_CLOSED;
	if (state->room == ROOM_MONEY_GUARD && direction == GAME_SOUTH &&
		passage == '3' && !state->money_guard_paid)
		return RESULT_GUARD_BLOCKS;
	if (passage == '4')
		return RESULT_ELECTROCUTED;
	if (passage == '5' && !((state->room == ROOM_DOOR && state->door_open) ||
		(state->room == ROOM_NEWSPAPER_DOOR && state->newspaper_door_open)))
		return RESULT_DOOR_CLOSED;
	if (passage == '6' && (!state->lantern_on ||
		state->items[ITEM_LANTERN] != ITEM_CARRIED))
		return RESULT_DARK_DEATH;
	if (passage == '7' && !state->fire_out)
		return RESULT_FIRE_DEATH;
	if (passage == '8' && !state->alarm_disabled)
		return RESULT_ALARM_DEATH;
	if (passage == '9' && !state->beam_redirected)
		return RESULT_BEAM_DEATH;
	if (passage == 'A' && (!state->dogs_asleep ||
		state->items[ITEM_RECORDER] != ITEM_CARRIED))
		return RESULT_DOGS_DEATH;
	if (passage == 'C' && state->room == ROOM_JAILER && !state->jailer_gone)
		return RESULT_JAILER_DEATH;
	if (passage == 'B')
		return RESULT_EARTH_BLOCKS;
	if (!GameMap_RoomReady(destination))
		return RESULT_UNBUILT;
	if (passage != '0' && !(state->room == ROOM_MONEY_GUARD &&
		direction == GAME_SOUTH && passage == '3' && state->money_guard_paid) &&
		!(state->room == ROOM_GUARD &&
		direction == GAME_WEST && passage == '2' && state->gate_open) &&
		!(state->room == ROOM_PRISONER_GATE && direction == GAME_WEST &&
		passage == '2' && state->prisoner_gate_open) &&
		(passage != '6' || !state->lantern_on ||
		state->items[ITEM_LANTERN] != ITEM_CARRIED) &&
		passage != 'A' && passage != 'D')
		return RESULT_UNBUILT;
	return RESULT_MOVED;
}

u8 GameModel_Exits(const GameState* state)
{
	u8 direction;
	u8 exits = 0;
	for (direction = GAME_NORTH; direction <= GAME_WEST; ++direction)
	{
		if (check_move(state, (GameDirection)direction) == RESULT_MOVED)
			exits |= 1 << direction;
	}
	return exits;
}

static GameResult move(GameState* state, GameDirection direction)
{
	GameResult result = check_move(state, direction);
	if (result != RESULT_MOVED)
		return result;
	state->room = GameMap_Destination(state->room, direction);
	mark_visited(state, state->room);
	state->saw_connected = FALSE;
	state->saw_powered = FALSE;
	return RESULT_MOVED;
}

bool GameModel_IsFatal(GameResult result)
{
	switch (result)
	{
	case RESULT_ELECTROCUTED:
	case RESULT_DARK_DEATH:
	case RESULT_FIRE_DEATH:
	case RESULT_ASPHYXIA:
	case RESULT_ALARM_DEATH:
	case RESULT_BEAM_DEATH:
	case RESULT_DOGS_DEATH:
	case RESULT_JAILER_DEATH:
	case RESULT_WELL_DEATH:
	case RESULT_POISONED:
	case RESULT_DRUNK:
	case RESULT_KILLED:
	case RESULT_THREATENED:
	case RESULT_EXAMINED_PERSON:
		return TRUE;
	default:
		return FALSE;
	}
}

GameResult GameModel_Command(GameState* state, Language language, const c8* input)
{
	c8 command[31];
	c8* object;
	c8* target;
	u8 i = 0;
	u8 j = 0;
	u8 person;
	GameItem item;

	if (state->escaped)
		return RESULT_ESCAPED;
	while (input[i] == ' ')
		++i;
	while (input[i] && j < sizeof(command) - 1)
	{
		c8 ch = input[i++];
		if (ch >= 'a' && ch <= 'z')
			ch -= 'a' - 'A';
		if (ch != ' ' || (j && command[j - 1] != ' '))
			command[j++] = ch;
	}
	if (input[i])
		return RESULT_UNKNOWN;
	if (j && command[j - 1] == ' ')
		--j;
	command[j] = 0;
	if (!j)
		return RESULT_EMPTY;
	if (matches(command, "N") || equals(command, "NORTE", "NORTH", language))
		return move(state, GAME_NORTH);
	if (matches(command, "S") || equals(command, "SUL", "SOUTH", language))
		return move(state, GAME_SOUTH);
	if (equals(command, "L", "E", language) || equals(command, "LESTE", "EAST", language))
		return move(state, GAME_EAST);
	if (equals(command, "O", "W", language) ||
		equals(command, "OESTE", "WEST", language))
		return move(state, GAME_WEST);
	if (equals(command, "OLHE", "LOOK", language))
		return RESULT_LOOK;
	if (equals(command, "INVENTARIO", "INVENTORY", language))
		return RESULT_INVENTORY;

	object = command;
	while (*object && *object != ' ')
		++object;
	if (!*object)
		return RESULT_UNKNOWN;
	*object++ = 0;
	target = object;
	while (*target && *target != ' ')
		++target;
	if (*target)
		*target++ = 0;
	else
		target = 0;

	if (equals(command, "FALE", "TALK", language))
	{
		if (target && equals(object, "COM", "TO", language))
			object = target;
		else if (target)
			return RESULT_UNKNOWN;
		if (person_kind(object, language) == PERSON_PRISONER)
			return person_present(state, PERSON_PRISONER) ?
				RESULT_CONVERSATION : RESULT_NO_PRISONER;
		return RESULT_UNKNOWN;
	}

	if (!target)
	{
		if (equals(command, "BEBA", "DRINK", language) &&
			equals(object, "AGUA", "WATER", language))
		{
			if (!visible(state, ITEM_WATER))
				return RESULT_NOT_VISIBLE;
			return RESULT_POISONED;
		}
		if (equals(command, "BEBA", "DRINK", language) &&
			(equals(object, "BEBIDA", "BEVERAGE", language) ||
			(language == LANGUAGE_ENGLISH && matches(object, "DRINK"))))
		{
			if (!visible(state, ITEM_BEVERAGE))
				return RESULT_NOT_VISIBLE;
			return RESULT_DRUNK;
		}
		person = person_kind(object, language);
		if (person != PERSON_NONE)
		{
			if (equals(command, "MATE", "KILL", language))
			{
				if (!person_present(state, person))
					return RESULT_NOT_VISIBLE;
				return RESULT_KILLED;
			}
			if (equals(command, "AMEACE", "THREATEN", language))
			{
				if (!person_present(state, person))
					return RESULT_NOT_VISIBLE;
				return RESULT_THREATENED;
			}
			if (equals(command, "EXAMINE", "EXAMINE", language))
			{
				if (!person_present(state, person))
					return RESULT_NOT_VISIBLE;
				return person == PERSON_DOGS ?
					RESULT_EXAMINE_DOGS : RESULT_EXAMINED_PERSON;
			}
		}
	}

	if (target)
	{
		if (equals(command, "CAVE", "DIG", language) &&
			(equals(object, "TERRA", "DIRT", language) ||
			(language == LANGUAGE_ENGLISH && matches(object, "EARTH"))) &&
			(equals(target, "PA", "SHOVEL", language) ||
			(language == LANGUAGE_ENGLISH && matches(target, "SPADE"))))
		{
			if (state->room != ROOM_EARTH)
				return RESULT_NOTHING;
			if (state->items[ITEM_SHOVEL] != ITEM_CARRIED)
				return RESULT_NOT_CARRIED;
			if (state->earth_dug)
				return RESULT_EARTH_ALREADY;
			state->earth_dug = TRUE;
			return RESULT_EARTH_DUG;
		}
		if (language == LANGUAGE_ENGLISH && matches(command, "GO") &&
			matches(object, "INTO") && matches(target, "WELL"))
		{
			if (state->room != ROOM_WELL)
				return RESULT_NOTHING;
			if (!state->rope_in_well)
				return RESULT_WELL_DEATH;
			state->escaped = TRUE;
			return RESULT_ESCAPED;
		}
		if (equals(command, "DE", "GIVE", language) &&
			equals(object, "DINHEIRO", "MONEY", language) &&
			(equals(target, "GUARDA", "OFFICER", language) ||
			(language == LANGUAGE_ENGLISH && matches(target, "GUARD"))))
		{
			if (state->room != ROOM_MONEY_GUARD)
				return RESULT_NO_GUARD;
			if (state->money_guard_paid)
				return RESULT_GUARD_ALREADY;
			if (state->items[ITEM_MONEY] != ITEM_CARRIED)
				return RESULT_NOT_CARRIED;
			state->items[ITEM_MONEY] = ROOM_MONEY;
			state->money_guard_paid = TRUE;
			return RESULT_GUARD_PAID;
		}
		if (equals(command, "COLOQUE", "PUT", language) &&
			equals(object, "SERRA", "SAW", language) &&
			(equals(target, "TOMADA", "OUTLET", language) ||
			(language == LANGUAGE_ENGLISH && matches(target, "PLUG"))))
		{
			if (state->room != ROOM_DOOR)
				return RESULT_NO_OUTLET;
			if (state->items[ITEM_SAW] != ITEM_CARRIED)
				return RESULT_NOT_CARRIED;
			state->saw_connected = TRUE;
			return RESULT_SAW_CONNECTED;
		}
		if (equals(command, "CORTE", "CUT", language) &&
			equals(object, "PORTA", "DOOR", language) &&
			equals(target, "SERRA", "SAW", language))
		{
			if (state->room != ROOM_DOOR)
				return RESULT_NOTHING;
			if (state->door_open)
				return RESULT_DOOR_ALREADY;
			if (state->items[ITEM_SAW] != ITEM_CARRIED)
				return RESULT_NOT_CARRIED;
			if (!state->saw_powered)
				return RESULT_SAW_NOT_POWERED;
			state->door_open = TRUE;
			return RESULT_DOOR_CUT;
		}
		if (equals(command, "COLOQUE", "PUT", language) &&
			equals(object, "PILHA", "BATTERY", language) &&
			equals(target, "LANTERNA", "FLASHLIGHT", language))
		{
			if (state->items[ITEM_BATTERY] != ITEM_CARRIED)
				return RESULT_NOT_CARRIED;
			if (!visible(state, ITEM_LANTERN))
				return RESULT_NOT_VISIBLE;
			if (state->battery_in_lantern)
				return RESULT_ITEM_INSTALLED;
			state->items[ITEM_BATTERY] = ITEM_ABSENT;
			state->battery_in_lantern = TRUE;
			state->lantern_on = FALSE;
			return RESULT_ITEM_INSTALLED;
		}
		if (equals(command, "TIRE", "REMOVE", language) &&
			equals(object, "PILHA", "BATTERY", language) &&
			equals(target, "LANTERNA", "FLASHLIGHT", language))
		{
			if (!visible(state, ITEM_LANTERN))
				return RESULT_NOT_VISIBLE;
			if (!state->battery_in_lantern)
				return RESULT_LANTERN_NO_BATTERY;
			state->items[ITEM_BATTERY] = ITEM_CARRIED;
			state->battery_in_lantern = FALSE;
			state->lantern_on = FALSE;
			return RESULT_PART_REMOVED;
		}
		if (equals(command, "COLOQUE", "PUT", language) &&
			equals(object, "JORNAL", "NEWSPAPER", language) &&
			equals(target, "PORTA", "DOOR", language))
		{
			if (state->room != ROOM_NEWSPAPER_DOOR)
				return RESULT_NOTHING;
			if (state->items[ITEM_NEWSPAPER] != ITEM_CARRIED)
				return RESULT_NOT_CARRIED;
			state->items[ITEM_NEWSPAPER] = state->room;
			state->newspaper_under_door = TRUE;
			return RESULT_NEWSPAPER_SET;
		}
		if (equals(command, "QUEIME", "BURN", language) &&
			equals(object, "JORNAL", "NEWSPAPER", language) &&
			equals(target, "FOSFOROS", "MATCHES", language))
		{
			if (state->room != ROOM_NEWSPAPER_DOOR ||
				!state->newspaper_under_door ||
				state->items[ITEM_MATCHES] != ITEM_CARRIED)
				return RESULT_DOOR_CLOSED;
			state->newspaper_door_open = TRUE;
			return RESULT_NEWSPAPER_BURNED;
		}
		if (equals(command, "COLOQUE", "PUT", language) &&
			equals(object, "AGUA", "WATER", language) &&
			equals(target, "FOGO", "FIRE", language))
		{
			if (state->room != ROOM_FIRE)
				return RESULT_NOTHING;
			if (state->items[ITEM_WATER] != ITEM_CARRIED)
				return RESULT_NOT_CARRIED;
			return RESULT_ASPHYXIA;
		}
		if (equals(target, "CAMA", "BED", language) && state->room == ROOM_CELL)
		{
			if (equals(command, "COLOQUE", "PUT", language) &&
				equals(object, "LENCOL", "SHEET", language))
				return RESULT_TIDY_BED;
			if (equals(command, "AMARRE", "TIE", language) &&
				equals(object, "CORDA", "ROPE", language))
				return RESULT_BED_MASONRY;
		}
		if (equals(command, "COLOQUE", "PUT", language) &&
			equals(object, "COBERTOR", "BLANKET", language) &&
			equals(target, "FOGO", "FIRE", language))
		{
			if (state->room != ROOM_FIRE)
				return RESULT_NOTHING;
			if (state->items[ITEM_BLANKET] != ITEM_CARRIED)
				return RESULT_NOT_CARRIED;
			state->items[ITEM_BLANKET] = state->room;
			state->fire_out = TRUE;
			return RESULT_FIRE_OUT;
		}
		if (equals(command, "COLOQUE", "PUT", language) &&
			equals(object, "AGUA", "WATER", language) &&
			equals(target, "ALARME", "ALARM", language))
		{
			if (state->room != ROOM_ALARM)
				return RESULT_NOTHING;
			if (state->items[ITEM_WATER] != ITEM_CARRIED)
				return RESULT_NOT_CARRIED;
			state->items[ITEM_WATER] = ITEM_ABSENT;
			state->alarm_disabled = TRUE;
			return RESULT_ALARM_DISABLED;
		}
		if (equals(command, "COLOQUE", "PUT", language) &&
			equals(object, "ESPELHO", "MIRROR", language) &&
			equals(target, "LUZ", "LIGHT", language))
		{
			if (state->room != ROOM_LIGHT_BEAM)
				return RESULT_NOTHING;
			if (state->items[ITEM_MIRROR] != ITEM_CARRIED)
				return RESULT_NOT_CARRIED;
			state->items[ITEM_MIRROR] = ITEM_ABSENT;
			state->beam_redirected = TRUE;
			return RESULT_BEAM_REDIRECTED;
		}
		if (equals(command, "COLOQUE", "PUT", language) &&
			equals(object, "PILHA", "BATTERY", language) &&
			equals(target, "GRAVADOR", "RECORDER", language))
		{
			if (!visible(state, ITEM_RECORDER))
				return RESULT_NOT_VISIBLE;
			if (state->items[ITEM_BATTERY] != ITEM_CARRIED)
				return RESULT_NOT_CARRIED;
			if (state->recorder_battery)
				return RESULT_ITEM_INSTALLED;
			state->items[ITEM_BATTERY] = ITEM_ABSENT;
			state->recorder_battery = TRUE;
			state->recorder_playing = FALSE;
			return RESULT_ITEM_INSTALLED;
		}
		if (equals(command, "COLOQUE", "PUT", language) &&
			equals(object, "FITA", "TAPE", language) &&
			equals(target, "GRAVADOR", "RECORDER", language))
		{
			if (!visible(state, ITEM_RECORDER))
				return RESULT_NOT_VISIBLE;
			if (state->items[ITEM_TAPE] != ITEM_CARRIED)
				return RESULT_NOT_CARRIED;
			if (state->recorder_tape)
				return RESULT_ITEM_INSTALLED;
			state->items[ITEM_TAPE] = ITEM_ABSENT;
			state->recorder_tape = TRUE;
			state->recorder_playing = FALSE;
			return RESULT_ITEM_INSTALLED;
		}
		if (equals(command, "COLOQUE", "PUT", language) &&
			equals(object, "CORDA", "ROPE", language) &&
			equals(target, "POCO", "WELL", language))
		{
			if (state->room != ROOM_WELL)
				return RESULT_NOTHING;
			if (state->items[ITEM_ROPE] != ITEM_CARRIED)
				return RESULT_NOT_CARRIED;
			state->items[ITEM_ROPE] = state->room;
			state->rope_in_well = TRUE;
			return RESULT_ROPE_SECURED;
		}
		if (language == LANGUAGE_ENGLISH && matches(command, "TURN") &&
			matches(object, "ON"))
		{
			if (matches(target, "SAW"))
			{
				if (state->room != ROOM_DOOR)
					return RESULT_NO_OUTLET;
				if (!visible(state, ITEM_SAW))
					return RESULT_NOT_VISIBLE;
				if (!state->saw_connected)
					return RESULT_SAW_NOT_CONNECTED;
				state->saw_powered = TRUE;
				return RESULT_SAW_POWERED;
			}
			if (matches(target, "FLASHLIGHT"))
			{
				if (!visible(state, ITEM_LANTERN))
					return RESULT_NOT_VISIBLE;
				if (!state->battery_in_lantern)
					return RESULT_LANTERN_NO_BATTERY;
				state->lantern_on = TRUE;
				return RESULT_LANTERN_ON;
			}
			if (matches(target, "RECORDER"))
			{
				if (!visible(state, ITEM_RECORDER))
					return RESULT_NOT_VISIBLE;
				if (!state->recorder_battery || !state->recorder_tape)
					return RESULT_RECORDER_INCOMPLETE;
				state->recorder_playing = TRUE;
				state->dogs_asleep = TRUE;
				return RESULT_RECORDER_ON;
			}
		}
		if (equals(command, "DE", "GIVE", language) &&
			equals(object, "BARALHO", "CARDS", language) &&
			(equals(target, "CARCEREIRO", "JAILER", language) ||
			(language == LANGUAGE_ENGLISH && matches(target, "JAILOR"))))
		{
			if (state->room != ROOM_JAILER)
				return RESULT_NO_GUARD;
			if (state->jailer_gone)
				return RESULT_GUARD_ALREADY;
			if (state->items[ITEM_CARDS] != ITEM_CARRIED)
				return RESULT_NOT_CARRIED;
			state->items[ITEM_CARDS] = ITEM_ABSENT;
			state->jailer_gone = TRUE;
			return RESULT_JAILER_LEFT;
		}
		if (equals(command, "DE", "GIVE", language) &&
			equals(object, "COMIDA", "FOOD", language) &&
			(equals(target, "PRESIDIARIO", "PRISIONER", language) ||
			equals(target, "PRESIDIARIO", "PRISONER", language)))
		{
			if (state->room != ROOM_PRISONER)
				return RESULT_NO_PRISONER;
			if (state->prisoner_helped)
				return RESULT_PRISONER_ALREADY;
			if (state->items[ITEM_FOOD] != ITEM_CARRIED)
				return RESULT_NOT_CARRIED;
			state->items[ITEM_FOOD] = ITEM_ABSENT;
			state->items[ITEM_MONEY] = ITEM_CARRIED;
			state->prisoner_helped = TRUE;
			return RESULT_PRISONER_TRADE;
		}
		if (equals(command, "PECA", "ASK", language) &&
			equals(object, "COMIDA", "FOOD", language) &&
			equals(target, "GUARDA", "OFFICER", language))
		{
			if (state->room != ROOM_GUARD || state->guard_gone)
				return RESULT_NO_GUARD;
			state->guard_gone = TRUE;
			state->items[ITEM_FOOD] = state->room;
			return RESULT_GUARD_LEFT;
		}
		if (equals(command, "AMARRE", "TIE", language) &&
			equals(object, "CORDA", "ROPE", language) &&
			equals(target, "GRADES", "BARS", language))
		{
			if (state->room != ROOM_GUARD)
				return RESULT_NO_BARS;
			if (!visible(state, ITEM_ROPE))
				return RESULT_NOT_VISIBLE;
			return RESULT_ROPE_TIED;
		}
		if (equals(command, "ABRA", "OPEN", language) &&
			equals(object, "GRADES", "BARS", language) &&
			equals(target, "CHAVE", "KEYS", language))
		{
			if (state->room != ROOM_GUARD && state->room != ROOM_PRISONER_GATE)
				return RESULT_NO_BARS;
			if (!visible(state, ITEM_KEY))
				return RESULT_NOT_VISIBLE;
			if (state->room == ROOM_GUARD)
			{
				if (state->gate_open)
					return RESULT_GATE_ALREADY;
				state->gate_open = TRUE;
			}
			else
			{
				if (state->prisoner_gate_open)
					return RESULT_GATE_ALREADY;
				state->prisoner_gate_open = TRUE;
			}
			return RESULT_GATE_OPEN;
		}
		return RESULT_UNKNOWN;
	}
	if (equals(command, "ABRA", "OPEN", language) &&
		equals(object, "PORTA", "DOOR", language))
		return state->room == ROOM_DOOR ? RESULT_DOOR_LOCKED : RESULT_NO_DOOR;
	if (equals(object, "CAMA", "BED", language))
	{
		if (state->room != ROOM_CELL)
			return RESULT_NOT_VISIBLE;
		if (equals(command, "EXAMINE", "EXAMINE", language))
			return RESULT_EXAMINE_BED;
		if (equals(command, "PEGUE", "TAKE", language))
			return RESULT_FIXED_BED;
		return RESULT_UNKNOWN;
	}
	if (equals(command, "ENTRE", "ENTER", language) &&
		equals(object, "POCO", "WELL", language))
	{
		if (state->room != ROOM_WELL)
			return RESULT_NOTHING;
		if (!state->rope_in_well)
			return RESULT_WELL_DEATH;
		state->escaped = TRUE;
		return RESULT_ESCAPED;
	}
	if (equals(object, "LENCOL", "SHEET", language))
		item = ITEM_SHEET;
	else if (equals(object, "TIRAS", "STRIPES", language))
		item = ITEM_STRIPS;
	else if (equals(object, "CORDA", "ROPE", language))
		item = ITEM_ROPE;
	else if (equals(object, "COMIDA", "FOOD", language))
		item = ITEM_FOOD;
	else if (equals(object, "CHAVE", "KEYS", language))
		item = ITEM_KEY;
	else if (equals(object, "COBERTOR", "BLANKET", language))
		item = ITEM_BLANKET;
	else if (equals(object, "DINHEIRO", "MONEY", language))
		item = ITEM_MONEY;
	else if (equals(object, "SERRA", "SAW", language))
		item = ITEM_SAW;
	else if (equals(object, "LANTERNA", "FLASHLIGHT", language))
		item = ITEM_LANTERN;
	else if (equals(object, "PILHA", "BATTERY", language))
		item = ITEM_BATTERY;
	else if (equals(object, "BARALHO", "CARDS", language))
		item = ITEM_CARDS;
	else if (equals(object, "FOSFOROS", "MATCHES", language))
		item = ITEM_MATCHES;
	else if (equals(object, "JORNAL", "NEWSPAPER", language))
		item = ITEM_NEWSPAPER;
	else if (equals(object, "AGUA", "WATER", language))
		item = ITEM_WATER;
	else if (equals(object, "ESPELHO", "MIRROR", language))
		item = ITEM_MIRROR;
	else if (equals(object, "FITA", "TAPE", language))
		item = ITEM_TAPE;
	else if (equals(object, "GRAVADOR", "RECORDER", language))
		item = ITEM_RECORDER;
	else if (equals(object, "PA", "SHOVEL", language) ||
		(language == LANGUAGE_ENGLISH && matches(object, "SPADE")))
		item = ITEM_SHOVEL;
	else if (equals(object, "REVOLVER", "REVOLVER", language))
		item = ITEM_REVOLVER;
	else if (equals(object, "OSSO", "BONE", language))
		item = ITEM_BONE;
	else if (equals(object, "BEBIDA", "BEVERAGE", language))
		item = ITEM_BEVERAGE;
	else if (equals(object, "ROUPA", "CLOTHES", language))
		item = ITEM_CLOTHES;
	else
		return RESULT_UNKNOWN;

	if (equals(command, "SOLTE", "LEAVE", language))
	{
		if (state->items[item] != ITEM_CARRIED)
			return RESULT_NOT_CARRIED;
		state->items[item] = state->room;
		if (item == ITEM_SAW)
		{
			state->saw_connected = FALSE;
			state->saw_powered = FALSE;
		}
		return RESULT_DROPPED;
	}
	if (!visible(state, item))
		return RESULT_NOT_VISIBLE;
	if (item == ITEM_LANTERN && equals(command, "LIGUE", "TURN", language))
	{
		if (!state->battery_in_lantern)
			return RESULT_LANTERN_NO_BATTERY;
		state->lantern_on = TRUE;
		return RESULT_LANTERN_ON;
	}
	if (item == ITEM_RECORDER && equals(command, "LIGUE", "TURN", language))
	{
		if (!state->recorder_battery || !state->recorder_tape)
			return RESULT_RECORDER_INCOMPLETE;
		state->recorder_playing = TRUE;
		state->dogs_asleep = TRUE;
		return RESULT_RECORDER_ON;
	}
	if (item == ITEM_SAW && equals(command, "LIGUE", "TURN", language))
	{
		if (state->room != ROOM_DOOR)
			return RESULT_NO_OUTLET;
		if (!state->saw_connected)
			return RESULT_SAW_NOT_CONNECTED;
		state->saw_powered = TRUE;
		return RESULT_SAW_POWERED;
	}
	if (item == ITEM_CLOTHES && equals(command, "VISTA", "WEAR", language))
		return RESULT_CLOTHES_FIT;
	if (item == ITEM_REVOLVER && equals(command, "DISPARE", "SHOOT", language))
		return RESULT_SHOT;
	if (item == ITEM_BONE && equals(command, "COMA", "EAT", language))
		return RESULT_BONE_NOT_FOOD;
	if (equals(command, "PEGUE", "TAKE", language))
	{
		if (state->items[item] == ITEM_CARRIED)
			return RESULT_ALREADY_CARRIED;
		if (carried_count(state) >= 6)
			return RESULT_INVENTORY_FULL;
		state->items[item] = ITEM_CARRIED;
		return RESULT_TAKEN;
	}
	if (equals(command, "EXAMINE", "EXAMINE", language))
		return RESULT_EXAMINE_ITEM;
	if (item == ITEM_ROPE && equals(command, "JOGUE", "THROW", language))
	{
		if (state->room != ROOM_GUARD || !state->guard_gone)
			return RESULT_NOTHING;
		state->rope_cast = TRUE;
		return RESULT_ROPE_HIT;
	}
	if (item == ITEM_ROPE && equals(command, "PUXE", "PULL", language))
	{
		if (state->room != ROOM_GUARD || !state->rope_cast ||
			state->items[ITEM_KEY] != ITEM_ABSENT)
			return RESULT_NOTHING;
		state->items[ITEM_KEY] = ITEM_CARRIED;
		return RESULT_KEY_FOUND;
	}
	if (item == ITEM_SHEET && (equals(command, "RASGUE", "TEAR", language) ||
		equals(command, "CORTE", "CUT", language)))
	{
		state->items[ITEM_SHEET] = ITEM_ABSENT;
		state->items[ITEM_STRIPS] = ITEM_CARRIED;
		return RESULT_TORN;
	}
	if (item == ITEM_STRIPS && equals(command, "AMARRE", "TIE", language))
	{
		state->items[ITEM_STRIPS] = ITEM_ABSENT;
		state->items[ITEM_ROPE] = ITEM_CARRIED;
		return RESULT_TIED;
	}
	if (equals(command, "RASGUE", "TEAR", language) && item == ITEM_CLOTHES)
	{
		state->items[item] = ITEM_ABSENT;
		return RESULT_WHY;
	}
	if (equals(command, "RASGUE", "TEAR", language) &&
		(item == ITEM_MONEY || item == ITEM_NEWSPAPER ||
		item == ITEM_BLANKET || item == ITEM_CARDS))
	{
		state->items[item] = ITEM_ABSENT;
		return item == ITEM_MONEY ? RESULT_WASTED : RESULT_USELESS;
	}
	if (item == ITEM_FOOD && equals(command, "COMA", "EAT", language))
	{
		state->items[item] = ITEM_ABSENT;
		return RESULT_BAD_FOOD;
	}
	if (equals(command, "JOGUE", "THROW", language) ||
		equals(command, "QUEBRE", "BREAK", language))
	{
		state->items[item] = ITEM_ABSENT;
		if (item == ITEM_SAW)
		{
			state->saw_connected = FALSE;
			state->saw_powered = FALSE;
		}
		return equals(command, "JOGUE", "THROW", language) ? RESULT_LOST : RESULT_BROKEN;
	}
	return RESULT_UNKNOWN;
}
