#pragma once
#include "Window.h"
#include "Framebuffer.h"
#include "Gizmos/IconGizmo.h"
#include "Gizmos/TranslateGizmo.h"


namespace Tank
{
	class SceneCamera;
	class KeyInput;
}
namespace Tank::Editor
{
	class EditorApp;


	/// <summary>
	/// Displays a Scene in a window. Draws a Play button, that when pressed,
	/// calls 'startup' on all Nodes. Is exempt from EditorNode properties.
	/// </summary>
	class SceneView final : public Window
	{
		friend class ProjectMenuBar_;
		friend class EditorApp;

	private:
		EditorApp &m_editor;
		/// <summary>
		/// The viewport size when rendering normally.
		/// </summary>
		int m_sceneW, m_sceneH;
		bool m_isFocussed;
		/// @brief Whether handleKeyInput moved or rotated the camera this frame.
		bool m_isCameraMoving = false;
		bool m_isInPlayMode;
		bool m_isPlayer;
		unsigned m_polygonMode;
		unsigned m_cullFaceMode;
		unsigned m_frontFaceMode;
		unsigned m_depthFuncComparisonMode;
		unsigned m_blendFuncSFactor;
		unsigned m_blendFuncDFactor;

		std::unique_ptr<Framebuffer> m_fb;
		Tank::KeyInput *m_keyInput;
		IconGizmo m_iconGizmo;
		TranslateGizmo m_translateGizmo;

		// Properties for updating FPS counter at a constant frequency,
		// rather than every frame.
		float m_fpsDisplayUpdateTimer = 0;
		std::string m_fpsDisplayLastText = "";
		const float FPS_DISPLAY_UPDATE_FREQUENCY = 0.5f;

		/// @brief Draws the gizmos (icon and translate arrows) for the entity selected in the Inspector, if any.
		void drawGizmos(ImVec2 imageMin, ImVec2 imageSize, const TranslateGizmoInput &input);
	public:
		SceneView(
			entt::entity handle,
			Scene *scene,
			glm::ivec2 stdViewportSize,
			glm::ivec2 fbViewportSize,
			Tank::KeyInput *keyInput,
			EditorApp &editor,
			bool alwaysPlayMode = false
		);

		void rescale(int w, int h) const;
		void update() override;
		virtual void drawUI() override;
		virtual void drawPanel() override;
		constexpr int getSceneW() const noexcept { return m_sceneW; }
		constexpr int getSceneH() const noexcept { return m_sceneH; }
		bool isInPlayMode() const noexcept { return m_isInPlayMode; }
		void handleKeyInput();
		void cyclePolygonMode();
		void cycleCullFaceMode();
		void cycleFrontFaceMode();
		void cycleDepthFuncComparisonMode();
		void cycleBlendFuncFactor(unsigned &factor, const std::string &factorName);
	};
}
