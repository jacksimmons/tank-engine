#pragma once
#include <nfd.h>


namespace Tank
{
    namespace FileDialog
    {
        enum class Target
        {
            File,
            Directory
        };


        /// @brief The kinds of dialog, as passed to a test handler.
        enum class Kind
        {
            OpenFile,
            OpenDirectory,
            SaveAs
        };

        /// @brief Given the kind of dialog requested, returns an appropriate path fixture.
        /// An empty path acts as cancellation.
        using TestHandler = std::function<fs::path(Kind)>;


        /// @brief Replaces every dialog with `handler` (which is called instead of showing the dialog),
		/// or shows real dialogs again if `handler` is empty (returns to normal).
        /// Used for automated UI tests, which can't operate the OS's dialogs.
        /// @return The handler that was replaced (which is empty if real dialogs were being shown).
        TestHandler exchangeTestHandler(TestHandler handler);
        fs::path open(Target target);
        fs::path saveAs();
    }
}