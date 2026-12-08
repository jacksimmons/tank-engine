#include <thread>
#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <imgui/imgui_internal.h>
#include <imgui/backends/imgui_impl_glfw.h>
#include <imgui/backends/imgui_impl_opengl3.h>
#include <Scene/Scene.h>
#include <Events/EventManager.h>
#include <Events/EventID.h>
#include "Application.h"
#include "KeyInput.h"
#include "Log.h"
#include "Static/Time.h"


// Enable debug output
static void GLAPIENTRY msgCallback(GLenum source,
	GLenum type, GLenum id, GLenum severity, GLsizei length, const GLchar* message,
	const void* userParam)
{
	const std::string msg = std::format("GL CALLBACK: {} type = {:#x}, id = {}, severity = {:#x}, message = {}",
		type == GL_DEBUG_TYPE_ERROR ? "**GL ERROR** " : "",
		type, id, severity, message);

	switch (severity)
	{
	case GL_DEBUG_SEVERITY_HIGH:
		TE_CORE_ERROR(msg);
		break;
	case GL_DEBUG_SEVERITY_MEDIUM:
	case GL_DEBUG_SEVERITY_LOW:
		TE_CORE_WARN(msg);
		break;
	default:
		TE_CORE_INFO(msg);
		break;
	}
}


static void windowSizeChangeCallback(GLFWwindow *win, int width, int height)
{
	glViewport(0, 0, width, height);
}


namespace Tank
{
	Application::Application(bool gui, ImGuiSettings settings)
		: m_gui(gui)
	{
		TE_CORE_INFO("Application > Constructor");
		TE_CORE_INFO(std::format("CWD: {}", fs::current_path().string()));

		// Init events
		EventManager::addEvent(TANK_EVENT_ENTITY_ADOPTED, new Event<GameEntity*>());
		EventManager::addEvent(TANK_EVENT_ENTITY_DISOWNED, new Event<GameEntity *>());

		m_windowSize = glm::ivec2(800, 600);
		m_settings.configFlags = settings.configFlags;
		m_settings.mainWinFlags = ImGuiWindowFlags_NoResize | settings.mainWinFlags;

		initGLFW();
		initGLAD();
		if (m_gui)
		{
			initImGui();
			m_context = ImGui::GetCurrentContext();
		}
	}


	Application::~Application()
	{
		if (m_gui)
		{
			ImGui_ImplOpenGL3_Shutdown();
			ImGui_ImplGlfw_Shutdown();
			ImGui::DestroyContext();
		}
		glfwDestroyWindow(m_window);
		glfwTerminate();
	}


	void Application::initGLFW()
	{
		// Check GLFW initialises properly
		if (!glfwInit())
		{
			TE_CORE_FATAL("GLFW failed to initialise.");
			glfwTerminate();
		}

		// Set GL version hint.
		// @WARN: 4.2 causes crash with glGetString(GL_VENDOR) below.
		const int GL_MAJOR = 4;
		const int GL_MINOR = 3;
		glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, GL_MAJOR);
		glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, GL_MINOR);
		glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
		glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
#ifdef _DEBUG
		// Report GL errors more thoroughly
		glfwWindowHint(GLFW_OPENGL_DEBUG_CONTEXT, GL_TRUE);
#endif

		// Create window, set current context
		m_window = glfwCreateWindow(m_windowSize.x, m_windowSize.y, (char *)"TankEngine", nullptr, nullptr);
		if (m_window == nullptr)
		{
			TE_CORE_FATAL(std::format("GLFW failed to create window. Does your machine support OpenGL version {}.{}?", GL_MAJOR, GL_MINOR));
			glfwTerminate();
			return;
		}
		glfwMakeContextCurrent(m_window);

		// Enable vsync. Otherwise the frame rate is uncapped (driver-dependent)
		glfwSwapInterval(1);

		// Initialise callbacks
		glfwSetFramebufferSizeCallback(m_window, windowSizeChangeCallback);
		glfwSetKeyCallback(m_window, KeyInput::callback);
	}


	void Application::initGLAD()
	{
		// Initialise GLAD
		if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress))
		{
			TE_CORE_FATAL("GLAD failed to initialise.");
			return;
		}

		// Create viewport
		glViewport(0, 0, m_windowSize.x, m_windowSize.y);
		glClearColor(0.2f, 0.3f, 0.3f, 1.0f);

		glEnable(GL_DEPTH_TEST);
		glEnable(GL_STENCIL_TEST);
		glStencilFunc(GL_NOTEQUAL, 1, 0xFF);
		glStencilOp(GL_KEEP, GL_KEEP, GL_REPLACE);

		// Enable debug output
		glEnable(GL_DEBUG_OUTPUT);
		glEnable(GL_DEBUG_OUTPUT_SYNCHRONOUS);
		glDebugMessageCallback(msgCallback, nullptr);
		// Notifications (e.g. buffer memory placement info) are frequent and not useful.
		glDebugMessageControl(GL_DONT_CARE, GL_DONT_CARE, GL_DEBUG_SEVERITY_NOTIFICATION, 0, nullptr, GL_FALSE);
	}


	void Application::initImGui()
	{
		// Initialise ImGui
		IMGUI_CHECKVERSION();
		ImGui::CreateContext();
		ImGuiIO &io = ImGui::GetIO();
		io.ConfigFlags = m_settings.configFlags;

		ImGui_ImplGlfw_InitForOpenGL(m_window, true);
		ImGui_ImplOpenGL3_Init("#version 330 core");
		ImGui::StyleColorsDark();
	}


	void Application::beginImGui(const ImGuiIO &io)
	{
		// Draw UI
		ImGui_ImplOpenGL3_NewFrame();
		ImGui_ImplGlfw_NewFrame();
		ImGui::NewFrame();

		ImGui::SetNextWindowPos(ImVec2(0, 20));
		ImGui::SetNextWindowSize(io.DisplaySize);

		ImGui::Begin("##Main", nullptr, m_settings.mainWinFlags);

		// The main window is the Client's background, so keep it behind all other windows.
		// This is necessary to stop ImGui putting NoBringToFrontOnFocus windows behind this one.
		ImGui::BringWindowToDisplayBack(ImGui::GetCurrentWindow());
	}


	void Application::endImGui()
	{
		ImGui::End();
		ImGui::Render();
		ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
	}


	void Application::close(int exitCode)
	{
		m_exitCode = exitCode;
		glfwSetWindowShouldClose(m_window, GLFW_TRUE);
	}


	void Application::run()
	{
		auto frameStart = std::clock();
		auto frameEnd = std::clock();
		float lastFrameDelta = 0;

		start();

		// =-=-=-= MAINLOOP =-=-=-=
		while (!glfwWindowShouldClose(m_window))
		{
			frameStart = std::clock();

			glfwPollEvents();

			step();
			
			if (m_gui)
			{
				beginImGui(ImGui::GetIO());
				uiStep();
				endImGui();
			}

			// Double buffering
			glfwSwapBuffers(m_window);

			frameEnd = std::clock();
			Time::setFrameDelta(frameStart, frameEnd);
		}
	}
}
