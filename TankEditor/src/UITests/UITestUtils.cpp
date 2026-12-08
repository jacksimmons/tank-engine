#include <FS/Dir.h>
#include <Log.h>
#include "UITestUtils.h"


namespace Tank::Editor::UITests
{
	DialogAnswer::DialogAnswer(fs::path path)
	{
		m_previous = FileDialog::exchangeTestHandler([this, path = std::move(path)](FileDialog::Kind kind)
		{
			m_requested.push_back(kind);
			return path;
		});
	}


	DialogAnswer::~DialogAnswer()
	{
		FileDialog::exchangeTestHandler(std::move(m_previous));
	}


	fs::path getTempDir()
	{
		return fs::temp_directory_path() / "TankEditorUITests";
	}


	fs::path copyDemoProject()
	{
		// Each copy gets its own folder, as an earlier copy may still be open
		// (making it the working directory, which can't be removed).
		static int s_copies = 0;
		const fs::path dest = getTempDir() / std::format("project-{}", s_copies++);
		const fs::path demoProject = Dir::getModuleDir(Dir::Module::Client) / "demo-project";

		std::error_code ec;
		fs::create_directories(dest, ec);
		if (!ec) fs::copy(demoProject, dest, fs::copy_options::recursive | fs::copy_options::overwrite_existing, ec);
		if (ec)
		{
			TE_ERROR(std::format("Failed to copy {} to {}: {}", demoProject.string(), dest.string(), ec.message()));
			return {};
		}
		return dest;
	}
}
