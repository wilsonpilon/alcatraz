import importlib.util
import json
from pathlib import Path
import shutil
import subprocess
import tempfile
import unittest


ROOT = Path(__file__).resolve().parent.parent
ROUTE_SPEC = importlib.util.spec_from_file_location(
    "original_route", ROOT / "tests" / "run_original_route.py"
)
ROUTE = importlib.util.module_from_spec(ROUTE_SPEC)
ROUTE_SPEC.loader.exec_module(ROUTE)


def route_steps(text, english):
    steps = []
    x, y = 8, 7
    expected_room = None
    for line in text.splitlines():
        if line.startswith("## "):
            expected_room = int(line.rsplit("R", 1)[1])
        if line.startswith("Deslocamento: "):
            displacement = line[len("Deslocamento: "):].rstrip(".")
            if displacement != "já está na sala":
                for direction in displacement.split(" → "):
                    dx, dy = ROUTE.DIRECTIONS[direction]
                    x += dx
                    y += dy
                    command = {"N": "N", "S": "S", "L": "L", "O": "O"}[direction]
                    expected = "RESULT_MOVED"
                    if english:
                        command = {"N": "N", "S": "S", "L": "E", "O": "W"}[direction]
                    steps.append((command, expected, (y - 2) * 14 + x + 1))
            if expected_room != (y - 2) * 14 + x + 1:
                raise ValueError(f"Deslocamento não chega à sala R{expected_room:03}")
        elif line.startswith("- `"):
            command = line[len("- `"):-1]
            expected = expected_action(command)
            if english:
                words = command.split()
                command = " ".join(
                    [ROUTE.VERBS[words[0]]] + [ROUTE.NOUNS[word] for word in words[1:]]
                )
            steps.append((command, expected, expected_room))
    return steps


def expected_action(command):
    actions = {
        "RASGUE LENCOL": "RESULT_TORN",
        "AMARRE TIRAS": "RESULT_TIED",
        "PECA COMIDA GUARDA": "RESULT_GUARD_LEFT",
        "AMARRE CORDA GRADES": "RESULT_ROPE_TIED",
        "JOGUE CORDA": "RESULT_ROPE_HIT",
        "PUXE CORDA": "RESULT_KEY_FOUND",
        "ABRA GRADES CHAVE": "RESULT_GATE_OPEN",
        "DE COMIDA PRESIDIARIO": "RESULT_PRISONER_TRADE",
        "DE DINHEIRO GUARDA": "RESULT_GUARD_PAID",
        "COLOQUE SERRA TOMADA": "RESULT_SAW_CONNECTED",
        "LIGUE SERRA": "RESULT_SAW_POWERED",
        "CORTE PORTA SERRA": "RESULT_DOOR_CUT",
        "COLOQUE PILHA LANTERNA": "RESULT_ITEM_INSTALLED",
        "LIGUE LANTERNA": "RESULT_LANTERN_ON",
        "COLOQUE JORNAL PORTA": "RESULT_NEWSPAPER_SET",
        "QUEIME JORNAL FOSFOROS": "RESULT_NEWSPAPER_BURNED",
        "TIRE PILHA LANTERNA": "RESULT_PART_REMOVED",
        "COLOQUE COBERTOR FOGO": "RESULT_FIRE_OUT",
        "COLOQUE AGUA ALARME": "RESULT_ALARM_DISABLED",
        "COLOQUE ESPELHO LUZ": "RESULT_BEAM_REDIRECTED",
        "COLOQUE PILHA GRAVADOR": "RESULT_ITEM_INSTALLED",
        "COLOQUE FITA GRAVADOR": "RESULT_ITEM_INSTALLED",
        "LIGUE GRAVADOR": "RESULT_RECORDER_ON",
        "DE BARALHO CARCEREIRO": "RESULT_JAILER_LEFT",
        "COLOQUE CORDA POCO": "RESULT_ROPE_SECURED",
        "ENTRE POCO": "RESULT_ESCAPED",
    }
    if command.startswith("PEGUE "):
        return "RESULT_TAKEN"
    if command.startswith("SOLTE "):
        return "RESULT_DROPPED"
    return actions[command]


@unittest.skipUnless(shutil.which("gcc"), "gcc necessário para testar o modelo")
class GameModelTest(unittest.TestCase):
    def test_complete_route_and_unsolved_passage_guards_in_both_languages(self):
        route = (ROOT / "RESOLVE.md").read_text(encoding="utf-8")
        route_steps(route, english=False)
        with tempfile.TemporaryDirectory(prefix="alcatraz-model-") as directory:
            work = Path(directory)
            (work / "msxgl.h").write_text(
                "typedef unsigned char u8;\ntypedef char c8;\n"
                "typedef unsigned char bool;\n#define TRUE 1\n#define FALSE 0\n",
                encoding="ascii",
            )
            source = [
                '#include <stdio.h>',
                '#include <string.h>',
                '#include "game_model.h"',
                '#include "game_map.h"',
                'typedef struct { const char* command; GameResult expected; u8 room; } Step;',
                'static const char* directions[2][4] = {{"N", "S", "L", "O"}, '
                '{"N", "S", "E", "W"}};',
                'int main(int argc, char** argv) {',
                '  GameState state;',
                '  GameState before;',
                '  GameResult result;',
                '  Language language;',
                '  int english, found_dark = 0, room, direction;',
                '  u8 destination;',
                '  if (argc != 2) return 2;',
                "  english = argv[1][0] == 'e';",
                '  language = english ? LANGUAGE_ENGLISH : LANGUAGE_PORTUGUESE;',
                '  GameModel_Init(&state);',
                '  for (room = 1; room <= GAME_ROOM_COUNT && !found_dark; ++room)',
                '    for (direction = GAME_NORTH; direction <= GAME_WEST; ++direction) {',
                '      destination = GameMap_Destination(room, (GameDirection)direction);',
                "      if (destination && GameMap_Passage(room, (GameDirection)direction) == '6') {",
                '        state.room = room;',
                '        result = GameModel_Command(&state, language, directions[english][direction]);',
                '        if (result != RESULT_DARK_DEATH || !GameModel_IsFatal(result) || state.room != room) return 3;',
                '        found_dark = 1;',
                '        break;',
                '      }',
                '    }',
                '  if (!found_dark) return 4;',
                '  state.room = ROOM_MONEY_GUARD;',
                '  result = GameModel_Command(&state, language, directions[english][GAME_EAST]);',
                '  if (result != RESULT_ELECTROCUTED || !GameModel_IsFatal(result) || state.room != ROOM_MONEY_GUARD) return 25;',
                '  state.room = ROOM_FIRE;',
                '  if (GameModel_Command(&state, language, "N") != RESULT_FIRE_DEATH) return 5;',
                '  state.room = ROOM_ALARM;',
                '  if (GameModel_Command(&state, language, "N") != RESULT_ALARM_DEATH) return 6;',
                '  state.room = ROOM_LIGHT_BEAM;',
                '  if (GameModel_Command(&state, language, directions[english][GAME_WEST]) != RESULT_BEAM_DEATH) return 7;',
                '  state.room = ROOM_DOGS;',
                '  if (GameModel_Command(&state, language, directions[english][GAME_EAST]) != RESULT_DOGS_DEATH) return 8;',
                '  state.room = ROOM_JAILER;',
                '  if (GameModel_Command(&state, language, directions[english][GAME_EAST]) != RESULT_JAILER_DEATH) return 9;',
                '  state.room = ROOM_WELL;',
                '  if (GameModel_Command(&state, language, english ? "GO INTO WELL" : "ENTRE POCO") != RESULT_WELL_DEATH) return 10;',
                '  state.room = ROOM_WATER;',
                '  if (GameModel_Command(&state, language, english ? "DRINK WATER" : "BEBA AGUA") != RESULT_POISONED) return 26;',
                '  state.room = ROOM_BEVERAGE;',
                '  if (GameModel_Command(&state, language, english ? "DRINK BEVERAGE" : "BEBA BEBIDA") != RESULT_DRUNK) return 27;',
                '  state.room = ROOM_GUARD;',
                '  if (GameModel_Command(&state, language, english ? "EXAMINE OFFICER" : "EXAMINE GUARDA") != RESULT_EXAMINED_PERSON) return 28;',
                '  if (!GameModel_IsFatal(RESULT_POISONED) || GameModel_IsFatal(RESULT_MOVED)) return 29;',
                '  GameModel_Init(&state);',
                '  if (GameModel_Command(&state, language, english ? "TALK TO PRISONER" : "FALE COM PRESIDIARIO") != RESULT_NO_PRISONER) return 62;',
                '  state.room = ROOM_PRISONER;',
                '  before = state;',
                '  if (GameModel_Command(&state, language, english ? "TALK TO PRISONER" : "FALE COM PRESIDIARIO") != RESULT_CONVERSATION) return 63;',
                '  if (GameModel_Command(&state, language, english ? "TALK PRISONER" : "FALE PRESIDIARIO") != RESULT_CONVERSATION) return 64;',
                '  if (memcmp(&state, &before, sizeof(state))) return 65;',
                '  if (GameModel_Command(&state, language, english ? "TALK TO OFFICER" : "FALE COM GUARDA") != RESULT_UNKNOWN) return 66;',
                '  GameModel_Init(&state);',
                '  if (GameModel_Exits(&state) != (1 << GAME_WEST)) return 42;',
                '  state.room = ROOM_ROUTE_049;',
                '  if (GameModel_Exits(&state) != ((1 << GAME_NORTH) | (1 << GAME_SOUTH) | (1 << GAME_EAST))) return 61;',
                '  state.room = ROOM_GUARD;',
                '  if ((GameModel_Exits(&state) & (1 << GAME_WEST)) || !(GameModel_Exits(&state) & (1 << GAME_EAST))) return 43;',
                '  state.gate_open = TRUE;',
                '  if (!(GameModel_Exits(&state) & (1 << GAME_WEST))) return 44;',
                '  state.room = ROOM_MONEY_GUARD;',
                '  if (GameModel_Exits(&state) & ((1 << GAME_EAST) | (1 << GAME_SOUTH))) return 45;',
                '  state.money_guard_paid = TRUE;',
                '  if (!(GameModel_Exits(&state) & (1 << GAME_SOUTH))) return 46;',
                '  state.room = ROOM_DOOR;',
                '  state.items[ITEM_SAW] = ITEM_CARRIED;',
                '  if (GameModel_Exits(&state) & (1 << GAME_NORTH)) return 47;',
                '  if (GameModel_Command(&state, language, english ? "PUT SAW OUTLET" : "COLOQUE SERRA TOMADA") != RESULT_SAW_CONNECTED) return 48;',
                '  if (GameModel_Command(&state, language, english ? "TURN ON SAW" : "LIGUE SERRA") != RESULT_SAW_POWERED) return 49;',
                '  if (GameModel_Command(&state, language, english ? "CUT DOOR SAW" : "CORTE PORTA SERRA") != RESULT_DOOR_CUT) return 50;',
                '  if (!(GameModel_Exits(&state) & (1 << GAME_NORTH))) return 51;',
                '  if (GameModel_Command(&state, language, english ? "LEAVE SAW" : "SOLTE SERRA") != RESULT_DROPPED || state.saw_connected || state.saw_powered) return 52;',
                '  if (GameModel_Command(&state, language, english ? "TAKE SAW" : "PEGUE SERRA") != RESULT_TAKEN) return 53;',
                '  if (GameModel_Command(&state, language, english ? "TURN ON SAW" : "LIGUE SERRA") != RESULT_SAW_NOT_CONNECTED) return 54;',
                '  if (GameModel_Command(&state, language, english ? "PUT SAW OUTLET" : "COLOQUE SERRA TOMADA") != RESULT_SAW_CONNECTED) return 55;',
                '  if (GameModel_Command(&state, language, english ? "TURN ON SAW" : "LIGUE SERRA") != RESULT_SAW_POWERED) return 56;',
                '  if (GameModel_Command(&state, language, english ? "THROW SAW" : "JOGUE SERRA") != RESULT_LOST || state.saw_connected || state.saw_powered) return 57;',
                '  state.items[ITEM_SAW] = ITEM_CARRIED;',
                '  state.saw_connected = state.saw_powered = TRUE;',
                '  if (GameModel_Command(&state, language, english ? "BREAK SAW" : "QUEBRE SERRA") != RESULT_BROKEN || state.saw_connected || state.saw_powered) return 58;',
                '  state.room = ROOM_FIRE;',
                '  if (GameModel_Exits(&state) & (1 << GAME_NORTH)) return 59;',
                '  state.fire_out = TRUE;',
                '  if (!(GameModel_Exits(&state) & (1 << GAME_NORTH))) return 60;',
                '  GameModel_Init(&state);',
                '  state.room = ROOM_EARTH;',
                '  if (GameModel_Command(&state, language, directions[english][GAME_SOUTH]) != RESULT_EARTH_BLOCKS) return 14;',
                '  if (GameModel_Command(&state, language, english ? "DIG EARTH SHOVEL" : "CAVE TERRA PA") != RESULT_NOT_CARRIED) return 15;',
                '  state.room = ROOM_SHOVEL;',
                '  if (GameModel_Command(&state, language, english ? "TAKE SHOVEL" : "PEGUE PA") != RESULT_TAKEN) return 16;',
                '  state.room = ROOM_EARTH;',
                '  if (GameModel_Command(&state, language, english ? "DIG DIRT SHOVEL" : "CAVE TERRA PA") != RESULT_EARTH_DUG) return 17;',
                '  if (GameModel_Command(&state, language, english ? "DIG EARTH SHOVEL" : "CAVE TERRA PA") != RESULT_EARTH_ALREADY) return 18;',
                '  if (GameModel_Command(&state, language, directions[english][GAME_SOUTH]) != RESULT_MOVED || state.room != 126) return 19;',
                '  if (GameModel_Command(&state, language, directions[english][GAME_WEST]) != RESULT_MOVED || state.room != 125) return 20;',
                '  if (GameModel_Command(&state, language, directions[english][GAME_SOUTH]) != RESULT_MOVED || state.room != 139) return 21;',
                '  if (GameModel_Command(&state, language, directions[english][GAME_EAST]) != RESULT_MOVED || state.room != ROOM_MONEY) return 22;',
                '  if (GameModel_Command(&state, language, english ? "TAKE MONEY" : "PEGUE DINHEIRO") != RESULT_TAKEN) return 23;',
                '  if (!GameModel_IsVisited(&state, 126) || !GameModel_IsVisited(&state, ROOM_MONEY) || GameModel_IsVisited(&state, 1)) return 40;',
                '  state.room = ROOM_MONEY_GUARD;',
                '  if (GameModel_Command(&state, language, english ? "GIVE MONEY OFFICER" : "DE DINHEIRO GUARDA") != RESULT_GUARD_PAID) return 24;',
                '  GameModel_Init(&state);',
                '  for (room = 0; room < STEP_COUNT; ++room) {',
                '    result = GameModel_Command(&state, language, steps[room].command);',
                '    if (result != steps[room].expected) {',
                '      fprintf(stderr, "step %d: %s returned %d, expected %d in R%03u\\n",',
                '        room, steps[room].command, result, steps[room].expected, state.room);',
                '      return 11;',
                '    }',
                '    if (state.room != steps[room].room) {',
                '      fprintf(stderr, "step %d: %s left player in R%03u, expected R%03u\\n",',
                '        room, steps[room].command, state.room, steps[room].room);',
                '      return 13;',
                '    }',
                '  }',
                '  if (!state.escaped || state.room != ROOM_WELL) return 12;',
                '  if (!GameModel_IsVisited(&state, ROOM_CELL) || !GameModel_IsVisited(&state, ROOM_WELL) || GameModel_IsVisited(&state, 93) || state.map_revealed) return 41;',
                '  return 0;',
                '}',
            ]
            for english in (False, True):
                steps = route_steps(route, english)
                step_data = ",\n".join(
                    f"  {{{json.dumps(command)}, {expected}, {room}}}"
                    for command, expected, room in steps
                )
                harness = source.copy()
                harness.insert(4, f"enum {{ STEP_COUNT = {len(steps)} }};")
                harness.insert(6, f"static const Step steps[STEP_COUNT] = {{\n{step_data}\n}};")
                (work / "test.c").write_text("\n".join(harness) + "\n", encoding="ascii")
                binary = work / ("test-en.exe" if english else "test-pt.exe")
                subprocess.run(
                    ["gcc", "-std=c99", "-Wall", "-Wextra", "-Werror",
                     "-I", str(work), "-I", str(ROOT / "src"),
                     str(ROOT / "src" / "game_map.c"),
                     str(ROOT / "src" / "game_model.c"), str(work / "test.c"),
                     "-o", str(binary)],
                    check=True,
                )
                subprocess.run([str(binary), "en" if english else "pt"], check=True)

    def test_room_names_and_debug_title(self):
        with tempfile.TemporaryDirectory(prefix="alcatraz-rooms-") as directory:
            work = Path(directory)
            (work / "msxgl.h").write_text(
                "#pragma once\n"
                "typedef unsigned char u8;\ntypedef unsigned short u16;\n"
                "typedef char c8;\ntypedef unsigned char bool;\n"
                "#define TRUE 1\n#define FALSE 0\n"
                "#define VDP_OP_IMP 0\n#define PRINT_MODE_BITMAP 0\n"
                "#define RGB16(r,g,b) ((u16)((((u16)(g) & 7) << 8) | (((u16)(r) & 7) << 4) | ((u16)(b) & 7)))\n"
                "void Print_SetColor(u8, u8);\n"
                "void Print_SetPosition(u16, u16);\n"
                "void Print_DrawText(const c8*);\n"
                "void Print_SetBitmapFont(const u8*);\n"
                "void Print_SetMode(u8);\n"
                "void VDP_CommandWait(void);\n"
                "void VDP_EnableDisplay(bool);\n"
                "void VDP_SetPalette(const u8*);\n"
                "void VDP_CommandHMMV(u16, u16, u16, u16, u8);\n",
                encoding="ascii",
            )
            (work / "draw.h").write_text(
                '#include "msxgl.h"\n'
                "void Draw_FillBox(u16, u16, u16, u16, u8, u8);\n"
                "void Draw_Line(u16, u16, u16, u16, u8, u8);\n"
                "void Draw_Box(u16, u16, u16, u16, u8, u8);\n",
                encoding="ascii",
            )
            (work / "test.c").write_text(
                r"""
#include <string.h>
#include "game_ui.c"

static u16 position;
static u8 wall_color, floor_color, panel_seen, crack_seen;
static u8 installed_palette[32], wing_band_color, guard_uniform_color;
static u8 prisoner_uniform_color, prisoner_stripes, chair_seen;
static char title[40], number[8];
const u8 g_Font_MGL_Sample6[] = {0};

void Draw_FillBox(u16 x, u16 y, u16 r, u16 b, u8 color, u8 op)
{
    (void)op;
    if (x == 4 && y == 16 && r == 151 && b == 103) wall_color = color;
    if (x == 4 && y == 82 && r == 151 && b == 103) floor_color = color;
    if (x == 4 && y == 27 && r == 151 && b == 29) wing_band_color = color;
    if (x == 104 && y == 48 && r == 122 && b == 67) guard_uniform_color = color;
    if (x == 103 && y == 48 && r == 120 && b == 67) prisoner_uniform_color = color;
    if (x == 69 && y == 38 && r == 94 && b == 61) chair_seen = 1;
    if (x == 10 && y == 34 && r == 39 && b == 54) panel_seen = 1;
    title[0] = number[0] = 0;
}
void Draw_Line(u16 x, u16 y, u16 r, u16 b, u8 color, u8 op)
{
    (void)color; (void)op;
    if (x == 20 && y == 32 && r == 24 && b == 40) crack_seen = 1;
    if (x == 103 && r == 120 && y == b && y >= 50 && y <= 66 && color == INK)
        ++prisoner_stripes;
}
void Draw_Box(u16 x, u16 y, u16 r, u16 b, u8 color, u8 op)
{ (void)x; (void)y; (void)r; (void)b; (void)color; (void)op; }
void Print_SetColor(u8 color, u8 background) { (void)color; (void)background; }
void Print_SetPosition(u16 x, u16 y) { (void)y; position = x; }
void Print_SetBitmapFont(const u8* font) { (void)font; }
void Print_SetMode(u8 mode) { (void)mode; }
void VDP_CommandWait(void) {}
void VDP_EnableDisplay(bool enabled) { (void)enabled; }
void VDP_SetPalette(const u8* colors)
{ memcpy(installed_palette, colors, sizeof(installed_palette)); }
void VDP_CommandHMMV(u16 x, u16 y, u16 w, u16 h, u8 color)
{ (void)x; (void)y; (void)w; (void)h; (void)color; }
u8 GameModel_Exits(const GameState* state) { (void)state; return 0; }
bool GameModel_IsFatal(GameResult result) { (void)result; return FALSE; }
bool GameModel_IsVisited(const GameState* state, u8 room)
{ (void)state; (void)room; return FALSE; }
c8 GameMap_Passage(u8 room, GameDirection direction)
{ (void)room; (void)direction; return '1'; }
static u16 installed_color(u8 index)
{ return (u16)(installed_palette[index * 2] | ((u16)installed_palette[index * 2 + 1] << 8)); }
void Print_DrawText(const c8* value)
{
    if (position == 86) strcpy(title, value);
    if (position == 220) strcpy(number, value);
}

int main(void)
{
    GameState state = {0};
    int room, language;
    for (room = 1; room <= GAME_ROOM_COUNT; ++room)
        for (language = LANGUAGE_PORTUGUESE; language <= LANGUAGE_ENGLISH; ++language)
        {
            const char* name = room_name(room, (Language)language);
            if (!name || !*name || strlen(name) > 22 || strpbrk(name, "0123456789"))
                return 1;
        }
    if (strcmp(room_name(ROOM_MATCHES, LANGUAGE_PORTUGUESE), "CAPELA") ||
        strcmp(room_name(ROOM_BONE, LANGUAGE_ENGLISH), "MORGUE") ||
        strcmp(room_name(ROOM_WATER, LANGUAGE_PORTUGUESE), "COZINHA") ||
        strcmp(room_name(ROOM_PRISONER, LANGUAGE_ENGLISH), "WEST CELL") ||
        strcmp(room_name(ROOM_ELECTRIC_CHAIR, LANGUAGE_PORTUGUESE), "CADEIRA ELETRICA"))
        return 2;
    state.room = ROOM_PRISONER;
    GameUI_RoomTitle(&state, LANGUAGE_PORTUGUESE);
    if (strcmp(title, "CELA OESTE") || *number) return 3;
    state.room_revealed = TRUE;
    GameUI_RoomTitle(&state, LANGUAGE_ENGLISH);
    if (strcmp(title, "WEST CELL") || strcmp(number, "R064")) return 4;
    state.room = 140;
    GameUI_RoomTitle(&state, LANGUAGE_ENGLISH);
    if (strcmp(number, "R140")) return 5;
    state.room_revealed = FALSE;
    GameUI_RoomTitle(&state, LANGUAGE_ENGLISH);
    if (*number) return 6;
    state.room = 50;
    GameUI_Scene(&state, LANGUAGE_ENGLISH);
    if (wall_color != MORTAR || floor_color != PANEL || !panel_seen || crack_seen) return 7;
    panel_seen = crack_seen = 0;
    state.room = 51;
    GameUI_Scene(&state, LANGUAGE_ENGLISH);
    if (wall_color != BRICK_LIGHT || floor_color != FLOOR_LIGHT || panel_seen || !crack_seen) return 8;
    panel_seen = crack_seen = 0;
    state.room = 52;
    GameUI_Scene(&state, LANGUAGE_ENGLISH);
    if (wall_color != BRICK || floor_color != FLOOR || panel_seen || crack_seen) return 9;
    state.room = 51;
    GameUI_Scene(&state, LANGUAGE_ENGLISH);
    if (wall_color != BRICK_LIGHT || !crack_seen) return 10;
    state.room = ROOM_CELL;
    GameUI_Scene(&state, LANGUAGE_ENGLISH);
    if (wall_color != BRICK || floor_color != FLOOR) return 11;
    state.room = ROOM_COURTYARD;
    GameUI_Scene(&state, LANGUAGE_ENGLISH);
    if (wall_color != BRICK || floor_color != FLOOR) return 12;
    state.room = 1;
    GameUI_Scene(&state, LANGUAGE_ENGLISH);
    if (installed_color(PANEL) != RGB16(2, 3, 7) || wing_band_color != PANEL) return 13;
    state.room = 43;
    GameUI_Scene(&state, LANGUAGE_ENGLISH);
    if (installed_color(PANEL) != RGB16(7, 4, 0)) return 14;
    state.room = 53;
    GameUI_Scene(&state, LANGUAGE_ENGLISH);
    if (installed_color(PANEL) != RGB16(4, 2, 5)) return 15;
    state.room = 99;
    GameUI_Scene(&state, LANGUAGE_ENGLISH);
    if (installed_color(PANEL) != RGB16(1, 5, 1)) return 16;
    state.room = ROOM_CELL;
    GameUI_Scene(&state, LANGUAGE_ENGLISH);
    if (installed_color(BRICK) != RGB16(2, 4, 2)) return 17;
    state.room = ROOM_DOGS;
    GameUI_Scene(&state, LANGUAGE_ENGLISH);
    if (installed_color(BRICK) != RGB16(6, 3, 0)) return 18;
    state.room = ROOM_ELECTRIC_CHAIR;
    GameUI_Scene(&state, LANGUAGE_ENGLISH);
    if (installed_color(BRICK) != RGB16(0, 4, 0) || !chair_seen) return 19;
    state.room = ROOM_GUARD;
    guard_uniform_color = 0;
    GameUI_Scene(&state, LANGUAGE_ENGLISH);
    if (guard_uniform_color != INK) return 20;
    state.room = ROOM_PRISONER;
    prisoner_uniform_color = prisoner_stripes = 0;
    GameUI_Scene(&state, LANGUAGE_ENGLISH);
    if (prisoner_uniform_color != SHEET || prisoner_stripes != 5) return 21;
    return 0;
}
""",
                encoding="ascii",
            )
            binary = work / "test-room-names.exe"
            subprocess.run(
                ["gcc", "-std=c99", "-Wall", "-Wextra", "-Werror",
                 "-I", str(work), "-I", str(ROOT / "src"),
                 str(work / "test.c"), "-o", str(binary)],
                check=True,
            )
            subprocess.run([str(binary)], check=True)


if __name__ == "__main__":
    unittest.main()
