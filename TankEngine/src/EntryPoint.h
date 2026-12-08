#pragma once


extern std::unique_ptr<Tank::Application> Tank::createApplication(const std::vector<std::string> &args);


int main(int argc, char **argv)
{
	int exitCode = 0;

	// Memory scope encapsulation
	// *For memory debugging.
	{
		// Initialise logger
		Tank::Log::init();
		TE_CORE_INFO("Initialised Log.");

		// argv[0] is the program's name (if argc > 0).
		std::vector<std::string> args;
		for (int i = 1; i < argc; i++) args.emplace_back(argv[i]);

		std::unique_ptr<Tank::Application> app = Tank::createApplication(args);
		app->run();
		exitCode = app->getExitCode();

		spdlog::shutdown();
	}

	return exitCode;
}
