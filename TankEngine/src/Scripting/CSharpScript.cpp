#include "CSharpScript.h"


namespace Tank
{
	CSharpScript::CSharpScript(GameEntity *entity, const Res &path)
		: Script(entity, path), m_className(path.resolvePath().stem().string())
	{
	}


	CSharpScript::~CSharpScript()
	{
		destroyObject();
	}


	void CSharpScript::start()
	{
		if (!m_object && !m_failed) createObject();
	}


	void CSharpScript::destroy()
	{
		// Runs OnDestroy, if the object exists.
		destroyObject();
		m_failed = false;
	}


	void CSharpScript::update()
	{
		// Scripts added in Play mode weren't started with their entity, so create (and start) their object here.
		if (!m_object && !m_failed) createObject();
		if (!m_object) return;

		switch (CSharpHost::updateScript(m_object))
		{
		case CSharpHost::ScriptMethodResult::Ok:
			break;
		case CSharpHost::ScriptMethodResult::Threw:
			// The exception has already been logged.
			// Stop the script, rather than re-logging the exception every frame.
			destroyObject();
			m_failed = true;
			break;
		case CSharpHost::ScriptMethodResult::Missing:
			// The scripts were unloaded without stopping this script; create a new object next frame.
			m_object = 0;
			break;
		}
	}


	void CSharpScript::createObject()
	{
		m_object = CSharpHost::createScript(m_className, *m_entity);
		m_failed = m_object == 0;
		if (m_failed) return;

		if (CSharpHost::startScript(m_object) != CSharpHost::ScriptMethodResult::Ok)
		{
			// The exception has already been logged.
			// Stop the script, rather than letting it update without having started.
			destroyObject();
			m_failed = true;
		}
	}


	void CSharpScript::destroyObject()
	{
		// Scripts that never ran (or failed to start) have no object to destroy.
		if (m_object == 0) return;

		CSharpHost::destroyScript(m_object);
		m_object = 0;
	}
}
