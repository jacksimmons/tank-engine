#include <doctest/doctest.h>
#include <fstream>
#include <GLFW/glfw3.h>
#include <sstream>
#include <spdlog/sinks/ostream_sink.h>
#include <Log.h>
#include <KeyInput.h>
#include <Components/Transform.h>
#include <Scene/Scene.h>
#include <Scene/GameEntity.h>
#include <Scripting/Script.h>
#include <Scripting/CSharpScript.h>
#include <Static/Time.h>
#include <thread>


// Requires .NET SDK 10
namespace
{
	using namespace Tank;


	void writeIfChanged(const fs::path &path, const std::string &contents)
	{
		{
			std::ifstream existing(path, std::ios::binary);
			std::stringstream current;
			current << existing.rdbuf();
			// No change; exit early.
			if (existing && current.str() == contents) return;
		}

		std::ofstream(path, std::ios::binary | std::ios::trunc) << contents;
	}


	/// @brief A project in %TEMP%, containing the test scripts (copied from TankTests/scripts).
	/// It's kept between runs, so that unchanged scripts don't need building again (which takes a few seconds).
	const fs::path &testProject()
	{
		// Evaluate `project` only once, then store it in static memory
		static const fs::path project = []
		{
			fs::path tempDir = fs::temp_directory_path() / "TankTests-CSharpProject";
			fs::path tempDirScripts = tempDir / "assets" / "scripts";
			fs::create_directories(tempDirScripts);

			for (const auto &entry : fs::directory_iterator(TANK_TESTS_SCRIPTSDIR))
			{
				if (entry.path().extension() != ".cs") continue;

				std::ifstream source(entry.path(), std::ios::binary);
				std::stringstream contents;
				contents << source.rdbuf();
				writeIfChanged(tempDirScripts / entry.path().filename(), contents.str());
			}

			return tempDir;
		}();
		return project;
	}


	/// @brief An entity in a scene, with the test project as the working directory (as in the editor),
	/// and the engine's log captured.
	struct CSharpFixture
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

		CSharpFixture()
		{
			fs::current_path(testProject());

			// Redirect loggers to the `log` sink, which we can search in the tests.
			// Also set log level to trace.
			auto sink = std::make_shared<spdlog::sinks::ostream_sink_mt>(log);
			sink->set_pattern("%v");
			for (const auto &logger : { Log::getCoreLogger(), Log::getClientLogger() })
			{
				savedLoggers.push_back({ logger, logger->sinks(), logger->level() });
				logger->sinks() = { sink };
				logger->set_level(spdlog::level::trace);
			}

			std::unique_ptr<GameEntity> child = scene.createEntity();
			entity = child.get();
			scene.root()->transform().addChild(std::move(child));
			scene.root()->preupdate(); // Complete the adoption
		}

		~CSharpFixture()
		{
			// Stop Play mode, which unloads the C# scripts
			scene.shutdown();

			// Reset loggers back to their original sinks and levels
			for (const auto &saved : savedLoggers)
			{
				saved.logger->sinks() = saved.sinks;
				saved.logger->set_level(saved.level);
			}
			fs::current_path(previousDir);
		}

		void addScript(const std::string &path)
		{
			auto script = Script::createScript(entity, Res(path));
			REQUIRE(script.has_value());
			entity->addScript(std::move(script.value()));
		}

		/// @brief Creates an entity named `name` with the script at `scriptPath`,
		/// to be added to `parent` (at `index`, if given).
		/// It's added at the start of `parent`'s next update (or preupdate).
		GameEntity *addChild(GameEntity *parent, const std::string &name, const std::string &scriptPath,
			std::optional<size_t> index = std::nullopt)
		{
			std::unique_ptr<GameEntity> ownedChild = scene.createEntity();
			GameEntity *child = ownedChild.get();
			child->setName(name);

			auto script = Script::createScript(child, Res(scriptPath));
			REQUIRE(script.has_value());
			child->addScript(std::move(script.value()));

			parent->transform().addChild(std::move(ownedChild), index);
			return child;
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
}


TEST_SUITE("CSharpScript")
{
	TEST_CASE_FIXTURE(CSharpFixture, "Script::createScript creates a C# script for a .cs file, of the class named after the file")
	{
		auto script = Script::createScript(entity, Res("scripts/Counter.cs"));

		REQUIRE(script.has_value());
		auto *csharp = dynamic_cast<CSharpScript *>(script.value().get());
		REQUIRE(csharp != nullptr);
		CHECK(csharp->getClassName() == "Counter");
	}

	TEST_CASE_FIXTURE(CSharpFixture, "Script::createScript fails for a .cs file that doesn't exist")
	{
		CHECK_FALSE(Script::createScript(entity, Res("scripts/Missing.cs")).has_value());
		CHECK(countLogged("Script did not exist: scripts/Missing.cs") == 1);
	}

	TEST_CASE_FIXTURE(CSharpFixture, "A C# script doesn't run outside Play mode")
	{
		addScript("scripts/Counter.cs");

		scene.root()->update();

		CHECK(countLogged("Counter updated") == 0);
	}

	TEST_CASE_FIXTURE(CSharpFixture, "A C# script's Update runs every frame in Play mode, and can log")
	{
		addScript("scripts/Counter.cs");

		play(3);

		// Check first and last counter logs, and check number of "Counter updated" logs.
		CHECK(countLogged("Counter updated 1 time(s)") == 1);
		CHECK(countLogged("Counter updated 3 time(s)") == 1);
		CHECK(countLogged("Counter updated") == 3);
	}

	TEST_CASE_FIXTURE(CSharpFixture, "Restarting Play mode creates a new script object")
	{
		addScript("scripts/Counter.cs");

		play(2);
		scene.shutdown();
		play(1);

		// Second play creates a new counter, and so "1 time(s)" is logged a second time.
		CHECK(countLogged("Counter updated 1 time(s)") == 2);
		// One "Counter updated" log is written - "2 time(s)", in the first Play run.
		CHECK(countLogged("Counter updated") == 3);
	}

	TEST_CASE_FIXTURE(CSharpFixture, "A C# script that throws in Update is logged, and stopped until Play mode restarts")
	{
		addScript("scripts/Thrower.cs");

		play(3);

		// At the end of the first frame, Thrower throws.
		// As a result, Thrower should be terminated after the first frame; and so only logs once for the Log log, and
		// once for the Exception log.
		CHECK(countLogged("Thrower updated") == 1);
		CHECK(countLogged("InvalidOperationException: Thrower failed") == 1);

		scene.shutdown();
		play(1);

		// Restarting Play Mode will allow a new Thrower to log and throw once more.
		CHECK(countLogged("Thrower updated") == 2);
		CHECK(countLogged("InvalidOperationException: Thrower failed") == 2);
	}

	TEST_CASE_FIXTURE(CSharpFixture, "A C# script whose class isn't named after its file logs an error once")
	{
		addScript("scripts/Misnamed.cs");

		play(3);

		CHECK(countLogged("no class named Misnamed") == 1);
	}

	TEST_CASE_FIXTURE(CSharpFixture, "A C# script can get its entity, in its constructor and Update")
	{
		entity->setName("Tester");
		addScript("scripts/Namer.cs");

		play(1);

		CHECK(countLogged("Constructed for Tester") == 1);
		CHECK(countLogged("Updated Tester") == 1);
	}

	TEST_CASE_FIXTURE(CSharpFixture, "A C# script can read and change its entity's name, visibility and transform")
	{
		entity->transform().translation = { 10.0f, 0.0f, 0.0f };
		addScript("scripts/Mover.cs");

		play(2);

		const TransformComponent &transform = entity->transform();
		// Mover adds (1, 2, 3) * (2 frames) to (10, 0, 0), giving (12, 4, 6) at the end.
		CHECK(transform.translation == glm::vec3(12.0f, 4.0f, 6.0f));
		// Mover sets scale to this value.
		CHECK(transform.scale == glm::vec3(2.0f, 3.0f, 4.0f));
		// Mover sets rotation to pi/2 about y axis. (0, sqrt(0.5), 0, sqrt(0.5)) is the quaternion equivalent of this.
		CHECK(transform.rotation.x == doctest::Approx(0.0f));
		CHECK(transform.rotation.y == doctest::Approx(std::sqrt(0.5f)));
		CHECK(transform.rotation.z == doctest::Approx(0.0f));
		CHECK(transform.rotation.w == doctest::Approx(std::sqrt(0.5f)));
		CHECK(entity->name() == "Moved");
		CHECK_FALSE(entity->isVisible());
	}

	TEST_CASE_FIXTURE(CSharpFixture, "A C# script can use its entity's hierarchy, and destroy entities")
	{
		{
			std::unique_ptr<GameEntity> child = scene.createEntity();
			child->setName("Child");
			entity->transform().addChild(std::move(child));
			entity->preupdate(); // Complete the adoption
		}
		addScript("scripts/Family.cs");

		play(1);

		// Precisely check the log
		CHECK(countLogged("Parent: Scene, children: 1, first: Child, by index: True, child's parent: True, missing: True") == 1);
		// Destroying is deferred to the next frame (and destroying twice does nothing)
		CHECK(countLogged("Destroyed child exists this frame: True") == 1);
		CHECK(entity->transform().getChildCount() == 1);

		play(1);

		// Destroy has now run successfully, reducing child count by 1
		CHECK(entity->transform().getChildCount() == 0);
		CHECK(countLogged("Destroyed child exists next frame: False, children: 0") == 1);
		// Using the destroyed child threw an exception
		CHECK(countLogged("has been destroyed, it can no longer be used") == 1);
	}

	TEST_CASE_FIXTURE(CSharpFixture, "A C# script can read its entity's key input")
	{
		addScript("scripts/Keys.cs");

		play(1);
		CHECK(countLogged("W is NotPressed, down: False") == 1);
		KeyInput::callback(nullptr, GLFW_KEY_W, 0, GLFW_PRESS, 0);
		play(2);
		CHECK(countLogged("W is Pressed, down: True") == 1);
		CHECK(countLogged("W is Held, down: True") == 1);
		KeyInput::callback(nullptr, GLFW_KEY_W, 0, GLFW_RELEASE, 0);
		play(1);
		CHECK(countLogged("W is Released, down: False") == 1);

		// Ensure the total number of the earlier logs is unchanged after all frames finish.
		CHECK(countLogged("W is NotPressed, down: False") == 1);
		CHECK(countLogged("W is Pressed, down: True") == 1);
		CHECK(countLogged("W is Held, down: True") == 1);
	}

	TEST_CASE_FIXTURE(CSharpFixture, "Using an entity from another thread throws, rather than using the engine from it")
	{
		addScript("scripts/Threaded.cs");

		play(1);

		CHECK(countLogged("The engine can only be used from its main thread") == 1);
	}

	TEST_CASE_FIXTURE(CSharpFixture, "A C# script can't be created with new")
	{
		addScript("scripts/Creator.cs");

		play(1);

		CHECK(countLogged("They can't be created with new.") == 1);
	}

	TEST_CASE_FIXTURE(CSharpFixture, "A C# script's Start runs once, after its constructor and before its first Update")
	{
		entity->setName("Tester");
		addScript("scripts/Lifecycle.cs");

		play(3);

		// Constructor (1 time) -> Start (1 time) -> Update (3 times, since 3 frames)
		CHECK(countLogged("Lifecycle started for Tester") == 1);
		CHECK(loggedBefore("Lifecycle constructed", "Lifecycle started for Tester"));
		CHECK(loggedBefore("Lifecycle started for Tester", "Lifecycle updated 1 time(s)"));
		CHECK(countLogged("Lifecycle updated") == 3);
	}

	TEST_CASE_FIXTURE(CSharpFixture, "Restarting Play mode starts a new C# script object")
	{
		entity->setName("Tester");
		addScript("scripts/Lifecycle.cs");

		play(1);
		scene.shutdown();
		play(1);

		// Start was called twice
		CHECK(countLogged("Lifecycle started for Tester") == 2);
		// The second object starts counting its updates from 1 again.
		CHECK(countLogged("Lifecycle updated 1 time(s)") == 2);
	}

	TEST_CASE_FIXTURE(CSharpFixture, "A C# script that throws in Start is logged, and doesn't update until Play Mode restarts")
	{
		addScript("scripts/StartThrower.cs");

		play(3);

		CHECK(countLogged("InvalidOperationException: StartThrower failed to start") == 1);
		CHECK(countLogged("StartThrower updated") == 0);

		scene.shutdown();
		play(1);

		// The new object is updated (Play Mode restarted), and throws in Start again.
		CHECK(countLogged("InvalidOperationException: StartThrower failed to start") == 2);
		CHECK(countLogged("StartThrower updated") == 0);
	}

	TEST_CASE_FIXTURE(CSharpFixture, "A C# script's OnDestroy runs once when Play mode stops, and can reference its entity")
	{
		entity->setName("Tester");
		addScript("scripts/Lifecycle.cs");

		play(2);
		CHECK(countLogged("Lifecycle destroyed") == 0);

		// Scene shutdown (stopping Play Mode) triggers `OnDestroy`.
		scene.shutdown();
		CHECK(countLogged("Lifecycle destroyed for Tester after 2 update(s)") == 1);

		// Attempting a second shutdown doesn't destroy it again.
		scene.shutdown();
		CHECK(countLogged("Lifecycle destroyed") == 1);
	}

	TEST_CASE_FIXTURE(CSharpFixture, "A C# script's OnDestroy runs when its entity is destroyed in Play mode, and can reference its entity")
	{
		entity->setName("Tester");
		addScript("scripts/Lifecycle.cs");

		play(1);
		entity->destroy();
		// The entity is destroyed at the start of the next frame.
		play(1);
		entity = nullptr;

		CHECK(countLogged("Lifecycle destroyed for Tester after 1 update(s)") == 1);
		CHECK(countLogged("OnDestroy threw an exception") == 0);
	}

	TEST_CASE_FIXTURE(CSharpFixture, "A C# script's OnDestroy runs when it's removed from its entity in Play mode")
	{
		entity->setName("Tester");
		addScript("scripts/Lifecycle.cs");

		play(1);
		CHECK(entity->removeScript(Res("scripts/Lifecycle.cs")));

		CHECK(countLogged("Lifecycle destroyed for Tester after 1 update(s)") == 1);
	}

	TEST_CASE_FIXTURE(CSharpFixture, "A C# script's OnDestroy runs when Play mode stops, even if its entity was disabled in Play mode")
	{
		entity->setName("Tester");
		addScript("scripts/Lifecycle.cs");

		play(1);
		entity->setEnabled(false);
		scene.shutdown();

		CHECK(countLogged("Lifecycle destroyed for Tester after 1 update(s)") == 1);
	}

	TEST_CASE_FIXTURE(CSharpFixture, "A C# script added in Play mode runs Start before its first Update")
	{
		entity->setName("Tester");

		play(1);
		addScript("scripts/Lifecycle.cs");
		play(2);

		CHECK(countLogged("Lifecycle started for Tester") == 1);
		CHECK(loggedBefore("Lifecycle started for Tester", "Lifecycle updated 1 time(s)"));
		CHECK(countLogged("Lifecycle updated") == 2);
	}

	TEST_CASE_FIXTURE(CSharpFixture, "A C# script on an entity disabled when Play mode starts, runs Start once its entity is enabled")
	{
		entity->setName("Tester");
		addScript("scripts/Lifecycle.cs");
		entity->setEnabled(false);

		play(1);
		CHECK(countLogged("Lifecycle constructed") == 0);

		entity->setEnabled(true);
		CHECK(countLogged("Lifecycle started for Tester") == 1);

		// Re-enabling it doesn't start it again.
		entity->setEnabled(false);
		entity->setEnabled(true);
		play(1);
		CHECK(countLogged("Lifecycle started") == 1);
		CHECK(countLogged("Lifecycle updated 1 time(s)") == 1);

		scene.shutdown();
		CHECK(countLogged("Lifecycle destroyed for Tester after 1 update(s)") == 1);
	}

	TEST_CASE_FIXTURE(CSharpFixture, "Enabling an entity which was disabled when Play mode started, starts the C# scripts of its children")
	{
		addChild(entity, "Child", "scripts/Lifecycle.cs");
		entity->preupdate(); // Complete the adoption
		entity->setEnabled(false);

		play(1);
		CHECK(countLogged("Lifecycle started") == 0);

		entity->setEnabled(true);
		CHECK(countLogged("Lifecycle started for Child") == 1);
	}

	TEST_CASE_FIXTURE(CSharpFixture, "Enabling an entity, which was disabled when Play mode started, outside Play mode doesn't start its C# scripts")
	{
		addScript("scripts/Lifecycle.cs");

		entity->setEnabled(false);
		entity->setEnabled(true);

		CHECK(countLogged("Lifecycle constructed") == 0);
	}

	TEST_CASE_FIXTURE(CSharpFixture, "Enabling an entity which has been destroyed, doesn't restart its C# scripts")
	{
		entity->setName("Tester");
		addScript("scripts/Lifecycle.cs");

		// Runs `Start`
		play(1);
		entity->destroy();
		entity->setEnabled(true);
		play(1);
		entity = nullptr;

		// Only ran `Start` and `Update` once, during `play(1)`. destroy() then setEnabled(true) didn't restart it.
		CHECK(countLogged("Lifecycle started") == 1);
		CHECK(countLogged("Lifecycle destroyed") == 1);
	}

	TEST_CASE_FIXTURE(CSharpFixture, "A C# script that destroys its own entity stops the entity's other scripts")
	{
		entity->setName("Tester");
		// SelfDestroyer comes first, so Lifecycle would update after it in the same frame.
		addScript("scripts/SelfDestroyer.cs");
		addScript("scripts/Lifecycle.cs");

		play(2);
		entity = nullptr;

		// Lifecycle is destroyed (once) when SelfDestroyer destroys the entity, before it updates,
		// and isn't recreated afterwards.
		CHECK(countLogged("Lifecycle destroyed for Tester after 0 update(s)") == 1);
		CHECK(countLogged("Lifecycle destroyed") == 1);
		CHECK(countLogged("Lifecycle started") == 1);
		CHECK(countLogged("Lifecycle updated") == 0);
		CHECK(scene.root()->transform().getChildCount() == 0);
	}

	TEST_CASE_FIXTURE(CSharpFixture, "A C# script that destroys its own entity in Start stops the entity's other scripts and children starting")
	{
		addScript("scripts/StartDestroyer.cs");
		addScript("scripts/Lifecycle.cs");
		addChild(entity, "Child", "scripts/Lifecycle.cs");
		entity->preupdate(); // Complete the adoption

		play(2);
		entity = nullptr;

		// Neither Lifecycle was created, so neither has an OnDestroy to run.
		CHECK(countLogged("Lifecycle constructed") == 0);
		CHECK(countLogged("Lifecycle destroyed") == 0);
		CHECK(scene.root()->transform().getChildCount() == 0);
	}

	TEST_CASE_FIXTURE(CSharpFixture, "A C# script that destroys its parent in Start stops its later siblings starting")
	{
		SUBCASE("When Play mode starts")
		{
			addChild(entity, "First", "scripts/ParentDestroyer.cs");
			addChild(entity, "Second", "scripts/Lifecycle.cs");
			entity->preupdate(); // Complete the adoption
			play(1);
		}
		SUBCASE("When they're added in Play mode")
		{
			play(1);
			addChild(entity, "First", "scripts/ParentDestroyer.cs");
			addChild(entity, "Second", "scripts/Lifecycle.cs");
			// In Play mode - no need to complete adoption manually
			play(1);
		}

		// The parent is removed in the frame after it's destroyed.
		play(1);
		entity = nullptr;

		// The later sibling (Lifecycle) never gets constructed in either case.
		CHECK(countLogged("Lifecycle constructed") == 0);
		CHECK(scene.root()->transform().getChildCount() == 0);
	}

	TEST_CASE_FIXTURE(CSharpFixture, "An entity added in Play mode starts its C# scripts, which update, and are destroyed when Play mode stops")
	{
		play(1);
		addChild(entity, "Child", "scripts/Lifecycle.cs");
		play(2);

		CHECK(countLogged("Lifecycle started for Child") == 1);
		CHECK(loggedBefore("Lifecycle started for Child", "Lifecycle updated 1 time(s)"));
		CHECK(countLogged("Lifecycle updated") == 2);

		scene.shutdown();
		CHECK(countLogged("Lifecycle destroyed for Child after 2 update(s)") == 1);
	}

	TEST_CASE_FIXTURE(CSharpFixture, "An entity added as a child in Play mode starts its C# scripts, and is renamed if a sibling has its name")
	{
		entity->setName("Tester");

		SUBCASE("With no index provided")
		{
			play(1);
			addChild(scene.root(), "Tester", "scripts/Lifecycle.cs");
			play(1);
			CHECK(entity->transform().getSiblingIndex() == 0);
		}
		SUBCASE("With a provided index != parent.getChildCount")
		{
			play(1);
			addChild(scene.root(), "Tester", "scripts/Lifecycle.cs", 0);
			play(1);
			CHECK(entity->transform().getSiblingIndex() == 1);
		}

		// The inserted entity is renamed (before it starts), because the name is already taken by a sibling.
		CHECK(countLogged("Lifecycle started for Tester (0)") == 1);
		CHECK(countLogged("Lifecycle started") == 1);
		CHECK(countLogged("Lifecycle updated 1 time(s)") == 1);
		CHECK(entity->name() == "Tester");
	}

	TEST_CASE_FIXTURE(CSharpFixture, "A C# script that throws in OnDestroy is logged, and is still destroyed")
	{
		addScript("scripts/DestroyThrower.cs");

		play(1);
		scene.shutdown();

		CHECK(countLogged("InvalidOperationException: DestroyThrower failed to destroy") == 1);

		// Restarting creates a new object, which updates as normal.
		play(1);
		CHECK(countLogged("DestroyThrower updated") == 2);
	}

	TEST_CASE_FIXTURE(CSharpFixture, "A C# script can get the frame's delta time, and the time since Play mode started")
	{
		addScript("scripts/Timer.cs");

		Time::beginFrame();
		play(1);
		CHECK(countLogged(std::format("Timer: {:.3f}, 0.000", Time::getFrameDelta())) == 1);

		std::this_thread::sleep_for(std::chrono::milliseconds(50));
		Time::beginFrame();
		play(1);
		CHECK(Time::getFrameDelta() >= 0.05f);
		CHECK(countLogged(std::format("Timer: {:.3f}, {:.3f}", Time::getFrameDelta(), Time::getTimeSincePlayStarted())) == 1);
	}
}
