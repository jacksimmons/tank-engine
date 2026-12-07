#define DOCTEST_CONFIG_IMPLEMENT
#include <doctest/doctest.h>
#include <Log.h>
#include <Events/EventManager.h>
#include <Events/EventID.h>
#include <Scene/GameEntity.h>


// Sets up the engine state that tests rely on, which is usually done by Application.
static void setupEngine()
{
	Tank::Log::init();
	// Only show problems, rather than every trace-level message.
	Tank::Log::getCoreLogger()->set_level(spdlog::level::warn);
	Tank::Log::getClientLogger()->set_level(spdlog::level::warn);

	// Entity adoption/disowning invokes these, and logs an error if they are not registered.
	Tank::EventManager::addEvent(Tank::TANK_EVENT_ENTITY_ADOPTED, new Tank::Event<Tank::GameEntity *>());
	Tank::EventManager::addEvent(Tank::TANK_EVENT_ENTITY_DISOWNED, new Tank::Event<Tank::GameEntity *>());
}


int main(int argc, char **argv)
{
	setupEngine();

	doctest::Context context;
	context.applyCommandLine(argc, argv);
	return context.run();
}
