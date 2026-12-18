#include <doctest/doctest.h>
#include <cstdlib>
#include <fstream>
#include <sstream>
#include <Log.h>
#include <Project/Project.h>
#include <Project/Export.h>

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
