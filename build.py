"""Generates the build files with premake, then (for gmake) builds them with make. It's mainly for Linux.

Can be run from any folder. Examples:
    python3 build.py gmake                   Generate makefiles, and build everything.
    python3 build.py gmake TankEditor        Build only the editor (and the projects it needs).
    python3 build.py gmake TankEditor --run  Build the editor, then run it.
    py build.py vs2022                       Generate Visual Studio files (then build in Visual Studio).

Stops at the first command that fails, exiting with its exit code.
"""
import argparse
import os
import subprocess
import sys
from pathlib import Path


ROOT = Path(__file__).resolve().parent


def command(cmd: str) -> None:
    """Runs `cmd` in a shell, from the repository root. If it fails, exits with its exit code."""
    print(f"$ > {cmd}", flush=True)
    exit_code = subprocess.run(cmd, shell=True, cwd=ROOT).returncode
    if exit_code != 0:
        sys.exit(exit_code)


def editor_path() -> Path:
    """The editor's executable (Debug build)."""
    exe = "TankEditor.exe" if os.name == "nt" else "TankEditor"
    return ROOT / "Builds" / "bin" / "TankEditor" / "debug" / exe


def main() -> int:
    parser = argparse.ArgumentParser(
        description="Generates the build files with premake, then (for gmake) builds them with make.")
    parser.add_argument("build_system",
                        help="the build system to generate files for (a premake action, e.g. gmake or vs2022)")
    parser.add_argument("targets", nargs="*", default=["all"],
                        help="the make targets to build (default: all)")
    parser.add_argument("--use-premake", action=argparse.BooleanOptionalAction, default=True,
                        help="run premake first, to generate the build files")
    parser.add_argument("--use-bear", action=argparse.BooleanOptionalAction, default=True,
                        help="run make through bear, which records the compile commands in compile_commands.json")
    parser.add_argument("--gmake-fix-precompiled-header-paths", action=argparse.BooleanOptionalAction, default=True,
                        help="in compile_commands.json, replace the precompiled header paths (wrongly resolved to the "
                             "Builds folder) with the absolute path of the original header")
    parser.add_argument("--run", action=argparse.BooleanOptionalAction, default=False,
                        help="run the editor (Debug build) afterwards")
    args = parser.parse_args()

    if args.use_premake:
        premake = r".\premake\premake5" if os.name == "nt" else "premake/premake5"
        command(f"{premake} {args.build_system}")

    if args.build_system == "gmake":
        bear = "bear --append -- " if args.use_bear else ""
        command(f"{bear}make {' '.join(args.targets)}")

        # compile_commands.json only exists if bear has been used (now or in an earlier build).
        if args.gmake_fix_precompiled_header_paths and (ROOT / "compile_commands.json").exists():
            command(r"""perl -i -0pe 's|("-include",\s*")[^"]*tepch\.h"|$1'"$(pwd)"'/TankEngine/tepch.h"|g' compile_commands.json""")

    if args.run:
        editor = editor_path()
        print(f"$ > {editor.relative_to(ROOT)}", flush=True)
        return subprocess.run([str(editor)], cwd=ROOT).returncode

    return 0


if __name__ == "__main__":
    sys.exit(main())
