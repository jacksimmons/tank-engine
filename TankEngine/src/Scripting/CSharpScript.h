#pragma once
#include "Script.h"
#include "CSharpHost.h"


namespace Tank
{
	/// <summary>
	/// A script written in C#. It must be a class with the same name as its file
	/// (e.g. scripts/Player.cs contains class Player), which derives from `Script`.
	/// </summary>
	class TANK_API CSharpScript final : public Script
	{
		friend class Script;
	private:
		std::string m_className;
		CSharpHost::ScriptId m_object = 0;
		/// <summary>
		/// Whether creating or running the object failed.
		/// It isn't retried until Play mode restarts.
		/// </summary>
		bool m_failed = false;

		CSharpScript(GameEntity *entity, const Res &path);

		/// @brief Creates the C# object, and runs its `Start` method.
		void createObject();
		/// @brief Runs the C# object's OnDestroy, and destroys it.
		void destroyObject();
	public:
		virtual ~CSharpScript() override;

		const std::string &getClassName() const noexcept { return m_className; }

		virtual void start() override;
		virtual void update() override;
		virtual void destroy() override;
	};
}
