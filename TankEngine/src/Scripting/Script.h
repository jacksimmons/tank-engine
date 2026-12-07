#pragma once
#include <Assets/Resource.h>
#include <Components/Interfaces/Scriptable.h>


namespace Tank
{
	class GameEntity;

	/// <summary>
	/// A script which can be attached to an entity.
	/// A wrapper for a Lua (.lua) or C# (.cs) file.
	/// </summary>
	class TANK_API Script : public IScriptable
	{
	private:
		bool m_enabled = true;
		Res m_path;
	protected:
		GameEntity *m_entity;
		Script(GameEntity *entity, const Res &path) : m_path(path), m_entity(entity) {}
	public:
		virtual ~Script() = default;

		/// <summary>
		/// Creates a script from a file, using its extension to choose the language (.cs is C#, anything else is Lua).
		/// Returns the script if-and-only-if it was created successfully.
		/// </summary>
		static std::optional<std::unique_ptr<Script>> createScript(GameEntity *entity, const Res &path);

		void setEnabled(bool enabled) noexcept { m_enabled = enabled; }
		bool getEnabled() const noexcept { return m_enabled; }

		const Res &getPath() const noexcept { return m_path; }

		/// <summary>
		/// Called when Play mode starts.
		/// </summary>
		virtual void start() override {}
		/// <summary>
		/// Called when Play mode stops, or its entity is destroyed in Play mode.
		/// </summary>
		virtual void destroy() override {}
		/// <summary>
		/// Called once per frame in Play mode, while the script is enabled.
		/// </summary>
		virtual void update() = 0;
	};
}
