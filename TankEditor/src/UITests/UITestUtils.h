#pragma once
#include <UI/FileDialog.h>


/// @brief Helpers for writing UI tests.
namespace Tank::Editor::UITests
{
	/// @brief While it exists, answers every file dialog with `path` (an empty path cancels it),
	/// instead of the dialog being shown.
	/// Records the kinds of dialog requested.
	class DialogAnswer
	{
	private:
		FileDialog::TestHandler m_previous;
		std::vector<FileDialog::Kind> m_requested;

	public:
		DialogAnswer(fs::path path);
		~DialogAnswer();
		DialogAnswer(const DialogAnswer &) = delete;
		DialogAnswer &operator=(const DialogAnswer &) = delete;

		/// @brief The kinds of dialog requested so far, in order.
		const std::vector<FileDialog::Kind> &requested() const { return m_requested; }
	};


	/// @brief The folder for tests' temporary files, which is emptied when tests start (see UITestRunner).
	fs::path getTempDir();

	/// @brief Copies the demo project (bundled with the editor) to a new folder under getTempDir(),
	/// so a test can open and change it freely.
	/// @return The copy's path, or an empty path if copying failed.
	fs::path copyDemoProject();
}
