#include <doctest/doctest.h>
#include <fstream>
#include <sstream>
#include <thread>
#include <spdlog/sinks/ostream_sink.h>
#include <Log.h>
#include <Components/Transform.h>
#include <Scene/Scene.h>
#include <Scene/GameEntity.h>
#include <Scripting/Script.h>
#include <Scripting/LuaScript.h>
#include <Static/Time.h>


namespace
{
	using namespace Tank;


	/// @brief An entity in an (active) scene, with an empty project in %TEMP% as the working directory (as in the
	/// editor), and the engine's log captured.
	/// Tests write their scripts into the project's assets/scripts folder.
	struct LuaFixture
	{
		struct SavedLogger
		{
			std::shared_ptr<spdlog::logger> logger;
			std::vector<spdlog::sink_ptr> sinks;
			spdlog::level::level_enum level;
		};

		fs::path previousDir = fs::current_path();
		std::ostringstream log;
		std::vector<SavedLogger> savedLoggers;
		Scene scene;
		GameEntity *entity = nullptr;

		LuaFixture()
		{
			const fs::path project = fs::temp_directory_path() / "TankTests-LuaProject";
			fs::remove_all(project);
			fs::create_directories(project / "assets" / "scripts");
			fs::current_path(project);

			// Capture the log at trace level, to search it in the tests.
			auto sink = std::make_shared<spdlog::sinks::ostream_sink_mt>(log);
			sink->set_pattern("%v");
			for (const auto &logger : { Log::getCoreLogger(), Log::getClientLogger() })
			{
				savedLoggers.push_back({ logger, logger->sinks(), logger->level() });
				logger->sinks() = { sink };
				logger->set_level(spdlog::level::trace);
			}

			Scene::s_activeScene = &scene;

			std::unique_ptr<GameEntity> child = scene.createEntity();
			entity = child.get();
			entity->setName("Tester");
			scene.root()->transform().addChild(std::move(child));
			scene.root()->preupdate(); // Complete the adoption
		}

		~LuaFixture()
		{
			// Stop Play mode
			scene.shutdown();
			Scene::s_activeScene = nullptr;

			for (const auto &saved : savedLoggers)
			{
				saved.logger->sinks() = saved.sinks;
				saved.logger->set_level(saved.level);
			}
			fs::current_path(previousDir);
		}

		/// @brief Writes a script to assets/`path`.
		void writeScript(const std::string &path, const std::string &source)
		{
			std::ofstream(fs::path("assets") / path, std::ios::binary | std::ios::trunc) << source;
		}

		void addScript(GameEntity *to, const std::string &path)
		{
			auto script = Script::createScript(to, Res(path));
			REQUIRE(script.has_value());
			to->addScript(std::move(script.value()));
		}

		/// @brief Writes a script to assets/scripts/test.lua, and adds it to the entity.
		void addScript(const std::string &source)
		{
			writeScript("scripts/test.lua", source);
			addScript(entity, "scripts/test.lua");
		}

		/// @brief Starts Play mode (if it hasn't already), and runs `frames` frames.
		void play(int frames)
		{
			scene.startup();
			for (int i = 0; i < frames; i++)
			{
				scene.root()->update();
			}
		}

		/// @brief The number of times `text` has been logged.
		int countLogged(const std::string &text) const
		{
			const std::string logged = log.str();
			int count = 0;
			for (size_t pos = logged.find(text); pos != std::string::npos; pos = logged.find(text, pos + text.size()))
			{
				count++;
			}
			return count;
		}

		/// @brief Whether `first` and `second` have both been logged, with `first` logged before `second`.
		bool loggedBefore(const std::string &first, const std::string &second) const
		{
			const std::string logged = log.str();
			const size_t firstPos = logged.find(first);
			const size_t secondPos = logged.find(second);
			return firstPos != std::string::npos && secondPos != std::string::npos && firstPos < secondPos;
		}
	};


	/// @brief Logs each stage of its life, so tests can check their order and count.
	constexpr const char *LIFECYCLE_SCRIPT = R"lua(
		local updates = 0
		Log.info("Lifecycle loaded")

		function Start()
			Log.info("Lifecycle started for " .. entity.name)
		end

		function Update()
			updates = updates + 1
			Log.info("Lifecycle updated " .. updates .. " time(s)")
		end

		function OnDestroy()
			Log.info("Lifecycle destroyed for " .. entity.name .. " after " .. updates .. " update(s)")
		end
	)lua";
}


TEST_SUITE("LuaScript")
{
	TEST_CASE_FIXTURE(LuaFixture, "Script::createScript creates a Lua script for a .lua file")
	{
		writeScript("scripts/test.lua", "");
		auto script = Script::createScript(entity, Res("scripts/test.lua"));

		REQUIRE(script.has_value());
		CHECK(dynamic_cast<LuaScript *>(script.value().get()) != nullptr);
	}

	TEST_CASE_FIXTURE(LuaFixture, "Script::createScript fails for a .lua file that doesn't exist")
	{
		CHECK_FALSE(Script::createScript(entity, Res("scripts/missing.lua")).has_value());
		CHECK(countLogged("Script did not exist: scripts/missing.lua") == 1);
	}

	TEST_CASE_FIXTURE(LuaFixture, "A Lua script doesn't run outside Play mode")
	{
		addScript(LIFECYCLE_SCRIPT);

		scene.root()->update();

		CHECK(countLogged("Lifecycle") == 0);
	}

	TEST_CASE_FIXTURE(LuaFixture, "A Lua script's Start runs once before its first Update, which runs every frame in Play mode")
	{
		addScript(LIFECYCLE_SCRIPT);

		play(3);

		CHECK(countLogged("Lifecycle loaded") == 1);
		CHECK(countLogged("Lifecycle started for Tester") == 1);
		CHECK(loggedBefore("Lifecycle loaded", "Lifecycle started"));
		CHECK(loggedBefore("Lifecycle started", "Lifecycle updated 1 time(s)"));
		CHECK(countLogged("Lifecycle updated 3 time(s)") == 1);
		CHECK(countLogged("Lifecycle updated") == 3);
	}

	TEST_CASE_FIXTURE(LuaFixture, "A Lua script's OnDestroy runs once when Play mode stops")
	{
		addScript(LIFECYCLE_SCRIPT);

		play(2);
		scene.shutdown();
		scene.shutdown();

		CHECK(countLogged("Lifecycle destroyed for Tester after 2 update(s)") == 1);
	}

	TEST_CASE_FIXTURE(LuaFixture, "A Lua script's OnDestroy runs when it's removed from its entity in Play mode")
	{
		addScript(LIFECYCLE_SCRIPT);

		play(1);
		REQUIRE(entity->removeScript(Res("scripts/test.lua")));

		CHECK(countLogged("Lifecycle destroyed for Tester after 1 update(s)") == 1);
	}

	TEST_CASE_FIXTURE(LuaFixture, "Restarting Play mode restarts a Lua script, with new state")
	{
		addScript(LIFECYCLE_SCRIPT);

		play(2);
		scene.shutdown();
		play(1);

		CHECK(countLogged("Lifecycle loaded") == 2);
		CHECK(countLogged("Lifecycle started") == 2);
		// The second run counts from 1 again.
		CHECK(countLogged("Lifecycle updated 1 time(s)") == 2);
		CHECK(countLogged("Lifecycle updated") == 3);
	}

	// Regression test: scripts were read when they were added (e.g. when the scene loaded), so changes made to them
	// afterwards weren't used until the scene was reloaded.
	TEST_CASE_FIXTURE(LuaFixture, "A Lua script uses the latest version of its file, each time Play mode starts")
	{
		addScript(R"lua(function Update() Log.info("Version 1") end)lua");
		writeScript("scripts/test.lua", R"lua(function Update() Log.info("Version 2") end)lua");

		play(1);
		CHECK(countLogged("Version 1") == 0);
		CHECK(countLogged("Version 2") == 1);

		// Changes made in Play mode are used when it next starts.
		writeScript("scripts/test.lua", R"lua(function Update() Log.info("Version 3") end)lua");
		play(1);
		CHECK(countLogged("Version 3") == 0);
		scene.shutdown();
		play(1);
		CHECK(countLogged("Version 3") == 1);
	}

	// Regression test: the script was run before the API was bound, so using it outside of a function failed (and
	// then the API wasn't bound at all).
	TEST_CASE_FIXTURE(LuaFixture, "A Lua script can use the API outside of its functions")
	{
		addScript(R"lua(
			local offset = Vec3(1, 2, 3)
			Log.info("Loaded for " .. entity.name)

			function Update()
				entity.transform.translation = entity.transform.translation + offset
			end
		)lua");

		play(2);

		CHECK(countLogged("Loaded for Tester") == 1);
		CHECK(entity->transform().translation == glm::vec3(2, 4, 6));
	}

	// Regression test: errors were ignored, so a script with an error silently didn't update.
	TEST_CASE_FIXTURE(LuaFixture, "A Lua script that raises an error in Update is logged, and stopped until Play mode restarts")
	{
		addScript(R"lua(
			function Update()
				Log.info("Raiser updated")
				error("Raiser failed")
			end

			function OnDestroy()
				Log.info("Raiser destroyed")
			end
		)lua");

		play(3);

		CHECK(countLogged("Raiser updated") == 1);
		CHECK(countLogged("scripts/test.lua raised an error in Update") == 1);
		CHECK(countLogged("scripts/test.lua:4: Raiser failed") == 1);
		CHECK(countLogged("Raiser destroyed") == 1);

		scene.shutdown();
		play(1);

		CHECK(countLogged("Raiser updated") == 2);
		CHECK(countLogged("Raiser failed") == 2);
	}

	TEST_CASE_FIXTURE(LuaFixture, "A Lua script that raises an error in Start is logged, and doesn't update")
	{
		addScript(R"lua(
			function Start() error("Start failed") end
			function Update() Log.info("Updated") end
		)lua");

		play(2);

		CHECK(countLogged("raised an error in Start") == 1);
		CHECK(countLogged("Updated") == 0);
	}

	TEST_CASE_FIXTURE(LuaFixture, "A Lua script with a syntax error is logged once, with its path, and doesn't run")
	{
		addScript("function Update(\n\tLog.info(\"Updated\")\nend\n");

		play(3);

		CHECK(countLogged("scripts/test.lua failed to load") == 1);
		CHECK(countLogged("scripts/test.lua:2:") >= 1);
		CHECK(countLogged("Updated") == 0);
	}

	TEST_CASE_FIXTURE(LuaFixture, "A Lua script added in Play mode starts before its first Update")
	{
		play(1);
		addScript(LIFECYCLE_SCRIPT);
		play(1);

		CHECK(countLogged("Lifecycle started for Tester") == 1);
		CHECK(loggedBefore("Lifecycle started", "Lifecycle updated 1 time(s)"));
	}

	TEST_CASE_FIXTURE(LuaFixture, "A Lua script on an entity disabled when Play mode starts, starts once its entity is enabled")
	{
		addScript(LIFECYCLE_SCRIPT);
		entity->setEnabled(false);

		play(2);
		CHECK(countLogged("Lifecycle") == 0);

		entity->setEnabled(true);
		play(1);
		CHECK(countLogged("Lifecycle started for Tester") == 1);
		CHECK(countLogged("Lifecycle updated 1 time(s)") == 1);
	}

	TEST_CASE_FIXTURE(LuaFixture, "An entity added in Play mode runs its Lua scripts")
	{
		play(1);

		std::unique_ptr<GameEntity> owned = scene.createEntity();
		GameEntity *added = owned.get();
		added->setName("Added");
		writeScript("scripts/test.lua", LIFECYCLE_SCRIPT);
		addScript(added, "scripts/test.lua");
		scene.root()->transform().addChild(std::move(owned));

		play(2);

		CHECK(countLogged("Lifecycle started for Added") == 1);
		CHECK(countLogged("Lifecycle updated 2 time(s)") == 1);
	}

	TEST_CASE_FIXTURE(LuaFixture, "Each entity with the same Lua script runs its own copy of it")
	{
		writeScript("scripts/counter.lua", R"lua(
			local updates = 0
			function Update()
				updates = updates + 1
				Log.info(entity.name .. " updated " .. updates .. " time(s)")
			end
		)lua");
		std::unique_ptr<GameEntity> owned = scene.createEntity();
		GameEntity *other = owned.get();
		other->setName("Other");
		scene.root()->transform().addChild(std::move(owned));
		addScript(entity, "scripts/counter.lua");
		addScript(other, "scripts/counter.lua");

		play(2);

		CHECK(countLogged("Tester updated 2 time(s)") == 1);
		CHECK(countLogged("Other updated 2 time(s)") == 1);
		CHECK(countLogged("already loaded") == 0);
	}

	TEST_CASE_FIXTURE(LuaFixture, "A Lua script can use Lua's standard math, string and table libraries")
	{
		addScript(R"lua(
			function Update()
				local parts = {}
				table.insert(parts, string.format("%d", math.floor(2.5)))
				table.insert(parts, string.upper("ok"))
				Log.info("Libraries: " .. table.concat(parts, ","))
			end
		)lua");

		play(1);

		CHECK(countLogged("Libraries: 2,OK") == 1);
	}
}


TEST_SUITE("Lua API")
{
	TEST_CASE_FIXTURE(LuaFixture, "Vec3 can be constructed, and used with operators")
	{
		addScript(R"lua(
			function Update()
				local a = Vec3(1, 2, 3)
				local b = Vec3()
				Log.info("Zero: " .. tostring(b))
				Log.info("Sum: " .. tostring(a + Vec3(1, 1, 1)))
				Log.info("Difference: " .. tostring(a - Vec3(1, 1, 1)))
				Log.info("Product: " .. tostring(a * 2))
				Log.info("Quotient: " .. tostring(a / 2))
				Log.info("Negation: " .. tostring(-a))
				Log.info("Equal: " .. tostring(a == Vec3(1, 2, 3)) .. ", " .. tostring(a == b))
				Log.info("Components: " .. a.x .. ", " .. a.y .. ", " .. a.z)
			end
		)lua");

		play(1);

		CHECK(countLogged("Zero: Vec3(0, 0, 0)") == 1);
		CHECK(countLogged("Sum: Vec3(2, 3, 4)") == 1);
		CHECK(countLogged("Difference: Vec3(0, 1, 2)") == 1);
		CHECK(countLogged("Product: Vec3(2, 4, 6)") == 1);
		CHECK(countLogged("Quotient: Vec3(0.5, 1, 1.5)") == 1);
		CHECK(countLogged("Negation: Vec3(-1, -2, -3)") == 1);
		CHECK(countLogged("Equal: true, false") == 1);
		CHECK(countLogged("Components: 1.0, 2.0, 3.0") == 1);
	}

	TEST_CASE_FIXTURE(LuaFixture, "A Lua script can use its entity's name, transform and key input")
	{
		std::unique_ptr<GameEntity> owned = scene.createEntity();
		owned->setName("Child");
		entity->transform().addChild(std::move(owned));

		addScript(R"lua(
			function Update()
				entity.name = "Renamed"
				entity.transform.translation = Vec3(1, 2, 3)
				entity.transform.scale = Vec3(2, 2, 2)
				entity.transform.rotation = Vec3(0, 0.5, 0)
				Log.info("Rotation y: " .. string.format("%.2f", entity.transform.rotation.y))
				Log.info("Child by index: " .. entity.transform:get_child(0).name)
				Log.info("Child by name: " .. entity.transform:get_child("Child").name)
				Log.info("Missing child: " .. tostring(entity.transform:get_child("Missing")))
				Log.info("W is " .. (entity.key_input:get_key_state(KeyCode.W) == KeyState.NotPressed and "not pressed" or "pressed"))
			end
		)lua");

		play(1);

		CHECK(entity->name() == "Renamed");
		CHECK(entity->transform().translation == glm::vec3(1, 2, 3));
		CHECK(entity->transform().scale == glm::vec3(2, 2, 2));
		CHECK(countLogged("Rotation y: 0.50") == 1);
		CHECK(countLogged("Child by index: Child") == 1);
		CHECK(countLogged("Child by name: Child") == 1);
		CHECK(countLogged("Missing child: nil") == 1);
		CHECK(countLogged("W is not pressed") == 1);
	}

	TEST_CASE_FIXTURE(LuaFixture, "A Lua script can get the current scene, and its camera")
	{
		addScript(R"lua(
			function Update()
				Log.info("Has scene: " .. tostring(Scene.current ~= nil))
				Log.info("Camera: " .. tostring(Scene.current.active_camera))
			end
		)lua");

		play(1);

		CHECK(countLogged("Has scene: true") == 1);
		CHECK(countLogged("Camera: nil") == 1);
	}

	TEST_CASE_FIXTURE(LuaFixture, "A Lua script can get the frame's delta time, and the time since Play mode started")
	{
		addScript(R"lua(
			function Update()
				Log.info(string.format("Time: %.3f, %.3f", Time.delta, Time.since_play_started))
			end
		)lua");

		Time::beginFrame();
		play(1);
		CHECK(countLogged(std::format("Time: {:.3f}, 0.000", Time::getFrameDelta())) == 1);

		std::this_thread::sleep_for(std::chrono::milliseconds(50));
		Time::beginFrame();
		play(1);
		CHECK(Time::getFrameDelta() >= 0.05f);
		CHECK(countLogged(std::format("Time: {:.3f}, {:.3f}", Time::getFrameDelta(), Time::getTimeSincePlayStarted())) == 1);
	}
}
