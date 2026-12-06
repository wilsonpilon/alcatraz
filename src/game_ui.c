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
static u8 scene_palette[32];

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

static const c8* room_name(u8 room, Language language)
{
	bool en = language == LANGUAGE_ENGLISH;
	switch (room)
	{
	case ROOM_CELL: return en ? "CELL" : "CELA";
	case ROOM_GUARD: return en ? "BARS" : "GRADES";
	case ROOM_CORRIDOR: return en ? "CORRIDOR" : "CORREDOR";
	case ROOM_PRISONER: return en ? "WEST CELL" : "CELA OESTE";
	case ROOM_SAW: return en ? "WORKSHOP" : "OFICINA";
	case ROOM_DOOR: return en ? "SAW DOOR" : "PORTA DA SERRA";
	case ROOM_MONEY_GUARD: return en ? "GUARD POST" : "POSTO DA GUARDA";
	case ROOM_LIGHT_BEAM: return en ? "LIGHT BEAM HALL" : "ALA DO FEIXE";
	case ROOM_JAILER: return en ? "JAILER'S POST" : "POSTO DO CARCEREIRO";
	case ROOM_WELL: return en ? "WELL" : "POCO";
	case ROOM_BONE: return en ? "MORGUE" : "NECROTERIO";
	case ROOM_WATER: return en ? "KITCHEN" : "COZINHA";
	case ROOM_COURTYARD: return en ? "COURTYARD" : "PATIO";
	case ROOM_FIRE: return en ? "BURNING WING" : "ALA INCENDIADA";
	case ROOM_ALARM: return en ? "ALARM HALL" : "SALA DO ALARME";
	case ROOM_DOGS: return en ? "KENNEL" : "CANIL";
	case ROOM_ELECTRIC_CHAIR: return en ? "ELECTRIC CHAIR" : "CADEIRA ELETRICA";
	case ROOM_NEWSPAPER_DOOR: return en ? "OLD DOOR" : "PORTA ANTIGA";
	case ROOM_MATCHES: return en ? "CHAPEL" : "CAPELA";
	case ROOM_NEWSPAPER: return en ? "LIBRARY" : "BIBLIOTECA";
	}
	if (room <= 42)
		return en ? "NORTH WING" : "ALA NORTE";
	if (room > 98)
		return en ? "SOUTH WING" : "ALA SUL";
	if ((room - 1) % 14 < 5)
		return en ? "WEST WING" : "ALA OESTE";
	if ((room - 1) % 14 > 9)
		return en ? "EAST WING" : "ALA LESTE";
	return en ? "CENTRAL WING" : "ALA CENTRAL";
}

static void set_palette_color(u8 index, u16 color)
{
	scene_palette[index * 2] = (u8)color;
	scene_palette[index * 2 + 1] = (u8)(color >> 8);
}

static void set_scene_palette(u8 room)
{
	u8 i;
	for (i = 0; i < sizeof(scene_palette); ++i)
		scene_palette[i] = palette[i];

	if (room == ROOM_CELL || room == ROOM_PRISONER)
	{
		set_palette_color(CEILING, RGB16(3, 4, 3));
		set_palette_color(MORTAR, RGB16(2, 3, 2));
		set_palette_color(BRICK, RGB16(2, 4, 2));
		set_palette_color(BRICK_LIGHT, RGB16(3, 5, 3));
		set_palette_color(FLOOR, RGB16(1, 2, 1));
		set_palette_color(FLOOR_LIGHT, RGB16(2, 3, 2));
		set_palette_color(PANEL, RGB16(2, 4, 2));
	}
	else if (room == ROOM_ELECTRIC_CHAIR)
	{
		set_palette_color(CEILING, RGB16(2, 4, 2));
		set_palette_color(MORTAR, RGB16(0, 3, 0));
		set_palette_color(BRICK, RGB16(0, 4, 0));
		set_palette_color(BRICK_LIGHT, RGB16(1, 6, 1));
		set_palette_color(FLOOR, RGB16(0, 2, 0));
		set_palette_color(FLOOR_LIGHT, RGB16(1, 4, 1));
		set_palette_color(PANEL, RGB16(0, 5, 0));
	}
	else if (room == ROOM_DOGS)
	{
		set_palette_color(MORTAR, RGB16(3, 3, 1));
		set_palette_color(BRICK, RGB16(6, 3, 0));
		set_palette_color(BRICK_LIGHT, RGB16(7, 5, 1));
		set_palette_color(FLOOR, RGB16(4, 2, 0));
		set_palette_color(FLOOR_LIGHT, RGB16(6, 3, 0));
		set_palette_color(PANEL, RGB16(7, 4, 0));
	}
	else if (room <= 42)
		set_palette_color(PANEL, RGB16(2, 3, 7));
	else if (room > 98)
		set_palette_color(PANEL, RGB16(1, 5, 1));
	else if ((room - 1) % 14 < 5)
		set_palette_color(PANEL, RGB16(7, 4, 0));
	else if ((room - 1) % 14 > 9)
		set_palette_color(PANEL, RGB16(4, 2, 5));

	VDP_SetPalette(scene_palette);
}

void GameUI_RoomTitle(const GameState* state, Language language)
{
	c8 number[5];
	u8 room = state->room;
	fill(0, 0, 255, 12, RED);
	text(8, 2, "ALCATRAZ  /  ", WHITE, RED);
	text(86, 2, room_name(room, language), WHITE, RED);
	if (state->room_revealed)
	{
		number[0] = 'R'; number[1] = '0' + room / 100;
		number[2] = '0' + (room / 10) % 10;
		number[3] = '0' + room % 10; number[4] = 0;
		text(220, 2, number, GOLD, RED);
	}
}

void GameUI_Scene(const GameState* state, Language language)
{
	u8 x, y;
	bool corridor = state->room != ROOM_CELL && state->room != ROOM_PRISONER &&
		state->room != ROOM_COURTYARD;
	u8 light = state->room % 3;
	u8 wall = !corridor ? BRICK :
		(light == 0 ? BRICK_LIGHT : light == 1 ? BRICK : MORTAR);
	u8 mortar = wall == MORTAR ? INK : MORTAR;
	u8 floor = !corridor ? FLOOR :
		(light == 0 ? FLOOR_LIGHT : light == 1 ? FLOOR : PANEL);
	u8 floor_lines = floor == FLOOR_LIGHT ? FLOOR : FLOOR_LIGHT;
	set_scene_palette(state->room);
	GameUI_RoomTitle(state, language);
	fill(4, 16, 151, 103, wall);
	fill(4, 16, 151, 25, CEILING);
	if (corridor && light == 0)
		fill(68, 18, 78, 20, WHITE);
	line(4, 25, 151, 25, STEEL);
	if (state->room != ROOM_CELL && state->room != ROOM_PRISONER &&
		state->room != ROOM_COURTYARD)
		fill(4, 27, 151, 29, PANEL);
	for (y = 34; y <= 76; y += 9)
	{
		line(4, y, 151, y, mortar);
		for (x = (y & 1) ? 13 : 4; x < 150; x += 24)
			line(x, y - 8, x, y, mortar);
	}
	fill(4, 82, 151, 103, floor);
	line(4, 82, 151, 82, floor_lines);
	line(4, 103, 55, 82, floor_lines);
	line(100, 82, 151, 103, floor_lines);
	line(4, 96, 151, 96, floor_lines);

	if (state->room == ROOM_CELL)
	{
		fill(8, 31, 39, 81, INK);
		fill(12, 35, 35, 77, BRICK_LIGHT);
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
		if (corridor && state->room != ROOM_GUARD && state->room != ROOM_PRISONER_GATE)
		{
			if (state->room % 5 == 0)
			{
				fill(10, 34, 39, 54, BED);
				Draw_Box(10, 34, 39, 54, INK, VDP_OP_IMP);
				fill(14, 38, 24, 50, SHEET);
				line(16, 41, 22, 41, INK);
				line(28, 40, 35, 40, WHITE);
				line(28, 45, 34, 45, WHITE);
			}
			else if (state->room % 5 == 1)
			{
				x = state->room & 7;
				line(17 + x, 32, 21 + x, 40, INK);
				line(21 + x, 40, 16 + x, 47, INK);
				line(16 + x, 47, 24 + x, 58, INK);
				line(21 + x, 40, 29 + x, 43, INK);
			}
		}
		fill(48, 34, 98, 81, INK);
		fill(54, 39, 92, 80,
			state->room == ROOM_PRISONER ? BRICK_LIGHT : BLUE);
		line(4, 26, 48, 34, STEEL);
		line(151, 26, 98, 34, STEEL);
		line(4, 82, 48, 81, floor_lines);
		line(151, 82, 98, 81, floor_lines);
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
			fill(108, 30, 118, 33, INK);
			fill(104, 48, 122, 67, INK);
			fill(110, 49, 114, 52, STEEL);
			line(105, 51, 121, 51, BLUE);
			line(108, 56, 118, 56, BLUE);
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
		if (state->room == ROOM_ELECTRIC_CHAIR)
		{
			fill(69, 38, 94, 61, STEEL);
			Draw_Box(69, 38, 94, 61, INK, VDP_OP_IMP);
			fill(75, 43, 88, 57, INK);
			fill(66, 61, 97, 66, STEEL);
			fill(71, 66, 76, 78, STEEL);
			fill(88, 66, 93, 78, STEEL);
			fill(63, 78, 100, 81, INK);
			line(81, 32, 81, 38, GOLD);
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
			fill(106, 30, 116, 33, SHEET);
			fill(103, 48, 120, 67, SHEET);
			for (y = 50; y <= 66; y += 4)
				line(103, y, 120, y, INK);
			fill(104, 68, 109, 81, SHEET);
			fill(115, 68, 120, 81, SHEET);
			for (y = 71; y <= 79; y += 4)
			{
				line(104, y, 109, y, INK);
				line(115, y, 120, y, INK);
			}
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
		text(8, 119, en ? "YOU ARE IN:" : "VOCE ESTA EM:", WHITE, INK);
		text(92, 119, room_name(state->room, language), GOLD, INK);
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

static void exits(const GameState* state, Language language)
{
	c8 line[24];
	const c8* label = language == LANGUAGE_ENGLISH ? "EXITS:" : "SAIDAS:";
	const c8* directions = language == LANGUAGE_ENGLISH ? "NSEW" : "NSLO";
	u8 mask = GameModel_Exits(state);
	u8 length = 0;
	u8 i;
	while (*label) line[length++] = *label++;
	for (i = 0; i < 4; ++i)
		if (mask & (1 << i))
		{
			line[length++] = ' ';
			line[length++] = directions[i];
		}
	if (!mask)
	{
		label = language == LANGUAGE_ENGLISH ? " NONE" : " NENHUMA";
		while (*label) line[length++] = *label++;
	}
	line[length] = 0;
	text(8, 163, line, GOLD, INK);
}

void GameUI_Result(const GameState* state, Language language, GameResult result)
{
	bool en = language == LANGUAGE_ENGLISH;
	const c8* message;
	fill(4, 114, 251, 183, INK);
	if (!GameModel_IsFatal(result) && result != RESULT_ESCAPED)
		exits(state, language);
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
	case RESULT_CONVERSATION: message = en ? "THE INMATE TALKS TO YOU." : "O PRESO CONVERSA COM VOCE."; break;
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
	static u8 input_length;
	u8 length = 0;
	u16 x;

	while (input[length])
		++length;

	if (length == input_length + 1)
	{
		c8 character[2];
		character[0] = input[length - 1];
		character[1] = 0;
		text(20 + (u16)(length - 1) * 6, 193, character, WHITE, BLACK);
		input_length = length;
		VDP_CommandWait();
		return;
	}

	if (length == input_length - 1)
	{
		x = 20 + (u16)length * 6;
		fill(x, 188, x + 5, 205, BLACK);
		input_length = length;
		VDP_CommandWait();
		return;
	}

	fill(4, 188, 251, 205, BLACK);
	text(8, 193, ">", GOLD, BLACK);
	text(20, 193, input, WHITE, BLACK);
	input_length = length;
	VDP_CommandWait();
}

static bool map_has_object(const GameState* state, u8 room)
{
	u8 item;

	for (item = 0; item < ITEM_COUNT; ++item)
		if (state->items[item] == room)
			return TRUE;
	if (state->items[ITEM_KEY] == ITEM_ABSENT && room == ROOM_GUARD)
		return TRUE;
	return room == ROOM_CELL || room == ROOM_GUARD ||
		room == ROOM_DOOR || room == ROOM_PRISONER_GATE ||
		room == ROOM_NEWSPAPER_DOOR || room == ROOM_WELL ||
		room == ROOM_ALARM || room == ROOM_LIGHT_BEAM ||
		room == ROOM_EARTH;
}

static bool map_has_person(const GameState* state, u8 room)
{
	return (room == ROOM_GUARD && !state->guard_gone) ||
		(room == ROOM_MONEY_GUARD && !state->money_guard_paid) ||
		room == ROOM_PRISONER ||
		(room == ROOM_JAILER && !state->jailer_gone) ||
		room == ROOM_DOGS;
}

static bool map_has_hazard(u8 room)
{
	u8 direction;
	c8 passage;

	for (direction = GAME_NORTH; direction <= GAME_WEST; ++direction)
	{
		passage = GameMap_Passage(room, (GameDirection)direction);
		if (passage == '4' || passage == '6' || passage == '7' ||
			passage == '8' || passage == '9' || passage == 'A' ||
			passage == 'B' || passage == 'C')
			return TRUE;
	}
	return FALSE;
}

static void draw_map_objects(const GameState* state, u8 room, u16 x, u16 y)
{
	if (map_has_object(state, room))
	{
		fill(x, y, x + 4, y + 4, BLACK);
		fill(x + 2, y + 1, x + 2, y + 1, GOLD);
		fill(x + 1, y + 2, x + 3, y + 2, GOLD);
		fill(x + 2, y + 3, x + 2, y + 3, GOLD);
	}
	if (map_has_person(state, room))
	{
		fill(x + 4, y, x + 9, y + 6, BLACK);
		fill(x + 6, y + 1, x + 7, y + 2, BLUE);
		fill(x + 5, y + 3, x + 8, y + 3, BLUE);
		fill(x + 6, y + 4, x + 7, y + 5, BLUE);
	}
	if (map_has_hazard(room))
	{
		fill(x, y + 5, x + 4, y + 9, BLACK);
		line(x + 1, y + 6, x + 3, y + 8, RED);
		line(x + 3, y + 6, x + 1, y + 8, RED);
	}
}

void GameUI_Map(const GameState* state, Language language, bool show_objects)
{
	enum { COLUMNS = 14, ROWS = 10, ORIGIN_X = 16, ORIGIN_Y = 17, PITCH_X = 16, PITCH_Y = 17 };
	bool en = language == LANGUAGE_ENGLISH;
	u8 room, column, row, fill_color, border_color;
	u16 x, y, middle_x, middle_y;
	bool known;

	VDP_EnableDisplay(FALSE);
	fill(0, 0, 255, 211, BLACK);
	fill(0, 0, 255, 12, RED);
	text(8, 2, show_objects ?
		(en ? "ALCATRAZ  /  OBJECTS" : "ALCATRAZ  /  OBJETOS") :
		state->map_revealed ?
		(en ? "ALCATRAZ  /  FULL MAP" : "ALCATRAZ  /  MAPA COMPLETO") :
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
		if (show_objects)
			draw_map_objects(state, room, x, y);
	}
	if (show_objects)
	{
		text(8, 194, en ? "TAB: LEGEND" : "TAB: LEGENDA", WHITE, BLACK);
		text(8, 203, en ? "ANY KEY: BACK TO THE GAME" : "QUALQUER TECLA: VOLTAR", GOLD, BLACK);
	}
	else
	{
		text(8, 194, en ? "RED: YOU  BLUE: VISITED" : "VERMELHO: VOCE  AZUL: VISITADA", WHITE, BLACK);
		text(8, 203, en ? "ANY KEY: BACK TO THE GAME" : "QUALQUER TECLA: VOLTAR", GOLD, BLACK);
	}
	VDP_CommandWait();
	VDP_EnableDisplay(TRUE);
}

void GameUI_MapLegend(Language language)
{
	bool en = language == LANGUAGE_ENGLISH;

	VDP_EnableDisplay(FALSE);
	fill(0, 0, 255, 211, BLACK);
	fill(0, 0, 255, 12, RED);
	text(8, 2, en ? "ALCATRAZ  /  MAP LEGEND" : "ALCATRAZ  /  LEGENDA", WHITE, RED);
	fill(20, 42, 24, 46, GOLD);
	text(36, 40, en ? "OBJECT OR ITEM" : "OBJETO OU ITEM", GOLD, BLACK);
	fill(20, 82, 21, 83, BLUE);
	fill(19, 84, 22, 84, BLUE);
	fill(20, 85, 21, 86, BLUE);
	text(36, 80, en ? "CHARACTER" : "PERSONAGEM", BLUE, BLACK);
	line(19, 125, 23, 129, RED);
	line(23, 125, 19, 129, RED);
	text(36, 120, en ? "DANGER OR TRAP" : "PERIGO OU ARMADILHA", RED, BLACK);
	text(8, 203, en ? "TAB: BACK TO THE OBJECT MAP" :
		"TAB: VOLTAR AO MAPA DE OBJETOS", GOLD, BLACK);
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

void GameUI_DebugObjectsUnavailable(Language language)
{
	fill(4, 156, 251, 183, INK);
	text(8, 160, language == LANGUAGE_ENGLISH ?
		"DEBUG MAP MUST BE ENABLED FIRST." :
		"ATIVE DEBUG MAPA ANTES.", GOLD, INK);
}

void GameUI_DebugFailure(Language language)
{
	fill(4, 156, 251, 183, INK);
	text(8, 160, language == LANGUAGE_ENGLISH ?
		"AUTO ROUTE CHECK FAILED" : "FALHA NA ROTA AUTOMATICA", RED, INK);
	text(8, 171, language == LANGUAGE_ENGLISH ?
		"ESC: RETURN TO MANUAL PLAY" : "ESC: VOLTAR AO JOGO MANUAL", GOLD, INK);
}

void GameUI_AudioStatus(Language language, AudioError error, u8 mode)
{
	bool en = language == LANGUAGE_ENGLISH;
	const c8* first;
	const c8* second;

	fill(4, 156, 251, 183, INK);
	if (error == AUDIO_ERROR_OPEN)
	{
		first = en ? "MUSIC FILE COULD NOT BE OPENED" : "NAO FOI POSSIVEL ABRIR A MUSICA";
		second = en ? "CHECK ALCATRAZ.MUS ON THE DISK" : "VERIFIQUE ALCATRAZ.MUS NO DISCO";
	}
	else if (error == AUDIO_ERROR_IO)
	{
		first = en ? "MUSIC DISK READ FAILED" : "FALHA AO LER MUSICA DO DISCO";
		second = en ? "CHECK THE DISK AND TRY AGAIN" : "VERIFIQUE O DISCO E TENTE DE NOVO";
	}
	else if (error == AUDIO_ERROR_FORMAT)
	{
		first = en ? "MUSIC DATA IS INVALID" : "DADOS DA MUSICA INVALIDOS";
		second = en ? "CHECK ALCATRAZ.MUS FORMAT" : "VERIFIQUE O FORMATO ALCATRAZ.MUS";
	}
	else if (mode == 1)
	{
		first = en ? "TEST MUSIC IS PLAYING" : "TESTE DE MUSICA TOCANDO";
		second = en ? "TYPE DEBUG STOP TO END" : "DIGITE DEBUG STOP PARA PARAR";
	}
	else if (mode == 2)
	{
		first = en ? "TEST EFFECT IS PLAYING" : "EFEITO DE TESTE TOCANDO";
		second = en ? "MOVE TO HEAR A STEP EFFECT" : "ANDE PARA OUVIR O EFEITO DE PASSO";
	}
	else
	{
		first = en ? "MUSIC STOPPED" : "MUSICA PARADA";
		second = en ? "TYPE DEBUG MUSIC TO PLAY" : "DIGITE DEBUG MUSIC PARA TOCAR";
	}
	text(8, 160, first, error == AUDIO_ERROR_NONE ? GOLD : RED, INK);
	text(8, 171, second, WHITE, INK);
}

void GameUI_Init(const GameState* state, Language language)
{
	VDP_EnableDisplay(FALSE);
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
