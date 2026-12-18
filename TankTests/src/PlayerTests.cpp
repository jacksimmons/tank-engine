#include <doctest/doctest.h>
#include <cstdlib>
#include <fstream>
#include <sstream>
#include <spdlog/sinks/ostream_sink.h>
#include <Log.h>
#include <Project/Project.h>
#include <Project/Export.h>
#include <FS/Dir.h>

#ifndef _WIN32
#include <sys/wait.h>
#endif


// Exports the demo project, then runs the exported player as a separate process.
// Running the player needs OpenGL 4.3 (and a display), as the player opens a window.
// For machines without a GPU, use a software renderer (e.g. Mesa's llvmpipe), as the CI does.
namespace
{
	using namespace Tank;


#ifdef _WIN32
	constexpr const char *PLAYER_FILE = "TankPlayer.exe";
	constexpr const char *ENGINE_FILE = "TankEngine.dll";
#else
	constexpr const char *PLAYER_FILE = "TankPlayer";
	constexpr const char *ENGINE_FILE = "libTankEngine.so";
#endif


	/// @brief Changes the working directory, and restores it when destroyed.
	struct WorkingDirectory
	{
		fs::path previous = fs::current_path();

		WorkingDirectory(const fs::path &dir) { fs::current_path(dir); }
		~WorkingDirectory() { fs::current_path(previous); }
	};


	/// @brief A process's exit code, and everything it wrote to stdout and stderr.
	struct ProcessResult
	{
		int exitCode;
		std::string output;
	};


	/// @brief Runs a program from the working directory `cwd`, and waits for it to exit.
	ProcessResult runProcess(const fs::path &program, const std::string &args, const fs::path &cwd)
	{
		const fs::path outputFile = fs::temp_directory_path() / "TankTests-PlayerOutput.txt";
		std::string command = std::format("\"{}\" {} > \"{}\" 2>&1", program.string(), args, outputFile.string());
#ifdef _WIN32
		// cmd.exe strips the first and last quote from a command that starts with one, so add an outer pair.
		command = "\"" + command + "\"";
#endif

		int status;
		{
			WorkingDirectory workingDir(cwd);
			status = std::system(command.c_str());
		}

		// On Windows, `std::system` returns the exit code. On Linux, it returns a wait status.
#ifdef _WIN32
		const int exitCode = status;
#else
		const int exitCode = WIFEXITED(status) ? WEXITSTATUS(status) : -1;
#endif

		std::ifstream file(outputFile, std::ios::binary);
		std::stringstream output;
		output << file.rdbuf();
		return { exitCode, output.str() };
	}


	/// @brief A fresh, empty directory in %TEMP%.
	fs::path emptyTempDir(const std::string &name)
	{
		const fs::path dir = fs::temp_directory_path() / name;
		fs::remove_all(dir);
		fs::create_directories(dir);
		return dir;
	}


	/// @brief A copy of the demo project in %TEMP%, outside the repository (as a user's project would be).
	/// Copied once, then shared by the tests.
	const fs::path &demoProject()
	{
		static const fs::path projectDir = []
		{
			const fs::path dir = emptyTempDir("TankTests-PlayerProject");
			fs::copy(TANK_TESTS_DEMOPROJECTDIR, dir, fs::copy_options::recursive);
			return dir;
		}();
		return projectDir;
	}


	/// @brief The demo project, exported to %TEMP%. Exported once, then shared by the tests.
	const fs::path &exportedDemoProject()
	{
		static const fs::path exportDir = []
		{
			const fs::path dir = fs::temp_directory_path() / "TankTests-PlayerExport";
			fs::remove_all(dir);

			// Export works from the project's root, as in the editor.
			WorkingDirectory workingDir(demoProject());
			std::unique_ptr<Project> project = Project::loadFromDir(".");
			REQUIRE(project != nullptr);
			REQUIRE(Export::project(*project, dir));
			return dir;
		}();
		return exportDir;
	}

	/// @brief Records everything the engine logs while it exists.
	struct LogCapture
	{
		std::ostringstream log;
		std::vector<spdlog::sink_ptr> previousSinks = Log::getCoreLogger()->sinks();

		LogCapture()
		{
			auto sink = std::make_shared<spdlog::sinks::ostream_sink_mt>(log);
			sink->set_pattern("%v");
			Log::getCoreLogger()->sinks() = { sink };
		}
		~LogCapture() { Log::getCoreLogger()->sinks() = previousSinks; }
	};


	/// @brief A platform other than the host.
	constexpr Export::Platform otherPlatform()
	{
		return Export::hostPlatform() == Export::Platform::WindowsX64 ? Export::Platform::LinuxX64 : Export::Platform::WindowsX64;
	}


	/// @brief A fake player runtime for a platform in %TEMP%, as if built on that platform: each runtime file
	/// contains its own name. The player isn't executable, as if copied from Windows.
	/// It also contains a file that isn't required, and a subfolder, which an export copies too.
	/// @param skip A runtime file to leave out (to make the runtime incomplete).
	fs::path fakeRuntime(Export::Platform platform, std::string_view skip = {})
	{
		const fs::path dir = emptyTempDir(std::format("TankTests-Runtime-{}", Export::platformId(platform)));
		for (std::string_view file : Export::runtimeFiles(platform))
		{
			if (file != skip) std::ofstream(dir / file) << file;
		}
		std::ofstream(dir / "Extra.txt") << "Extra";
		fs::create_directories(dir / "subfolder");
		std::ofstream(dir / "subfolder" / "Nested.txt") << "Nested";

		fs::permissions(dir / Export::playerFile(platform), fs::perms::owner_exec | fs::perms::group_exec | fs::perms::others_exec, fs::perm_options::remove);
		return dir;
	}


	/// @brief A file's contents.
	std::string readFile(const fs::path &path)
	{
		std::ifstream file(path, std::ios::binary);
		std::stringstream contents;
		contents << file.rdbuf();
		return contents.str();
	}
}


TEST_SUITE("Export")
{
	TEST_CASE("Platforms have their own file names")
	{
		CHECK(Export::playerFile(Export::Platform::WindowsX64) == "TankPlayer.exe");
		CHECK(Export::playerFile(Export::Platform::LinuxX64) == "TankPlayer");
		CHECK(Export::playerFile(Export::hostPlatform()) == PLAYER_FILE);

		auto contains = [](Export::Platform platform, std::string_view file)
		{
			return std::ranges::find(Export::runtimeFiles(platform), file) != Export::runtimeFiles(platform).end();
		};
		CHECK(contains(Export::Platform::WindowsX64, "TankEngine.dll"));
		CHECK(contains(Export::Platform::WindowsX64, "assimp-vc143-mt.dll"));
		CHECK(contains(Export::Platform::WindowsX64, "nethost.dll"));
		CHECK(contains(Export::Platform::LinuxX64, "libTankEngine.so"));
		CHECK(contains(Export::hostPlatform(), ENGINE_FILE));
		for (Export::Platform platform : Export::PLATFORMS)
		{
			CAPTURE(Export::platformName(platform));
			CHECK(contains(platform, "TankCSharpBindings.dll"));
			CHECK(contains(platform, "TankCSharpBindings.runtimeconfig.json"));
		}
	}


	TEST_CASE("A platform's default player runtime is in runtimes/<platform>, beside the executable")
	{
		CHECK(Export::runtimeDir(Export::Platform::WindowsX64) == Dir::getModuleDir(Dir::Module::Client) / "runtimes" / "win-x64");
		CHECK(Export::runtimeDir(Export::Platform::LinuxX64) == Dir::getModuleDir(Dir::Module::Client) / "runtimes" / "linux-x64");
	}


	TEST_CASE("An export for the host platform contains all of its runtime files")
	{
		const fs::path &dir = exportedDemoProject();
		for (std::string_view file : Export::runtimeFiles(Export::hostPlatform()))
		{
			CAPTURE(file);
			CHECK(fs::is_regular_file(dir / file));
		}
		CHECK((fs::status(dir / PLAYER_FILE).permissions() & fs::perms::owner_exec) != fs::perms::none);
	}


	// Exporting for every platform, from a player runtime, tests exporting for the other platform from either OS.
	TEST_CASE("An export from a player runtime contains the runtime, the project's assets and the core assets")
	{
		WorkingDirectory workingDir(demoProject());
		std::unique_ptr<Project> project = Project::loadFromDir(".");
		REQUIRE(project != nullptr);

		for (Export::Platform platform : Export::PLATFORMS)
		{
			CAPTURE(Export::platformName(platform));
			const fs::path runtime = fakeRuntime(platform);
			const fs::path dir = fs::temp_directory_path() / std::format("TankTests-Export-{}", Export::platformId(platform));
			fs::remove_all(dir);

			REQUIRE(Export::project(*project, dir, platform, runtime));

			// Every file comes from the runtime (not the host's build)
			for (std::string_view file : Export::runtimeFiles(platform))
			{
				CAPTURE(file);
				CHECK(readFile(dir / file) == file);
			}
			CHECK(readFile(dir / "Extra.txt") == "Extra");
			CHECK(readFile(dir / "subfolder" / "Nested.txt") == "Nested");
			if (platform != Export::hostPlatform())
			{
				CHECK_FALSE(fs::exists(dir / PLAYER_FILE));
				CHECK_FALSE(fs::exists(dir / ENGINE_FILE));
			}

			CHECK(fs::is_regular_file(dir / "assets" / "scene.json"));
			CHECK(fs::is_directory(dir / "core-assets" / "shaders"));

			// The Linux player is made executable
			if (platform == Export::Platform::LinuxX64)
			{
				const fs::perms perms = fs::status(dir / Export::playerFile(platform)).permissions();
				CHECK((perms & fs::perms::owner_exec) != fs::perms::none);
			}
		}
	}


	TEST_CASE("Exporting from an incomplete player runtime fails, lists the missing files, and writes nothing")
	{
		WorkingDirectory workingDir(demoProject());
		std::unique_ptr<Project> project = Project::loadFromDir(".");
		REQUIRE(project != nullptr);

		const Export::Platform platform = otherPlatform();
		const std::string_view engineFile = Export::runtimeFiles(platform)[1];
		const fs::path runtime = fakeRuntime(platform, engineFile);
		CHECK(Export::missingRuntimeFiles(platform, std::span(&runtime, 1)) == std::vector<std::string>{ std::string(engineFile) });

		SUBCASE("Into a new directory")
		{
			const fs::path dir = fs::temp_directory_path() / "TankTests-ExportIncomplete";
			fs::remove_all(dir);

			LogCapture capture;
			CHECK_FALSE(Export::project(*project, dir, platform, runtime));
			CHECK(capture.log.str().find(engineFile) != std::string::npos);
			CHECK_FALSE(fs::exists(dir));
		}

		SUBCASE("Into an empty directory")
		{
			const fs::path dir = emptyTempDir("TankTests-ExportIncomplete");
			CHECK_FALSE(Export::project(*project, dir, platform, runtime));
			CHECK(fs::is_empty(dir));
		}
	}


	TEST_CASE("Exporting from a player runtime that doesn't exist fails, and writes nothing")
	{
		WorkingDirectory workingDir(demoProject());
		std::unique_ptr<Project> project = Project::loadFromDir(".");
		REQUIRE(project != nullptr);

		const fs::path dir = emptyTempDir("TankTests-ExportNoRuntime");
		const fs::path runtime = fs::temp_directory_path() / "TankTests-RuntimeMissing";
		fs::remove_all(runtime);

		LogCapture capture;
		CHECK_FALSE(Export::project(*project, dir, otherPlatform(), runtime));
		CHECK(capture.log.str().find(runtime.string()) != std::string::npos);
		CHECK(fs::is_empty(dir));

		// With no runtime given, the other platform's default runtime is used (which the tests don't have)
		if (!fs::exists(Export::runtimeDir(otherPlatform())))
		{
			CHECK_FALSE(Export::project(*project, dir, otherPlatform()));
			CHECK(capture.log.str().find(Export::runtimeDir(otherPlatform()).string()) != std::string::npos);
			CHECK(fs::is_empty(dir));
		}
	}
}


TEST_SUITE("Player")
{
	TEST_CASE("An export contains the player, the engine and the project's assets")
	{
		const fs::path &dir = exportedDemoProject();

		CHECK(fs::is_regular_file(dir / PLAYER_FILE));
		CHECK(fs::is_regular_file(dir / ENGINE_FILE));
		CHECK(fs::is_regular_file(dir / "assets" / "scene.json"));
		CHECK(fs::is_directory(dir / "core-assets" / "shaders"));
	}


	TEST_CASE("Exporting to a directory that isn't empty fails")
	{
		const fs::path dir = emptyTempDir("TankTests-PlayerExportNotEmpty");
		std::ofstream(dir / "file.txt") << "Not empty";

		WorkingDirectory workingDir(demoProject());
		std::unique_ptr<Project> project = Project::loadFromDir(".");
		REQUIRE(project != nullptr);
		CHECK_FALSE(Export::project(*project, dir));
		CHECK(fs::is_regular_file(dir / "file.txt"));
		CHECK_FALSE(fs::exists(dir / PLAYER_FILE));
	}


	// Running from another directory checks that the player finds its own files: the engine library
	// (on Linux, through the player's rpath), and the assets (by changing the working directory).
	TEST_CASE("An exported player runs from another working directory")
	{
		const fs::path &dir = exportedDemoProject();
		const fs::path elsewhere = emptyTempDir("TankTests-PlayerElsewhere");

		ProcessResult result = runProcess(dir / PLAYER_FILE, "--frames=10", elsewhere);
		INFO("Player output:\n", result.output);
		CHECK(result.exitCode == 0);
	}


	TEST_CASE("An exported player runs the demo project's Lua script without errors")
	{
		const fs::path &dir = exportedDemoProject();

		ProcessResult result = runProcess(dir / PLAYER_FILE, "--frames=10", dir);
		INFO("Player output:\n", result.output);
		CHECK(result.exitCode == 0);
		CHECK_FALSE(result.output.contains("Lua >"));
	}


	// Regression test for scripts not updating in the player.
	TEST_CASE("An exported player starts and updates Lua scripts, every frame")
	{
		// Copy the export, replacing the demo's Lua script with one which logs its progress.
		const fs::path dir = emptyTempDir("TankTests-PlayerLua");
		fs::copy(exportedDemoProject(), dir, fs::copy_options::recursive);
		std::ofstream(dir / "assets" / "scripts" / "player.lua", std::ios::trunc) << R"lua(
			local updates = 0
			function Start() Log.info("Player script started for " .. entity.name) end
			function Update()
				updates = updates + 1
				if updates == 10 then Log.info("Player script updated 10 times") end
			end
		)lua";

		ProcessResult result = runProcess(dir / PLAYER_FILE, "--frames=10", dir);
		INFO("Player output:\n", result.output);
		CHECK(result.exitCode == 0);
		CHECK(result.output.contains("Player script started for "));
		CHECK(result.output.contains("Player script updated 10 times"));
	}


	TEST_CASE("An exported player fails if its scene is missing")
	{
		// Copy the export, without the scene
		const fs::path dir = emptyTempDir("TankTests-PlayerNoScene");
		fs::copy(exportedDemoProject(), dir, fs::copy_options::recursive);
		REQUIRE(fs::remove(dir / "assets" / "scene.json"));

		ProcessResult result = runProcess(dir / PLAYER_FILE, "--frames=10", dir);
		INFO("Player output:\n", result.output);
		CHECK(result.exitCode == 1);
	}


	TEST_CASE("An exported player fails if its arguments are invalid")
	{
		const fs::path &dir = exportedDemoProject();

		for (const std::string args : { "--frames=0", "--frames=abc", "--frames=", "--unknown" })
		{
			CAPTURE(args);
			ProcessResult result = runProcess(dir / PLAYER_FILE, args, dir);
			INFO("Player output:\n", result.output);
			CHECK(result.exitCode == 2);
		}
	}
}
