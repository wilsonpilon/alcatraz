#include "game_ui.h"
#include "draw.h"

extern const u8 g_Font_MGL_Sample6[];

enum { BLACK, INK, CEILING, MORTAR, BRICK, BRICK_LIGHT, FLOOR, FLOOR_LIGHT,
	STEEL, WHITE, GOLD, BED, SHEET, BLUE, RED, PANEL };

static const u8 palette[32] = {
	0x00,0, 0x11,1, 0x22,2, 0x32,2,
	0x42,2, 0x53,3, 0x04,1, 0x16,3,
	0x44,4, 0x77,7, 0x63,6, 0x43,3,
	0x66,6, 0x26,4, 0x60,1, 0x12,1
};

static void fill(u16 x, u16 y, u16 right, u16 bottom, u8 color)
{
	Draw_FillBox(x, y, right, bottom, color, VDP_OP_IMP);
}

static void line(u16 x, u16 y, u16 right, u16 bottom, u8 color)
{
	Draw_Line(x, y, right, bottom, color, VDP_OP_IMP);
}

static void text(u16 x, u16 y, const c8* value, u8 color, u8 background)
{
	Print_SetColor(color, background);
	Print_SetPosition(x, y);
	Print_DrawText(value);
}

static const c8* item_name(u8 item, Language language)
{
	bool en = language == LANGUAGE_ENGLISH;
	switch (item)
	{
	case ITEM_SHEET: return en ? "SHEET" : "LENCOL";
	case ITEM_STRIPS: return en ? "STRIPES" : "TIRAS";
	case ITEM_ROPE: return en ? "ROPE" : "CORDA";
	case ITEM_FOOD: return en ? "FOOD" : "COMIDA";
	case ITEM_KEY: return en ? "KEYS" : "CHAVE";
	case ITEM_BLANKET: return en ? "BLANKET" : "COBERTOR";
	case ITEM_MONEY: return en ? "MONEY" : "DINHEIRO";
	case ITEM_SAW: return en ? "SAW" : "SERRA";
	case ITEM_LANTERN: return en ? "FLASHLIGHT" : "LANTERNA";
	case ITEM_BATTERY: return en ? "BATTERY" : "PILHA";
	case ITEM_CARDS: return en ? "CARDS" : "BARALHO";
	case ITEM_MATCHES: return en ? "MATCHES" : "FOSFOROS";
	case ITEM_NEWSPAPER: return en ? "NEWSPAPER" : "JORNAL";
	case ITEM_WATER: return en ? "WATER" : "AGUA";
	case ITEM_MIRROR: return en ? "MIRROR" : "ESPELHO";
	case ITEM_TAPE: return en ? "TAPE" : "FITA";
	case ITEM_RECORDER: return en ? "RECORDER" : "GRAVADOR";
	case ITEM_SHOVEL: return en ? "SHOVEL" : "PA";
	case ITEM_REVOLVER: return en ? "REVOLVER" : "REVOLVER";
	case ITEM_BONE: return en ? "BONE" : "OSSO";
	case ITEM_BEVERAGE: return en ? "DRINK" : "BEBIDA";
	case ITEM_CLOTHES: return en ? "CLOTHES" : "ROUPA";
	default: return en ? "ITEM" : "ITEM";
	}
}

static const c8* fatal_message(GameResult result, Language language)
{
	bool en = language == LANGUAGE_ENGLISH;
	switch (result)
	{
	case RESULT_ELECTROCUTED: return en ? "THE ELECTRIC CHAIR KILLED YOU." : "A CADEIRA ELETRICA TE MATOU.";
	case RESULT_DARK_DEATH: return en ? "YOU FELL IN THE DARK." : "VOCE CAIU NA ESCURIDAO.";
	case RESULT_FIRE_DEATH: return en ? "THE FIRE KILLED YOU." : "O FOGO MATOU VOCE.";
	case RESULT_ASPHYXIA: return en ? "THE SMOKE CHOKED YOU." : "A FUMACA TE ASFIXIOU.";
	case RESULT_ALARM_DEATH: return en ? "THE GUARDS CAUGHT YOU." : "OS GUARDAS PEGARAM VOCE.";
	case RESULT_BEAM_DEATH: return en ? "THE BEAM TRIGGERED AN ALARM." : "O FEIXE DISPAROU O ALARME.";
	case RESULT_DOGS_DEATH: return en ? "THE DOGS ATTACKED YOU." : "OS CAES ATACARAM VOCE.";
	case RESULT_JAILER_DEATH: return en ? "THE JAILER TURNED YOU IN." : "O CARCEREIRO DENUNCIOU VOCE.";
	case RESULT_WELL_DEATH: return en ? "YOU FELL TO THE WELL'S BOTTOM." : "VOCE CAIU NO FUNDO DO POCO.";
	case RESULT_POISONED: return en ? "THE WATER WAS CONTAMINATED." : "A AGUA ESTAVA CONTAMINADA.";
	case RESULT_DRUNK: return en ? "YOU GOT DRUNK AND GAVE UP." : "VOCE SE EMBEBEDOU E SE ENTREGOU.";
	case RESULT_KILLED: return en ? "YOU WERE KILLED." : "VOCE FOI MORTO.";
	case RESULT_THREATENED: return en ? "THE THREAT GOT YOU KILLED." : "A AMEACA CUSTOU SUA VIDA.";
	case RESULT_EXAMINED_PERSON: return en ? "THEY KILLED YOU FOR LOOKING." : "MATARAM VOCE POR EXAMINAR.";
	default: return en ? "YOU DID NOT SURVIVE." : "VOCE NAO SOBREVIVEU.";
	}
}

static bool gate_is_open(const GameState* state)
{
	if (state->room == ROOM_PRISONER_GATE)
		return state->prisoner_gate_open;
	return state->gate_open;
}

static bool door_is_open(const GameState* state)
{
	if (state->room == ROOM_NEWSPAPER_DOOR)
		return state->newspaper_door_open;
	return state->door_open;
}

static void room_title(const GameState* state, Language language)
{
	c8 title[16];
	u8 room = state->room;
	const c8* value;

	if (room == ROOM_CELL)
		value = language == LANGUAGE_ENGLISH ? "ALCATRAZ  /  CELL" : "ALCATRAZ  /  CELA";
	else if (room == ROOM_GUARD)
		value = language == LANGUAGE_ENGLISH ? "ALCATRAZ  /  BARS" : "ALCATRAZ  /  GRADES";
	else if (room == ROOM_CORRIDOR)
		value = language == LANGUAGE_ENGLISH ? "ALCATRAZ  /  CORRIDOR" : "ALCATRAZ  /  CORREDOR";
	else
	{
		title[0] = 'A'; title[1] = 'L'; title[2] = 'C'; title[3] = 'A';
		title[4] = 'T'; title[5] = 'R'; title[6] = 'A'; title[7] = 'Z';
		title[8] = ' '; title[9] = '/'; title[10] = ' ';
		title[11] = 'R'; title[12] = '0' + room / 100;
		title[13] = '0' + (room / 10) % 10;
		title[14] = '0' + room % 10; title[15] = 0;
		text(8, 2, title, WHITE, RED);
		return;
	}
	text(8, 2, value, WHITE, RED);
}

void GameUI_Scene(const GameState* state, Language language)
{
	u8 x, y;
	fill(0, 0, 255, 12, RED);
	room_title(state, language);
	fill(4, 16, 151, 103, BRICK);
	fill(4, 16, 151, 25, CEILING);
	line(4, 25, 151, 25, STEEL);
	for (y = 34; y <= 76; y += 9)
	{
		line(4, y, 151, y, MORTAR);
		for (x = (y & 1) ? 13 : 4; x < 150; x += 24)
			line(x, y - 8, x, y, MORTAR);
	}
	fill(4, 82, 151, 103, FLOOR);
	line(4, 82, 151, 82, FLOOR_LIGHT);
	line(4, 103, 55, 82, FLOOR_LIGHT);
	line(100, 82, 151, 103, FLOOR_LIGHT);
	line(4, 96, 151, 96, FLOOR_LIGHT);

	if (state->room == ROOM_CELL)
	{
		fill(8, 31, 39, 81, INK);
		fill(12, 35, 35, 77, BLUE);
		for (x = 15; x < 36; x += 7)
			fill(x, 35, x + 1, 77, STEEL);
		line(12, 47, 35, 47, STEEL);
		line(12, 69, 35, 69, STEEL);
		Draw_Box(8, 31, 39, 81, MORTAR, VDP_OP_IMP);
		fill(55, 71, 133, 87, BED);
		fill(59, 67, 129, 73, BRICK_LIGHT);
		line(55, 87, 133, 87, INK);
		line(61, 88, 61, 94, INK);
		line(128, 88, 128, 94, INK);
		if (state->items[ITEM_SHEET] == state->room)
		{
			fill(62, 64, 117, 70, SHEET);
			line(65, 66, 114, 66, WHITE);
		}
		fill(119, 63, 130, 69, WHITE);
	}
	else
	{
		fill(48, 34, 98, 81, INK);
		fill(54, 39, 92, 80, BLUE);
		line(4, 26, 48, 34, STEEL);
		line(151, 26, 98, 34, STEEL);
		line(4, 82, 48, 81, FLOOR_LIGHT);
		line(151, 82, 98, 81, FLOOR_LIGHT);
		if (state->room == ROOM_GUARD || state->room == ROOM_CORRIDOR ||
			state->room == ROOM_PRISONER_GATE)
		{
			x = state->room == ROOM_CORRIDOR ? 113 : 12;
			fill(x, 31, x + 29, 81, INK);
			Draw_Box(x, 31, x + 29, 81, STEEL, VDP_OP_IMP);
			if (!gate_is_open(state))
			{
				for (y = x + 4; y < x + 28; y += 6)
					fill(y, 33, y + 1, 79, STEEL);
				line(x + 1, 48, x + 28, 48, STEEL);
				line(x + 1, 69, x + 28, 69, STEEL);
			}
			else
			{
				line(x + 4, 33, x + 13, 79, STEEL);
				line(x + 10, 33, x + 19, 79, STEEL);
			}
		}
		if (state->room == ROOM_DOOR || state->room == ROOM_NEWSPAPER_DOOR)
		{
			fill(54, 39, 92, 80, door_is_open(state) ? INK : BRICK);
			Draw_Box(54, 39, 92, 80, STEEL, VDP_OP_IMP);
			if (!door_is_open(state))
			{
				line(58, 42, 88, 42, BRICK_LIGHT);
				fill(83, 58, 87, 62, GOLD);
			}
			fill(110, 53, 123, 69, STEEL);
			fill(113, 56, 120, 66, INK);
			fill(115, 58, 116, 61, WHITE);
			fill(117, 62, 118, 65, WHITE);
		}
		if ((state->room == ROOM_GUARD && !state->guard_gone) ||
			(state->room == ROOM_MONEY_GUARD && !state->money_guard_paid) ||
			(state->room == ROOM_JAILER && !state->jailer_gone))
		{
			fill(108, 38, 118, 47, GOLD);
			fill(105, 34, 121, 37, INK);
			fill(108, 30, 118, 33, BLUE);
			fill(104, 48, 122, 67, BLUE);
			fill(109, 49, 116, 62, FLOOR_LIGHT);
			fill(105, 68, 110, 82, INK);
			fill(116, 68, 121, 82, INK);
			fill(101, 51, 104, 65, GOLD);
			fill(122, 51, 125, 65, GOLD);
		}
		if (state->room == ROOM_FIRE && !state->fire_out)
		{
			line(63, 81, 72, 53, GOLD);
			line(72, 53, 80, 81, RED);
			line(78, 81, 87, 48, GOLD);
			line(87, 48, 96, 81, RED);
		}
		if (state->room == ROOM_ALARM)
		{
			fill(74, 37, 89, 46, state->alarm_disabled ? STEEL : RED);
			Draw_Box(74, 37, 89, 46, WHITE, VDP_OP_IMP);
			line(81, 46, 81, 52, GOLD);
		}
		if (state->room == ROOM_LIGHT_BEAM && !state->beam_redirected)
		{
			line(49, 45, 98, 68, GOLD);
			line(49, 48, 98, 71, WHITE);
		}
		if (state->room == ROOM_DOGS)
		{
			fill(58, 67, 74, 77, BLUE);
			fill(61, 62, 71, 68, GOLD);
			fill(84, 67, 100, 77, BLUE);
			fill(87, 62, 97, 68, GOLD);
			if (state->dogs_asleep)
			{
				line(62, 64, 65, 64, INK);
				line(89, 64, 92, 64, INK);
			}
		}
		if (state->room == ROOM_WELL)
		{
			Draw_Box(63, 60, 99, 82, STEEL, VDP_OP_IMP);
			fill(67, 65, 95, 78, INK);
			line(63, 60, 99, 60, WHITE);
			if (state->rope_in_well)
				line(81, 34, 81, 75, GOLD);
		}
		if (state->room == ROOM_PRISONER)
		{
			fill(105, 38, 117, 47, GOLD);
			fill(102, 34, 120, 37, INK);
			fill(106, 30, 116, 33, BLUE);
			fill(103, 48, 120, 67, BLUE);
			fill(108, 49, 115, 62, FLOOR_LIGHT);
			fill(104, 68, 109, 81, INK);
			fill(115, 68, 120, 81, INK);
		}
		if (state->room == ROOM_EARTH)
		{
			fill(57, 73, 99, 82, BED);
			line(57, 73, 77, 65, BRICK_LIGHT);
			line(77, 65, 99, 73, BRICK_LIGHT);
			if (state->earth_dug)
			{
				fill(70, 70, 87, 82, INK);
				line(70, 70, 87, 70, STEEL);
			}
		}
		if (state->room == ROOM_COURTYARD)
		{
			fill(4, 16, 151, 81, BLUE);
			fill(4, 72, 151, 82, FLOOR);
			fill(20, 33, 134, 72, STEEL);
			for (x = 25; x < 134; x += 12)
				line(x, 34, x, 72, INK);
			line(12, 72, 143, 72, INK);
			fill(119, 27, 128, 36, GOLD);
		}
	}
	if (state->items[ITEM_SHEET] == state->room && state->room != ROOM_CELL)
		fill(65, 91, 83, 96, SHEET);
	if (state->items[ITEM_STRIPS] == state->room)
	{
		line(80, 95, 98, 91, WHITE);
		line(83, 98, 104, 94, SHEET);
	}
	if (state->items[ITEM_ROPE] == state->room)
	{
		line(80, 96, 93, 92, GOLD);
		line(93, 92, 102, 97, GOLD);
		line(102, 97, 110, 93, GOLD);
	}
	if (state->items[ITEM_FOOD] == state->room)
	{
		fill(48, 88, 61, 94, BED);
		line(50, 89, 59, 89, GOLD);
	}
	if (state->items[ITEM_KEY] == state->room)
	{
		line(114, 95, 125, 95, GOLD);
		Draw_Box(111, 92, 115, 97, GOLD, VDP_OP_IMP);
		line(123, 95, 123, 98, GOLD);
	}
	if (state->items[ITEM_BLANKET] == state->room)
	{
		fill(62, 89, 84, 96, SHEET);
		line(65, 91, 81, 91, WHITE);
	}
	if (state->items[ITEM_MONEY] == state->room)
	{
		fill(105, 89, 120, 96, GOLD);
		line(108, 91, 117, 91, WHITE);
	}
	if (state->items[ITEM_SAW] == state->room)
	{
		line(72, 94, 112, 94, STEEL);
		for (x = 76; x < 111; x += 6)
			line(x, 94, x + 3, 98, STEEL);
		fill(109, 91, 115, 97, GOLD);
	}
	if (state->items[ITEM_LANTERN] == state->room)
	{
		fill(80, 88, 94, 95, GOLD);
		fill(92, 89, 98, 94, STEEL);
		fill(83, 90, 90, 93, WHITE);
	}
	for (x = ITEM_BATTERY; x < ITEM_COUNT; ++x)
	{
		if (state->items[x] != state->room)
			continue;
		if (x == ITEM_SHOVEL)
		{
			line(78, 91, 96, 98, STEEL);
			line(75, 89, 84, 89, STEEL);
			line(77, 88, 82, 91, STEEL);
			continue;
		}
		if (x == ITEM_REVOLVER)
		{
			fill(68, 91, 87, 95, STEEL);
			line(84, 95, 80, 99, STEEL);
			continue;
		}
		if (x == ITEM_BONE)
		{
			line(69, 92, 83, 98, WHITE);
			fill(67, 91, 70, 94, WHITE);
			fill(82, 96, 85, 99, WHITE);
			continue;
		}
		if (x == ITEM_BEVERAGE)
		{
			fill(72, 89, 80, 98, BLUE);
			line(73, 92, 79, 92, WHITE);
			continue;
		}
		if (x == ITEM_CLOTHES)
		{
			line(71, 90, 77, 93, SHEET);
			line(77, 93, 83, 90, SHEET);
			line(71, 90, 72, 98, SHEET);
			line(83, 90, 82, 98, SHEET);
			continue;
		}
		fill(62 + (x - ITEM_BATTERY) * 5, 90, 67 + (x - ITEM_BATTERY) * 5, 95, GOLD);
		line(63 + (x - ITEM_BATTERY) * 5, 92, 66 + (x - ITEM_BATTERY) * 5, 92, WHITE);
	}
	VDP_CommandWait();
}

// Icones 8x8: cor principal, cor de destaque, 8 linhas principais, 8 de destaque.
static const u8 item_icons[ITEM_COUNT * 18] = {
	SHEET, WHITE, 0x00,0x7E,0x7E,0x7E,0x7E,0x7E,0x7E,0x00, 0x00,0x00,0x00,0x7E,0x00,0x00,0x00,0x00,
	SHEET, SHEET, 0x60,0x30,0x18,0x0C,0x60,0x30,0x18,0x0C, 0,0,0,0,0,0,0,0,
	GOLD, BED, 0x3C,0x42,0x81,0x81,0x81,0x81,0x42,0x3C, 0x00,0x00,0x3C,0x42,0x42,0x3C,0x00,0x00,
	BED, GOLD, 0x00,0x3C,0x7E,0xFF,0xFF,0xFF,0x7E,0x00, 0x00,0x00,0x24,0x00,0x24,0x00,0x00,0x00,
	GOLD, GOLD, 0x3C,0x66,0x66,0x3C,0x18,0x1C,0x18,0x1C, 0,0,0,0,0,0,0,0,
	BED, RED, 0x00,0x7E,0x7E,0x7E,0x7E,0x7E,0x7E,0x00, 0x00,0x00,0x7E,0x00,0x00,0x7E,0x00,0x00,
	BLUE, WHITE, 0x00,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0x00, 0x00,0x00,0x3C,0x18,0x18,0x3C,0x00,0x00,
	STEEL, GOLD, 0x00,0x00,0xF8,0xF8,0xA8,0x00,0x00,0x00, 0x00,0x07,0x07,0x07,0x07,0x00,0x00,0x00,
	STEEL, GOLD, 0x00,0x7E,0x3C,0x3C,0x3C,0x3C,0x3C,0x3C, 0x7E,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
	STEEL, GOLD, 0x00,0x7E,0x7E,0x7E,0x7E,0x7E,0x7E,0x7E, 0x18,0x00,0x7E,0x7E,0x00,0x00,0x00,0x00,
	WHITE, RED, 0x3C,0x7E,0x7E,0x7E,0x7E,0x7E,0x7E,0x3C, 0x00,0x00,0x66,0x7E,0x3C,0x18,0x00,0x00,
	BED, RED, 0x00,0x00,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA, 0xAA,0xAA,0x00,0x00,0x00,0x00,0x00,0x00,
	WHITE, STEEL, 0x00,0x7E,0x7E,0x7E,0x7E,0x7E,0x7E,0x00, 0x00,0x3C,0x00,0x5A,0x00,0x5A,0x00,0x00,
	BLUE, WHITE, 0x18,0x18,0x3C,0x7E,0x7E,0x7E,0x3C,0x00, 0x00,0x00,0x00,0x40,0x40,0x00,0x00,0x00,
	GOLD, WHITE, 0x3C,0x7E,0x7E,0x7E,0x7E,0x3C,0x18,0x18, 0x00,0x3C,0x3C,0x3C,0x00,0x00,0x00,0x00,
	STEEL, WHITE, 0x00,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0x00, 0x00,0x00,0x66,0x66,0x00,0x3C,0x00,0x00,
	BED, WHITE, 0x00,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0x00, 0x00,0x00,0x78,0x78,0x78,0x78,0x00,0x00,
	STEEL, BED, 0x00,0x00,0x00,0x00,0x3C,0x7E,0x7E,0x3C, 0x3C,0x18,0x18,0x18,0x00,0x00,0x00,0x00,
	STEEL, BED, 0x00,0xFE,0xFE,0x1C,0x00,0x00,0x00,0x00, 0x00,0x00,0x00,0x06,0x06,0x06,0x06,0x00,
	WHITE, WHITE, 0x66,0xE7,0x18,0x18,0x18,0x18,0xE7,0x66, 0,0,0,0,0,0,0,0,
	RED, WHITE, 0x18,0x18,0x3C,0x7E,0x7E,0x7E,0x7E,0x3C, 0x00,0x00,0x00,0x00,0x7E,0x00,0x00,0x00,
	SHEET, BRICK, 0xE7,0xFF,0xFF,0x7E,0x7E,0x7E,0x7E,0x7E, 0x00,0x00,0x00,0x7E,0x00,0x7E,0x00,0x00
};

static void icon(u8 y, const u8* bits, u8 color)
{
	u8 row, col, start;
	for (row = 0; row < 8; ++row)
		for (col = 0; col < 8; ++col)
		{
			if (!(bits[row] & (0x80 >> col)))
				continue;
			start = col;
			while (col < 7 && (bits[row] & (0x80 >> (col + 1))))
				++col;
			fill(166 + start, y + row, 166 + col, y + row, color);
		}
}

void GameUI_Inventory(const GameState* state, Language language)
{
	u8 i;
	const u8* p;
	u8 y = 33;
	fill(158, 16, 251, 103, PANEL);
	Draw_Box(158, 16, 251, 103, STEEL, VDP_OP_IMP);
	text(164, 21, language == LANGUAGE_ENGLISH ? "INVENTORY" : "INVENTARIO", GOLD, PANEL);
	for (i = 0; i < ITEM_COUNT; ++i)
	{
		if (state->items[i] != ITEM_CARRIED)
			continue;
		p = item_icons + i * 18;
		icon(y, p + 2, p[0]);
		icon(y, p + 10, p[1]);
		text(182, y + 1, item_name(i, language), WHITE, PANEL);
		y += 10;
	}
	if (y == 33)
		text(166, 40, language == LANGUAGE_ENGLISH ? "EMPTY" : "VAZIO", WHITE, PANEL);
	VDP_CommandWait();
}

static void description(const GameState* state, Language language)
{
	c8 objects[81];
	u8 len = 0;
	u8 i;
	bool any = FALSE;
	bool en = language == LANGUAGE_ENGLISH;
	const c8* word;
	if (state->room == ROOM_CELL)
		word = en ? "YOU ARE IN YOUR CELL." : "VOCE ESTA EM SUA CELA.";
	else if (state->room == ROOM_GUARD)
		word = en ? "YOU ARE BY THE BARS." : "VOCE ESTA JUNTO AS GRADES.";
	else if (state->room == ROOM_CORRIDOR)
		word = en ? "YOU ARE IN THE CORRIDOR." : "VOCE ESTA NO CORREDOR.";
	else if (state->room == ROOM_PRISONER)
		word = en ? "YOU ARE IN THE INMATE'S CELL." : "VOCE ESTA NA CELA DO PRESO.";
	else if (state->room == ROOM_SAW)
		word = en ? "YOU ARE BY THE SAW." : "VOCE ESTA JUNTO A SERRA.";
	else if (state->room == ROOM_MONEY_GUARD)
		word = state->money_guard_paid ?
			(en ? "THE SOUTH PASSAGE IS OPEN." : "A PASSAGEM SUL ESTA ABERTA.") :
			(en ? "A GUARD BLOCKS THE SOUTH PASSAGE." :
				"UM GUARDA BLOQUEIA A PASSAGEM SUL.");
	else if (state->room == ROOM_DOOR)
		word = state->door_open ?
			(en ? "THE DOOR IS CUT OPEN." : "A PORTA FOI CORTADA.") :
			(en ? "YOU ARE BY A LOCKED DOOR." : "VOCE ESTA JUNTO A UMA PORTA TRANCADA.");
	else if (state->room == ROOM_NEWSPAPER_DOOR)
		word = state->newspaper_door_open ?
			(en ? "THE BURNED NEWSPAPER OPENED THE DOOR." : "O JORNAL QUEIMADO ABRIU A PORTA.") :
			(en ? "A LOCKED DOOR BLOCKS THE HALL." : "UMA PORTA TRANCADA BLOQUEIA O HALL.");
	else if (state->room == ROOM_FIRE)
		word = state->fire_out ?
			(en ? "THE FIRE IS OUT." : "O FOGO FOI APAGADO.") :
			(en ? "FIRE BLOCKS THE NORTH PASSAGE." : "FOGO BLOQUEIA A PASSAGEM NORTE.");
	else if (state->room == ROOM_ALARM)
		word = state->alarm_disabled ?
			(en ? "THE ALARM IS QUIET." : "O ALARME ESTA DESATIVADO.") :
			(en ? "THE ALARM BLOCKS THE PASSAGE." : "O ALARME BLOQUEIA A PASSAGEM.");
	else if (state->room == ROOM_LIGHT_BEAM)
		word = state->beam_redirected ?
			(en ? "THE MIRROR DIVERTS THE BEAM." : "O ESPELHO DESVIA O FEIXE.") :
			(en ? "A BEAM OF LIGHT CUTS THE HALL." : "UM FEIXE DE LUZ CORTA O HALL.");
	else if (state->room == ROOM_DOGS)
		word = state->dogs_asleep ?
			(en ? "THE DOGS ARE ASLEEP." : "OS CAES ESTAO DORMINDO.") :
			(en ? "DOGS GUARD THE PASSAGE." : "CAES GUARDAM A PASSAGEM.");
	else if (state->room == ROOM_JAILER)
		word = state->jailer_gone ?
			(en ? "THE JAILER HAS LEFT." : "O CARCEREIRO FOI EMBORA.") :
			(en ? "THE JAILER BLOCKS THE PASSAGE." : "O CARCEREIRO BLOQUEIA A PASSAGEM.");
	else if (state->room == ROOM_WELL)
		word = state->rope_in_well ?
			(en ? "THE ROPE IS SECURED TO THE WELL." : "A CORDA ESTA PRESA AO POCO.") :
			(en ? "A DEEP WELL OPENS BELOW." : "UM POCO PROFUNDO SE ABRE ABAIXO.");
	else if (state->room == ROOM_SHOVEL)
		word = en ? "A SHOVEL LIES IN THE CORNER." : "HA UMA PA NO CANTO.";
	else if (state->room == ROOM_EARTH)
		word = state->earth_dug ?
			(en ? "A PASSAGE LEADS SOUTH." : "UMA PASSAGEM LEVA AO SUL.") :
			(en ? "PACKED EARTH BLOCKS THE SOUTH PASSAGE." :
				"TERRA BLOQUEIA A PASSAGEM AO SUL.");
	else if (state->room == ROOM_COURTYARD)
		word = en ? "YOU ARE OUTSIDE, IN THE COURTYARD." :
			"VOCE ESTA FORA, NO PATIO.";
	else if (state->room == ROOM_BEVERAGE)
		word = en ? "A DRINK IS LEFT HERE." : "HA UMA BEBIDA AQUI.";
	else if (state->room == ROOM_BONE)
		word = en ? "A BONE LIES ON THE FLOOR." : "HA UM OSSO NO CHAO.";
	else if (state->room == ROOM_CLOTHES)
		word = en ? "CLOTHES ARE LEFT HERE." : "HA ROUPA AQUI.";
	else if (state->room == ROOM_REVOLVER)
		word = en ? "A REVOLVER AND FLASHLIGHT LIE HERE." :
			"HA UM REVOLVER E UMA LANTERNA AQUI.";
	else
	{
		objects[0] = 'R';
		objects[1] = '0' + state->room / 100;
		objects[2] = '0' + (state->room / 10) % 10;
		objects[3] = '0' + state->room % 10;
		objects[4] = 0;
		text(8, 119, en ? "YOU ARE IN ROOM" : "VOCE ESTA NA SALA", WHITE, INK);
		text(116, 119, objects, GOLD, INK);
		word = 0;
	}
	if (word)
		text(8, 119, word, WHITE, INK);
	word = en ? "HERE: " : "AQUI: ";
	while (*word) objects[len++] = *word++;
	for (i = 0; i < ITEM_COUNT + 5; ++i)
	{
		if (i == 0)
		{
			if (state->room != ROOM_CELL) continue;
			word = en ? "BED" : "CAMA";
		}
		else if (i == 1)
		{
			if ((state->room != ROOM_GUARD || state->guard_gone) &&
				(state->room != ROOM_MONEY_GUARD || state->money_guard_paid)) continue;
			word = en ? "OFFICER" : "GUARDA";
		}
		else if (i == 2)
		{
			if (state->room != ROOM_PRISONER) continue;
			word = en ? "PRISONER" : "PRESIDIARIO";
		}
		else if (i == 3)
		{
			if (state->room != ROOM_DOOR) continue;
			word = en ? "DOOR" : "PORTA";
		}
		else if (i == 4)
		{
			if (state->room != ROOM_DOOR) continue;
			word = en ? "OUTLET" : "TOMADA";
		}
		else
		{
			if (state->items[i - 5] != state->room) continue;
			word = item_name(i - 5, language);
		}
		if (any && len < sizeof(objects) - 2) { objects[len++] = ','; objects[len++] = ' '; }
		while (*word && len < sizeof(objects) - 1) objects[len++] = *word++;
		any = TRUE;
	}
	if (!any)
	{
		word = en ? "NOTHING" : "NADA";
		while (*word) objects[len++] = *word++;
	}
	objects[len] = 0;
	text(8, 130, objects, WHITE, INK);
	if (state->room == ROOM_CELL)
	{
		text(8, 141, en ? "WEST: BARS AND CORRIDOR." : "OESTE: GRADES E CORREDOR.", WHITE, INK);
		text(8, 152, en ? "OTHER DIRECTIONS: WALLS." : "DEMAIS DIRECOES: PAREDES.", WHITE, INK);
	}
	else if (state->room == ROOM_GUARD)
	{
		text(8, 141, en ? "EAST: CELL. WEST: CORRIDOR." : "LESTE: CELA. OESTE: CORREDOR.", WHITE, INK);
		text(8, 152, state->gate_open ?
			(en ? "THE BARS ARE OPEN." : "AS GRADES ESTAO ABERTAS.") :
			(en ? "THE BARS ARE CLOSED." : "AS GRADES ESTAO FECHADAS."), WHITE, INK);
	}
	else if (state->room == ROOM_PRISONER)
	{
		text(8, 141, en ? "EAST: CORRIDOR." : "LESTE: CORREDOR.", WHITE, INK);
		text(8, 152, state->prisoner_helped ?
			(en ? "THE INMATE THANKS YOU." : "O PRESO AGRADECE.") :
			(en ? "THE INMATE WANTS FOOD." : "O PRESO QUER COMIDA."), WHITE, INK);
	}
	else if (state->room == ROOM_SAW)
	{
		text(8, 141, en ? "SOUTH: CORRIDOR." : "SUL: CORREDOR.", WHITE, INK);
		text(8, 152, en ? "THE SAW IS HERE." : "A SERRA ESTA AQUI.", WHITE, INK);
	}
	else if (state->room == ROOM_MONEY_GUARD)
	{
		text(8, 141, en ? "WEST: HALL. SOUTH: GUARD." : "OESTE: CORREDOR. SUL: GUARDA.", WHITE, INK);
		text(8, 152, state->money_guard_paid ?
			(en ? "THE SOUTH PASSAGE IS OPEN." : "A PASSAGEM SUL ESTA ABERTA.") :
			(en ? "PAY THE GUARD TO PASS." : "PAGUE O GUARDA PARA PASSAR."), WHITE, INK);
	}
	else if (state->room == ROOM_DOOR)
	{
		text(8, 141, state->door_open ?
			(en ? "NORTH: OPEN PASSAGE." : "NORTE: PASSAGEM ABERTA.") :
			(en ? "NORTH: LOCKED DOOR." : "NORTE: PORTA TRANCADA."), WHITE, INK);
		text(8, 152, state->saw_connected ?
			(en ? "THE SAW IS AT THE OUTLET." : "A SERRA ESTA NA TOMADA.") :
			(en ? "AN OUTLET IS BESIDE THE DOOR." : "HA UMA TOMADA AO LADO."), WHITE, INK);
	}
	else if (state->room == ROOM_PRISONER_GATE)
	{
		text(8, 141, en ? "NORTH: HALL. WEST: BARS." : "NORTE: CORREDOR. OESTE: GRADES.", WHITE, INK);
		text(8, 152, state->prisoner_gate_open ?
			(en ? "THE BARS ARE OPEN." : "AS GRADES ESTAO ABERTAS.") :
			(en ? "THE BARS ARE CLOSED." : "AS GRADES ESTAO FECHADAS."), WHITE, INK);
	}
	else
	{
		text(8, 141, en ? "FOLLOW THE OPEN PASSAGES." : "SIGA AS PASSAGENS ABERTAS.", WHITE, INK);
		text(8, 152, en ? "WALLS BLOCK THE OTHER WAYS." : "AS PAREDES BLOQUEIAM AS OUTRAS.", WHITE, INK);
	}
}

void GameUI_Result(const GameState* state, Language language, GameResult result)
{
	bool en = language == LANGUAGE_ENGLISH;
	const c8* message;
	fill(4, 114, 251, 183, INK);
	if (result == RESULT_LOOK || result == RESULT_EMPTY || result == RESULT_MOVED)
	{
		description(state, language);
		return;
	}
	if (GameModel_IsFatal(result))
	{
		text(8, 118, fatal_message(result, language), WHITE, INK);
		text(8, 132, en ? "GAME OVER" : "FIM DE JOGO", RED, INK);
		text(8, 149, en ? "Y: PLAY AGAIN  N: EXIT" :
			"S: JOGAR DE NOVO  N: SAIR", GOLD, INK);
		return;
	}
	switch (result)
	{
	case RESULT_INVENTORY: message = en ? "YOUR ITEMS ARE SHOWN ABOVE." : "SEUS ITENS ESTAO ACIMA."; break;
	case RESULT_WALL: message = en ? "A WALL BLOCKS THE WAY." : "UMA PAREDE BLOQUEIA A PASSAGEM."; break;
	case RESULT_UNBUILT: message = en ? "THIS ROOM IS NOT READY YET." : "ESSA SALA AINDA NAO ESTA PRONTA."; break;
	case RESULT_BARS_CLOSED: message = en ? "THE BARS BLOCK YOUR WAY." : "AS GRADES IMPEDEM A PASSAGEM."; break;
	case RESULT_GUARD_BLOCKS: message = en ? "THE GUARD BLOCKS YOUR WAY." : "O GUARDA IMPEDE A PASSAGEM."; break;
	case RESULT_GUARD_PAID: message = en ? "THE GUARD LET YOU PASS." : "O GUARDA DEIXOU VOCE PASSAR."; break;
	case RESULT_GUARD_ALREADY: message = en ? "YOU ALREADY PAID THE GUARD." : "VOCE JA PAGOU O GUARDA."; break;
	case RESULT_TAKEN: message = en ? "TAKEN." : "PEGOU."; break;
	case RESULT_DROPPED: message = en ? "LEFT HERE." : "DEIXOU AQUI."; break;
	case RESULT_ALREADY_CARRIED: message = en ? "YOU ALREADY HAVE IT." : "VOCE JA ESTA CARREGANDO."; break;
	case RESULT_NOT_CARRIED: message = en ? "YOU ARE NOT CARRYING IT." : "VOCE NAO ESTA CARREGANDO."; break;
	case RESULT_NOT_VISIBLE: message = en ? "YOU CANNOT SEE IT HERE." : "VOCE NAO VE ISSO AQUI."; break;
	case RESULT_FIXED_BED: message = en ? "THE BED CANNOT BE MOVED." : "NAO DA PARA PEGAR A CAMA."; break;
	case RESULT_EXAMINE_BED: message = en ? "THE BED IS MADE OF BRICKS." : "A CAMA E FEITA DE TIJOLOS."; break;
	case RESULT_EXAMINE_ITEM: message = en ? "IT IS ORDINARY." : "E COMUM."; break;
	case RESULT_TORN: message = en ? "THE SHEET IS NOW STRIPES." : "O LENCOL VIROU TIRAS."; break;
	case RESULT_TIED: message = en ? "THE STRIPES BECAME A ROPE." : "AS TIRAS VIRARAM UMA CORDA."; break;
	case RESULT_GUARD_LEFT:
		text(8, 119, en ? "THE OFFICER BROUGHT FOOD" : "O GUARDA TROUXE COMIDA", WHITE, INK);
		text(8, 130, en ? "AND LEFT THE KEYS OUTSIDE." : "E DEIXOU A CHAVE LA FORA.", WHITE, INK);
		return;
	case RESULT_NO_GUARD: message = en ? "THE OFFICER IS NOT HERE." : "O GUARDA NAO ESTA AQUI."; break;
	case RESULT_NO_BARS: message = en ? "THERE ARE NO BARS HERE." : "NAO HA GRADES AQUI."; break;
	case RESULT_ROPE_TIED: message = en ? "THE ROPE IS TIED TO THE BARS." : "CORDA AMARRADA NAS GRADES."; break;
	case RESULT_ROPE_HIT: message = en ? "THE ROPE TOUCHED SOMETHING." : "A CORDA TOCOU EM ALGO."; break;
	case RESULT_NOTHING: message = en ? "NOTHING HAPPENED." : "NADA ACONTECEU."; break;
	case RESULT_KEY_FOUND: message = en ? "THE KEYS CAME WITH THE ROPE!" : "A CHAVE VEIO COM A CORDA!"; break;
	case RESULT_GATE_OPEN: message = en ? "THE BARS ARE OPEN!" : "AS GRADES ABRIRAM!"; break;
	case RESULT_GATE_ALREADY: message = en ? "THE BARS ARE ALREADY OPEN." : "AS GRADES JA ESTAO ABERTAS."; break;
	case RESULT_NO_PRISONER: message = en ? "THE INMATE IS NOT HERE." : "O PRESIDIARIO NAO ESTA AQUI."; break;
	case RESULT_PRISONER_TRADE:
		text(8, 119, en ? "THE INMATE TOOK THE FOOD" : "O PRESIDIARIO ACEITOU A COMIDA", WHITE, INK);
		text(8, 130, en ? "AND GAVE YOU MONEY." : "E DEU DINHEIRO A VOCE.", WHITE, INK);
		return;
	case RESULT_PRISONER_ALREADY: message = en ? "THE INMATE ALREADY HELPED YOU." : "O PRESIDIARIO JA AJUDOU VOCE."; break;
	case RESULT_NO_OUTLET: message = en ? "THERE IS NO OUTLET HERE." : "NAO HA TOMADA AQUI."; break;
	case RESULT_SAW_CONNECTED: message = en ? "THE SAW IS CONNECTED." : "A SERRA ESTA NA TOMADA."; break;
	case RESULT_SAW_NOT_CONNECTED: message = en ? "CONNECT THE SAW FIRST." : "COLOQUE A SERRA NA TOMADA."; break;
	case RESULT_SAW_POWERED: message = en ? "THE SAW IS ON." : "A SERRA ESTA LIGADA."; break;
	case RESULT_SAW_NOT_POWERED: message = en ? "TURN ON THE SAW FIRST." : "LIGUE A SERRA PRIMEIRO."; break;
	case RESULT_DOOR_CLOSED: message = en ? "THE DOOR IS LOCKED." : "A PORTA ESTA TRANCADA."; break;
	case RESULT_DOOR_CUT: message = en ? "THE DOOR FELL APART." : "A PORTA CAIU EM PEDACOS."; break;
	case RESULT_DOOR_ALREADY: message = en ? "THE DOOR IS ALREADY OPEN." : "A PORTA JA ESTA ABERTA."; break;
	case RESULT_EARTH_BLOCKS: message = en ? "EARTH BLOCKS THE WAY." : "A TERRA BLOQUEIA A PASSAGEM."; break;
	case RESULT_EARTH_DUG: message = en ? "THE SHOVEL OPENED A PASSAGE." : "A PA ABRIU UMA PASSAGEM."; break;
	case RESULT_EARTH_ALREADY: message = en ? "THE PASSAGE IS ALREADY OPEN." : "A PASSAGEM JA ESTA ABERTA."; break;
	case RESULT_CLOTHES_FIT: message = en ? "THE CLOTHES FIT PERFECTLY." : "A ROUPA CAIU PERFEITAMENTE."; break;
	case RESULT_SHOT: message = en ? "BANG!" : "BANG!"; break;
	case RESULT_BONE_NOT_FOOD: message = en ? "THAT IS NOT FOOD." : "ISSO NAO E COMIDA."; break;
	case RESULT_EXAMINE_DOGS: message = en ? "THEY ARE POLICE DOGS." : "SAO CAES POLICIAIS."; break;
	case RESULT_LANTERN_NO_BATTERY: message = en ? "THE FLASHLIGHT NEEDS A BATTERY." : "A LANTERNA PRECISA DE PILHA."; break;
	case RESULT_RECORDER_INCOMPLETE: message = en ? "THE RECORDER NEEDS A BATTERY AND TAPE." : "O GRAVADOR PRECISA DE PILHA E FITA."; break;
	case RESULT_ITEM_INSTALLED: message = en ? "THE PART IS INSTALLED." : "A PECA ESTA INSTALADA."; break;
	case RESULT_PART_REMOVED: message = en ? "THE BATTERY IS REMOVED." : "A PILHA FOI RETIRADA."; break;
	case RESULT_LANTERN_ON: message = en ? "THE FLASHLIGHT IS ON." : "A LANTERNA ESTA LIGADA."; break;
	case RESULT_NEWSPAPER_SET: message = en ? "THE NEWSPAPER IS UNDER THE DOOR." : "O JORNAL ESTA SOB A PORTA."; break;
	case RESULT_NEWSPAPER_BURNED: message = en ? "THE DOOR IS OPEN." : "A PORTA ESTA ABERTA."; break;
	case RESULT_FIRE_OUT: message = en ? "THE BLANKET PUT OUT THE FIRE." : "O COBERTOR APAGOU O FOGO."; break;
	case RESULT_ALARM_DISABLED: message = en ? "THE ALARM IS DISABLED." : "O ALARME FOI DESATIVADO."; break;
	case RESULT_BEAM_REDIRECTED: message = en ? "THE MIRROR REDIRECTS THE BEAM." : "O ESPELHO DESVIA O FEIXE."; break;
	case RESULT_RECORDER_ON: message = en ? "THE RECORDER PLAYS; THE DOGS SLEEP." : "O GRAVADOR TOCA; OS CAES DORMEM."; break;
	case RESULT_JAILER_LEFT: message = en ? "THE JAILER TAKES THE CARDS AND LEAVES." : "O CARCEREIRO PEGA O BARALHO E SAI."; break;
	case RESULT_ROPE_SECURED: message = en ? "THE ROPE IS SECURED TO THE WELL." : "A CORDA ESTA PRESA AO POCO."; break;
	case RESULT_ESCAPED:
		text(8, 119, en ? "YOU ESCAPED FROM ALCATRAZ!" : "VOCE ESCAPOU DE ALCATRAZ!", GOLD, INK);
		text(8, 130, en ? "PRESS ESC TO RETURN." : "APERTE ESC PARA SAIR.", WHITE, INK);
		return;
	case RESULT_WASTED: message = en ? "OK, BUT IT IS A WASTE." : "OK, MAS E UM DESPERDICIO."; break;
	case RESULT_USELESS: message = en ? "OK, IT SEEMED USELESS ANYWAY." : "OK, NAO PARECIA MUITO UTIL."; break;
	case RESULT_BAD_FOOD: message = en ? "IT WAS BAD... NEEDS SEASONING." : "NAO ESTAVA BOA... SEM TEMPERO."; break;
	case RESULT_LOST: message = en ? "YOU LOST THE OBJECT." : "VOCE PERDEU O OBJETO."; break;
	case RESULT_BROKEN: message = en ? "OK... IT IS DONE." : "OK... ESTA FEITO."; break;
	case RESULT_WHY: message = en ? "OK, BUT I DON'T KNOW WHY." : "OK, MAS NAO SEI PORQUE FEZ ISSO."; break;
	case RESULT_TIDY_BED: message = en ? "THE BED LOOKS VERY NEAT." : "FICOU MUITO ARRUMADA..."; break;
	case RESULT_BED_MASONRY: message = en ? "NO, THE BED IS MASONRY." : "NAO DA, A CAMA E DE ALVENARIA."; break;
	case RESULT_DOOR_LOCKED: message = en ? "IT IS LOCKED." : "ESTA TRANCADA."; break;
	case RESULT_NO_DOOR: message = en ? "THERE IS NO DOOR HERE." : "NAO HA NENHUMA PORTA POR PERTO."; break;
	case RESULT_INPUT_FULL: message = en ? "LIMIT: 30 LETTERS OR SPACES." : "LIMITE: 30 LETRAS OU ESPACOS."; break;
	default: message = en ? "COMMAND NOT AVAILABLE YET." : "COMANDO AINDA NAO DISPONIVEL."; break;
	}
	text(8, 119, message, WHITE, INK);
}

void GameUI_Input(const c8* input)
{
	fill(4, 188, 251, 205, BLACK);
	text(8, 193, ">", GOLD, BLACK);
	text(20, 193, input, WHITE, BLACK);
	VDP_CommandWait();
}

void GameUI_Map(const GameState* state, Language language)
{
	enum { COLUMNS = 14, ROWS = 10, ORIGIN_X = 16, ORIGIN_Y = 17, PITCH_X = 16, PITCH_Y = 17 };
	bool en = language == LANGUAGE_ENGLISH;
	u8 room, column, row, fill_color, border_color;
	u16 x, y, middle_x, middle_y;
	bool known;

	VDP_EnableDisplay(FALSE);
	fill(0, 0, 255, 211, BLACK);
	fill(0, 0, 255, 12, RED);
	text(8, 2, state->map_revealed ? (en ? "ALCATRAZ  /  FULL MAP" : "ALCATRAZ  /  MAPA COMPLETO") :
		(en ? "ALCATRAZ  /  MAP" : "ALCATRAZ  /  MAPA"), WHITE, RED);
	for (room = 1; room <= GAME_ROOM_COUNT; ++room)
	{
		column = (room - 1) % COLUMNS;
		row = (room - 1) / COLUMNS;
		x = ORIGIN_X + column * PITCH_X + 3;
		y = ORIGIN_Y + row * PITCH_Y + 3;
		known = state->map_revealed || GameModel_IsVisited(state, room);
		if (!known)
		{
			fill(x, y, x + 9, y + 9, INK);
			Draw_Box(x, y, x + 9, y + 9, PANEL, VDP_OP_IMP);
			continue;
		}
		if (room == state->room)
		{
			fill_color = RED;
			border_color = GOLD;
		}
		else if (GameModel_IsVisited(state, room))
		{
			fill_color = BLUE;
			border_color = WHITE;
		}
		else
		{
			fill_color = CEILING;
			border_color = STEEL;
		}
		fill(x, y, x + 9, y + 9, fill_color);
		Draw_Box(x, y, x + 9, y + 9, border_color, VDP_OP_IMP);
		middle_x = x + 4;
		middle_y = y + 4;
		if (GameMap_Passage(room, GAME_NORTH) != '1')
			line(middle_x, y - 3, middle_x, y - 1, WHITE);
		if (GameMap_Passage(room, GAME_SOUTH) != '1')
			line(middle_x, y + 10, middle_x, y + 12, WHITE);
		if (GameMap_Passage(room, GAME_EAST) != '1')
			line(x + 10, middle_y, x + 12, middle_y, WHITE);
		if (GameMap_Passage(room, GAME_WEST) != '1')
			line(x - 3, middle_y, x - 1, middle_y, WHITE);
	}
	text(8, 194, en ? "RED: YOU  BLUE: VISITED" : "VERMELHO: VOCE  AZUL: VISITADA", WHITE, BLACK);
	text(8, 203, en ? "ANY KEY: BACK TO THE GAME" : "QUALQUER TECLA: VOLTAR", GOLD, BLACK);
	VDP_CommandWait();
	VDP_EnableDisplay(TRUE);
}

void GameUI_DebugPrompt(Language language)
{
	bool en = language == LANGUAGE_ENGLISH;
	fill(4, 156, 251, 183, INK);
	text(8, 160, en ? "AUTO: PAUSED AT THIS ROOM" :
		"AUTO: PAUSADO NESTA SALA", GOLD, INK);
	text(8, 171, en ? "KEY: NEXT  ESC: MANUAL" :
		"TECLA: AVANCAR  ESC: MANUAL", GOLD, INK);
}

void GameUI_DebugFailure(Language language)
{
	fill(4, 156, 251, 183, INK);
	text(8, 160, language == LANGUAGE_ENGLISH ?
		"AUTO ROUTE CHECK FAILED" : "FALHA NA ROTA AUTOMATICA", RED, INK);
	text(8, 171, language == LANGUAGE_ENGLISH ?
		"ESC: RETURN TO MANUAL PLAY" : "ESC: VOLTAR AO JOGO MANUAL", GOLD, INK);
}

void GameUI_Init(const GameState* state, Language language)
{
	VDP_EnableDisplay(FALSE);
	VDP_SetPalette(palette);
	VDP_CommandHMMV(0, 0, 256, 212, 0);
	Print_SetBitmapFont(g_Font_MGL_Sample6);
	Print_SetMode(PRINT_MODE_BITMAP);
	GameUI_Scene(state, language);
	GameUI_Inventory(state, language);
	fill(4, 109, 251, 183, INK);
	Draw_Box(4, 109, 251, 183, STEEL, VDP_OP_IMP);
	text(8, 176, language == LANGUAGE_ENGLISH ? "LOOK / INVENTORY    ESC: EXIT" : "OLHE / INVENTARIO   ESC: SAIR", GOLD, INK);
	GameUI_Result(state, language, RESULT_LOOK);
	GameUI_Input("");
	VDP_EnableDisplay(TRUE);
}
