"""Runs the editor's automated UI tests (TankEditor/src/UITests).

Build the TankEditor project first. Examples:
    py run_ui_tests.py                  Run every test.
    py run_ui_tests.py project          Run only the tests whose name or category contains "project".
    py run_ui_tests.py open_project$    Run only the tests whose name ends with "open_project".
    py run_ui_tests.py --gui            Open the editor with the Test Engine window, to run tests by hand and watch them.
    py run_ui_tests.py --config release Run the Release build's tests.

Exits with the editor's exit code: 0 if every test passed, 1 otherwise.
"""
import argparse
import os
import subprocess
import sys
from pathlib import Path


ROOT = Path(__file__).resolve().parent


def editor_path(config: str) -> Path:
    exe = "TankEditor.exe" if os.name == "nt" else "TankEditor"
    return ROOT / "Builds" / "bin" / "TankEditor" / config / exe


def main() -> int:
    parser = argparse.ArgumentParser(description="Runs the editor's automated UI tests.")
    parser.add_argument("filter", nargs="?",
                        help="only run the tests whose name or category contains this (e.g. 'project'); "
                             "'name$' matches the end of a name, '-name' excludes tests, and commas combine filters")
    parser.add_argument("--gui", action="store_true",
                        help="open the editor with the Test Engine window instead, to run tests by hand and watch them")
    parser.add_argument("--config", default="debug", choices=["debug", "release"],
                        help="which build of the editor to run (default: debug)")
    args = parser.parse_args()

    if args.gui and args.filter:
        parser.error("a filter can't be used with --gui (filter the tests in the Test Engine window instead)")

    editor = editor_path(args.config)
    if not editor.exists():
        print(f"Can't find {editor} - build the TankEditor project ({args.config}) first.", file=sys.stderr)
        return 1

    if args.gui:
        flag = "--ui-tests-gui"
    elif args.filter:
        flag = f"--ui-tests={args.filter}"
    else:
        flag = "--ui-tests"

    # Run from the repository root, as Visual Studio's debugger does (see debugdir in TankEditor/premake5.lua).
    print(f"$ > {editor.relative_to(ROOT)} {flag}", flush=True)
    return subprocess.run([str(editor), flag], cwd=ROOT).returncode


if __name__ == "__main__":
    sys.exit(main())
