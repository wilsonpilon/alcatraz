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
	state->guard_gone = FALSE;
	state->rope_cast = FALSE;
	state->gate_open = FALSE;
	state->prisoner_gate_open = FALSE;
	state->prisoner_helped = FALSE;
	state->money_guard_paid = FALSE;
	state->saw_connected = FALSE;
	state->saw_powered = FALSE;
	state->door_open = FALSE;
}

static bool visible(const GameState* state, GameItem item)
{
	return state->items[item] == ITEM_CARRIED || state->items[item] == state->room;
}

static GameResult move(GameState* state, GameDirection direction)
{
	c8 passage = GameMap_Passage(state->room, direction);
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
	if (!GameMap_RoomReady(destination))
		return RESULT_UNBUILT;
	if (state->room == ROOM_DOOR && direction == GAME_NORTH &&
		passage == '5' && !state->door_open)
		return RESULT_DOOR_CLOSED;
	if (passage != '0' && !(state->room == ROOM_MONEY_GUARD &&
		direction == GAME_SOUTH && passage == '3' && state->money_guard_paid) &&
		!(state->room == ROOM_DOOR && direction == GAME_NORTH &&
		passage == '5' && state->door_open) &&
		!(state->room == ROOM_GUARD &&
		direction == GAME_WEST && passage == '2' && state->gate_open) &&
		!(state->room == ROOM_PRISONER_GATE && direction == GAME_WEST &&
		passage == '2' && state->prisoner_gate_open))
		return RESULT_UNBUILT;
	state->room = destination;
	state->saw_connected = FALSE;
	state->saw_powered = FALSE;
	return RESULT_MOVED;
}

GameResult GameModel_Command(GameState* state, Language language, const c8* input)
{
	c8 command[31];
	c8* object;
	c8* target;
	u8 i = 0;
	u8 j = 0;
	GameItem item;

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

	if (target)
	{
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
			equals(target, "TOMADA", "OUTLET", language))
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
		if (language == LANGUAGE_ENGLISH && matches(command, "TURN") &&
			matches(object, "ON") && matches(target, "SAW"))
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
	else
		return RESULT_UNKNOWN;

	if (equals(command, "SOLTE", "LEAVE", language))
	{
		if (state->items[item] != ITEM_CARRIED)
			return RESULT_NOT_CARRIED;
		state->items[item] = state->room;
		return RESULT_DROPPED;
	}
	if (!visible(state, item))
		return RESULT_NOT_VISIBLE;
	if (item == ITEM_SAW && equals(command, "LIGUE", "TURN", language))
	{
		if (state->room != ROOM_DOOR)
			return RESULT_NO_OUTLET;
		if (!state->saw_connected)
			return RESULT_SAW_NOT_CONNECTED;
		state->saw_powered = TRUE;
		return RESULT_SAW_POWERED;
	}
	if (equals(command, "PEGUE", "TAKE", language))
	{
		if (state->items[item] == ITEM_CARRIED)
			return RESULT_ALREADY_CARRIED;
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
	return RESULT_UNKNOWN;
}
