# Preview
![image](https://github.com/user-attachments/assets/cdc3609c-a13f-4393-b11c-93826cc0753b)

# Description
A C++ graphics rendering application using OpenGL and the GUI framework "dear ImGUI".

# Roadmap/Features
## Engine: Systems
- [x] ECS (EnTT), with entities in a tree hierarchy
- [ ] Reflection
## Engine: Components
- [x] Camera
- [ ] Text rendering
- [x] Audio source (miniaudio)
- [x] 2D Sprite (stb_image)
- [x] 3D Model (Assimp)
- [x] Skybox (cube-map texture rendered behind everything else)
- [x] Directional Light
- [ ] Point Light (untested)
## Engine: Utils
- [x] Event System for variadic generic events (e.g. `Event<GameEntity*, int, int>`)
- [x] JSON scene serialisation
## Engine: Physics
- [ ] Planetary gravity physics (broken since the ECS refactor: velocities are calculated, but never applied)
## Engine: Lua Scripting
- [x] Basic interop Lua <-> C++
- [x] `Start`, `Update` and `OnDestroy`, and logging to the Console
- [x] Entity bindings (name, transform, key input)
- [x] Camera bindings (`Scene.current.active_camera:set_pos`)
- [x] KeyInput bindings (W, A, S, D only)
- [x] Time bindings (frame delta time, time since Play started)
- [x] Type hints / documentation, generated from the bindings
## Engine: C# Scripting
- [x] .NET 10 (CoreCLR) hosting, started when the first C# script is created
- [x] Scripts built and loaded when Play starts
- [x] `Start`, `Update`, `OnDestroy`, and logging to the Console
- [x] Time (`Time.DeltaTime`, `Time.SincePlayStarted`)
- [x] Entity bindings (name, enabled, visible, transform, hierarchy, key input, destroy)
- [ ] Exported games prebuild scripts
## Editor: UI
- [x] Entity tree, with the Scene as the root
- [x] Hierarchy window, displaying and allowing interaction with the entity tree
- [x] Inspector window, allowing modification of an entity's components
- [x] Scene View window, displaying the rendered scene in a container
- [x] Console window, displaying debugging information
- [x] Profiler window (frame time, memory usage)
- [x] Highlight selected entities using stencil buffer
- [ ] Gizmos for Lights and Cameras to show their positions, with RGBA sprites (WIP)
- [x] Saving and loading of scenes
- [x] Projects: create, open, and export (with a standalone player)

# Minimum Requirements
## Running (Editor and Player)
- **OS:** 64-bit (x86_64) Windows 10/11, or Linux. macOS is not supported, as its OpenGL stops at 4.1.
- **GPU and driver:** OpenGL **4.3** core profile. The engine uses 4.3 features
(shader storage buffers for lights, debug output, `#version 430` shaders).
- **Texture units:** at least **32** fragment shader texture units (`GL_MAX_TEXTURE_IMAGE_UNITS`).
The main shader (`core-assets/shaders/shader.frag`) has 16 diffuse and 16 specular samplers, which is more than
the 16 that OpenGL 4.3 guarantees.

To check a GPU on Linux, run `glxinfo -B` (from `mesa-utils`) and look at "Max core profile version".

- **C# scripts:** 
- Projects that use C# scripting need the [.NET 10 SDK](https://dotnet.microsoft.com/download/dotnet/10.0) to build the scripts.

## Building
- **All platforms:** Git (with submodules), a C++23 compiler with `std::format`, and the
[.NET 10 SDK](https://dotnet.microsoft.com/download/dotnet/10.0) (which builds the C# scripting API, `TankCSharpBindings`).
- **Windows:** Visual Studio 2026 with the "Desktop development with C++" workload.
- **Linux:** GCC 13 or newer (the first with `std::format`), `make`, `perl`, the packages in `apt-packages.txt`,
and Python 3.12 or newer for `build.py`.

# Project Setup
- You can run `setup.py` to handle the submodule step for you.

1. Initialise submodules (`git clone --recurse-submodules` or `git submodule update --init --recursive`)
2. Ensure you have a compatible compiler (see [Building](#building)).

## Linux
You will need to install dependencies yourself:
- `xargs sudo apt-get -y install < apt-packages.txt`  

To uninstall these dependencies, replace `install` in the
above command with `remove`, or `purge`.

# Project Building
- Build the `TankEditor` project for the Editor (UI).
- Build the `TankPlayer` project for the Standalone Player (no UI).
- No engine binaries are located in this repo, so instead use premake5 to generate them.
- Premake binaries for Windows/Linux are included in the `premake` folder, but you may want/need to use your own version.  
- Example build command (Windows): `./premake/premake5 vs2026`. 
- Example build command (Linux): `py build.py gmake`. 

# Testing
- **Unit tests:** build and run `TankTests`.
  - The Player tests (`TankTests/src/PlayerTests.cpp`) export the demo project, then run the exported player. Running
  the player needs a display and OpenGL 4.3. CI provides these with Mesa's software renderer (and Xvfb on Linux);
  locally, `xvfb-run -a ./Builds/bin/TankTests/debug/TankTests` does the same on Linux.
  - `TankTests -ts=Player` runs only the Player tests, and `TankTests -tse=Player` skips them.
  - `TankPlayer --frames=N` quits after N frames. The player exits with code 0 on success, 1 if it can't load its
  scene, and 2 if its arguments are invalid.
- **UI tests:** build `TankEditor`, then run `py run_ui_tests.py` (`python3` on Linux) from the repository root.
It runs the automated UI tests (in `TankEditor/src/UITests`), which drive the editor with simulated mouse and keyboard
input, then exits with code 0 if they all passed (1 otherwise).
  - `py run_ui_tests.py <filter>` runs only the tests whose name or category contains the filter (e.g. `project`).
  `open_project$` matches only names ending with `open_project`, `-<filter>` excludes tests, and commas combine filters.
  - `py run_ui_tests.py --gui` opens the editor with the Test Engine window, so you can run tests by hand and watch them.
  - `--config release` runs the Release build.
  - The script runs `TankEditor` with `--ui-tests`, `--ui-tests=<filter>` or `--ui-tests-gui`, which can also be passed
  to it directly.
  - They need a display and OpenGL 4.3, so cannot be run by CI.

# Scripting
- Scripts can be written in Lua or C#.
- To attach one to an entity, enter its path in the Inspector's "Add Script" box, relative to the project's `assets` folder (e.g. `scripts/player.lua`).
- Scripts only run in Play Mode.

## Lua
- A script can define global functions, which the engine calls:
  - `Start`, when the script starts (when Play Mode starts, or when its entity is first enabled or added in Play Mode).
  - `Update`, which is run every frame.
  - `OnDestroy`, when the script stops (when Play Mode stops, or its entity is destroyed).
- The engine loads the latest version of each script when Play Mode starts.
- The script's entity is the global `entity`. Other bindings include `Vec3`, `KeyCode`/`KeyState`, `Scene.current`,
  `Time.delta`, `Time.since_play_started`, and `Log.trace`, `Log.info`, `Log.warn`, `Log.error`.
- Lua's `math`, `string`, `table`, `coroutine` and `utf8` libraries are available.
- Errors are shown in the Console. A script that raises an error is stopped until Play restarts.
- Documentation for [LuaLS](https://github.com/LuaLS/lua-language-server) is generated from the bindings, into the
  project's `TankLuaDocs` folder, whenever the project is opened in the editor.
- You need to use LuaLS to benefit from these type hints.

## C#
- Scripts must have the same class name as the file name.
- They must also inherit from a base interop class, `Script`.
- The engine builds the latest version of every such script upon entering Play Mode.
- Helper interop functions:
  - `Start`, which runs in the same frame as script construction (right after).
  - `Update`, which is run every frame.
  - `OnDestroy`, which is run in the same frame as script destruction (right before).
  - `Log.Trace`, `Log.Info`, `Log.Warn`, `Log.Error`, which sends logs to the console, via the engine logger.
  - `Time.DeltaTime` (the time since the previous frame) and `Time.SincePlayStarted`, in seconds.
  - `Entity`, the `GameEntity` the script is attached to (also usable in its constructor), with its `Name`, `Enabled`,
  `Visible`, `Transform` (`Translation`, `Rotation`, `Scale`, `Parent`, `GetChild`), `Children`, `KeyInput` and `Destroy()`.
- Using an entity after it's been destroyed, or from another thread (e.g. after an `await`), throws an exception.
- Compile errors are shown in the Console. A script that throws an exception is stopped until Play restarts.
- Code completion support - open `GameScripts.csproj` in your IDE (auto-generated in the project folder).

# References
### Tutorials
- The Cherno
- [learnopengl.com](https://learnopengl.com/)
### UI
- [Dear ImGui](https://github.com/ocornut/imgui)
- [nativefiledialog-extended](https://github.com/btzy/nativefiledialog-extended)
### OpenGL
- OpenGL (Khronos)
- [GLFW](https://github.com/glfw/glfw)
- [GLAD](https://github.com/Dav1dde/glad)
- [GLM](https://github.com/g-truc/glm)
### ECS
- [EnTT](https://github.com/skypjack/entt)
### Resource Loading
- [stb_image](https://github.com/nothings/stb/blob/master/stb_image.h)
- [assimp](https://github.com/assimp/assimp)
- [ffmpeg](https://git.ffmpeg.org/ffmpeg.git) (submodule only; not yet used)
### Audio
- [miniaudio](https://github.com/mackron/miniaudio)
### Scripting
- [Lua](https://github.com/lua/lua)
- [sol2](https://github.com/ThePhd/sol2)
- [LuaLS](https://github.com/LuaLS/lua-language-server) (type hints)
- [.NET hosting](https://learn.microsoft.com/dotnet/core/tutorials/netcore-hosting) (C# scripts, with nethost and hostfxr)
### Logging
- [spdlog](https://github.com/gabime/spdlog)
### JSON / Serialisation
- [nlohmann/json](https://github.com/nlohmann/json)
### Testing
- [doctest](https://github.com/doctest/doctest)
- [Dear ImGui Test Engine](https://github.com/ocornut/imgui_test_engine) (UI tests)
### Tooling
- [premake](https://premake.github.io/)
### Misc
- [KeyInput](https://stackoverflow.com/questions/55573238/how-do-i-do-a-proper-input-class-in-glfw-for-a-game-engine)
