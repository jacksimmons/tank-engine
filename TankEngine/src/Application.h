#pragma once
#include <imgui/imgui.h>


struct ImGuiSettings
{
	ImGuiConfigFlags configFlags;
	ImGuiWindowFlags mainWinFlags;
};
struct GLFWwindow;


namespace Tank
{
	class KeyInput;


	class TANK_API Application
	{
	private:
		ImGuiContext *m_context;
		int m_exitCode = 0;
	protected:
		bool m_gui;
		glm::ivec2 m_windowSize;
		GLFWwindow *m_window;
		ImGuiSettings m_settings;

	private:
		void initGLFW();
		void initGLAD();
		void initImGui();
	protected:
		void beginImGui(const ImGuiIO &io);
		void endImGui();
		virtual void start() {};
		virtual void uiStep() {};
		virtual void step() {};

		Application(
			bool gui = false,
			ImGuiSettings settings = {
				0,
				0
			}
		);
	public:
		virtual ~Application();

		void run();
		/// @brief Closes the application once the current frame ends.
		/// @param exitCode The process's exit code (see `getExitCode`).
		void close(int exitCode = 0);
		/// @brief The code the process should exit with, as set by `close` (0 if it hasn't been called).
		int getExitCode() const { return m_exitCode; }

		const glm::ivec2 &getWindowSize() { return m_windowSize; }
		GLFWwindow *const getWindow() { return m_window; }
		ImGuiContext *const getContext() { return m_context; }
	};


	/// @brief Creates the application that `main` runs.
	/// Each client (e.g. the editor or player) defines this.
	/// @param args The command-line arguments, excluding the program's name.
	std::unique_ptr<Tank::Application> createApplication(const std::vector<std::string> &args);
}
