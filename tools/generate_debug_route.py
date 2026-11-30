import importlib.util
import re
from pathlib import Path
import sys


ROOT = Path(__file__).resolve().parent.parent
SPEC = importlib.util.spec_from_file_location(
    "game_model_tests", ROOT / "tests" / "test_game_model.py"
)
TESTS = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(TESTS)


def main():
    output = Path(sys.argv[1]) if len(sys.argv) > 1 else ROOT / "out" / "ALCATRAZ.DBG"
    route = (ROOT / "RESOLVE.md").read_text(encoding="utf-8")
    portuguese = TESTS.route_steps(route, english=False)
    english = TESTS.route_steps(route, english=True)
    if [(e, r) for _, e, r in portuguese] != [(e, r) for _, e, r in english]:
        raise SystemExit("As rotas em portugues e ingles divergem.")
    header = (ROOT / "src" / "game_model.h").read_text(encoding="utf-8")
    names = re.findall(r"\bRESULT_\w+", header[header.index("RESULT_EMPTY"):])
    content = bytearray()
    for (pt, expected, room), (en, _, _) in zip(portuguese, english):
        content += bytes([names.index(expected), room])
        content += pt.encode("ascii").ljust(26, b"\0") + en.encode("ascii").ljust(26, b"\0")
    output.parent.mkdir(parents=True, exist_ok=True)
    output.write_bytes(content)

if __name__ == "__main__":
    main()
