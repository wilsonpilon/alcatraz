from pathlib import Path
import shutil
import subprocess
import tempfile
import unittest
import sys


ROOT = Path(__file__).resolve().parent.parent


@unittest.skipUnless(shutil.which("gcc"), "gcc necessário para testar o autoplayer")
class GameDebugTest(unittest.TestCase):
    def test_autoplay_checks_full_route_and_hands_off_at_room(self):
        with tempfile.TemporaryDirectory(prefix="alcatraz-debug-") as directory:
            work = Path(directory)
            (work / "out").mkdir()
            subprocess.run(
                [sys.executable, str(ROOT / "tools" / "generate_debug_route.py"),
                 str(work / "ALCATRAZ.DBG")],
                check=True,
            )
            (work / "dos.h").write_text(
                "#include <stdio.h>\n"
                "#define O_RDONLY 1\n"
                "static FILE* g_file;\n"
                "static u8 DOS_FOpen(const c8* n, u8 m) { (void)m; g_file = fopen(n, \"rb\"); return g_file ? 1 : 0xFF; }\n"
                "static u16 DOS_FRead(u8 h, void* b, u16 c) { (void)h; return (u16)fread(b, 1, c, g_file); }\n"
                "static u8 DOS_FClose(u8 h) { (void)h; fclose(g_file); return 0; }\n",
                encoding="ascii",
            )
            (work / "msxgl.h").write_text(
                "typedef unsigned char u8;\n"
                "typedef unsigned short u16;\n"
                "typedef char c8;\n"
                "typedef unsigned char bool;\n"
                "#define TRUE 1\n#define FALSE 0\n#define KEY_ESC 1\n"
                "bool Keyboard_IsKeyPressed(u8 key);\nvoid Halt(void);\n",
                encoding="ascii",
            )
            (work / "test.c").write_text(
                """
#include "game_debug.h"
#include "game_input.h"
#include "game_ui.h"

static u8 stop_at_first_room;
static bool escape_pressed;
static u8 failures;
static u16 prompts;
static GameState* g_state;

bool Keyboard_IsKeyPressed(u8 key)
{
    if (key == KEY_ESC && escape_pressed)
    {
        escape_pressed = FALSE;
        return TRUE;
    }
    return FALSE;
}

void Halt(void) {}
void GameInput_Reset(void) {}

u8 GameInput_Read(void)
{
    if (stop_at_first_room)
    {
        stop_at_first_room = FALSE;
        escape_pressed = TRUE;
        return GAME_INPUT_ESCAPE;
    }
    return g_state && g_state->escaped ? GAME_INPUT_ESCAPE : 'A';
}

void GameUI_Init(const GameState* state, Language language)
{
    (void)state;
    (void)language;
}

void GameUI_Inventory(const GameState* state, Language language)
{
    (void)state;
    (void)language;
}

void GameUI_Scene(const GameState* state, Language language)
{
    (void)state;
    (void)language;
}

void GameUI_Result(const GameState* state, Language language, GameResult result)
{
    (void)state;
    (void)language;
    (void)result;
}

void GameUI_Input(const c8* input) { (void)input; }
void GameUI_DebugPrompt(Language language) { (void)language; ++prompts; }
void GameUI_DebugFailure(Language language) { (void)language; ++failures; }

int main(void)
{
    GameState state;
    g_state = &state;
    GameModel_Init(&state);
    stop_at_first_room = TRUE;
    GameDebug_Autoplay(&state, LANGUAGE_PORTUGUESE);
    if (state.room != 78 || state.escaped || failures) return 1;

    GameModel_Init(&state);
    GameDebug_Autoplay(&state, LANGUAGE_ENGLISH);
    if (state.room != ROOM_WELL || !state.escaped || failures || !prompts) return 2;
    return 0;
}
""",
                encoding="ascii",
            )
            binary = work / "test-debug.exe"
            subprocess.run(
                [
                    "gcc", "-std=c99", "-Wall", "-Wextra", "-Werror",
                    "-I", str(work), "-I", str(ROOT),
                    "-I", str(ROOT / "src"), str(ROOT / "src" / "game_map.c"),
                    str(ROOT / "src" / "game_model.c"),
                    str(ROOT / "src" / "game_debug.c"), str(work / "test.c"),
                    "-o", str(binary),
                ],
                check=True,
            )
            subprocess.run([str(binary)], check=True, cwd=work)


if __name__ == "__main__":
    unittest.main()
