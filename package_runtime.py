"""Creates a player runtime for this platform: the built player and engine, which an editor on another platform
exports projects for this platform with (see "Exporting" in the README).

Build TankPlayer first. Can be run from any folder. Examples:
    python3 package_runtime.py                       Package the Debug build into Builds/runtimes/<platform>.
    python3 package_runtime.py --config release      Package the Release build.
    py package_runtime.py --output <editor folder>/runtimes/win-x64

Then copy the folder to `runtimes/<platform>`, beside the other platform's TankEditor executable.
"""
import argparse
import os
import shutil
import sys
from pathlib import Path


ROOT = Path(__file__).resolve().parent

# The platform's identifier, and the files the player needs beside it.
# These must match TankEngine/src/Project/Export.cpp.
if os.name == "nt":
    PLATFORM = "win-x64"
    RUNTIME_FILES = ["TankPlayer.exe", "TankEngine.dll", "assimp-vc143-mt.dll", "nethost.dll",
                     "TankCSharpBindings.dll", "TankCSharpBindings.runtimeconfig.json"]
else:
    PLATFORM = "linux-x64"
    RUNTIME_FILES = ["TankPlayer", "libTankEngine.so",
                     "TankCSharpBindings.dll", "TankCSharpBindings.runtimeconfig.json"]


def main() -> int:
    parser = argparse.ArgumentParser(description="Creates a player runtime for this platform from the built player "
                                                 "and engine, for an editor on another platform to export with.")
    parser.add_argument("--config", default="debug", choices=["debug", "release"],
                        help="the build configuration to package (default: debug)")
    parser.add_argument("--output", type=Path, default=None,
                        help=f"the folder to create (default: Builds/runtimes/{PLATFORM}); it's replaced if it exists")
    args = parser.parse_args()

    output = args.output.resolve() if args.output else ROOT / "Builds" / "runtimes" / PLATFORM
    bin_dir = ROOT / "Builds" / "bin"
    # As in an export from the editor: the engine, then the player (whose folder can contain copies of the engine's
    # files, on Windows).
    sources = [bin_dir / "TankEngine" / args.config, bin_dir / "TankPlayer" / args.config]

    missing = [file for file in RUNTIME_FILES if not any((source / file).is_file() for source in sources)]
    if missing:
        print(f"Missing {', '.join(missing)} from {' and '.join(str(s) for s in sources)}. "
              f"Build TankPlayer ({args.config}) first.", file=sys.stderr)
        return 1

    if output.exists():
        shutil.rmtree(output)
    for source in sources:
        shutil.copytree(source, output, dirs_exist_ok=True)

    print(f"Created the {PLATFORM} player runtime in {output}.")
    print(f"Copy it to runtimes/{PLATFORM}, beside the TankEditor executable on another platform, to export for {PLATFORM}.")
    return 0


if __name__ == "__main__":
    sys.exit(main())
