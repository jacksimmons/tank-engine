#pragma once
#include <nfd.h>


namespace Tank
{
    namespace FileDialog
    {
        /// @brief The kinds of dialog that can be opened.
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

        /// @brief Initialises the file dialogs (nativefiledialog) on the calling thread, which must be same one which
		/// draws them.
        /// Call once on the main thread at startup, before anything else (e.g. the audio engine) initialises COM there.
        void init();

        /// @brief Shows a dialog of the given kind, and waits for the user to choose a path.
        /// @return The chosen path, or an empty path if the user cancelled, or the dialog failed.
        fs::path open(Kind kind);
    }
}