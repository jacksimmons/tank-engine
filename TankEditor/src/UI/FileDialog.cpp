#include <imgui/imgui.h>
#include <Log.h>
#include "FileDialog.h"


namespace Tank
{
    /// @brief Called instead of showing a dialog, if set.
    static FileDialog::TestHandler s_testHandler;


    /// @brief The window that owns the dialogs, i.e. the Editor window.
	/// Unless we set a FileDialog's owner, Windows may put the dialog on another monitor.
	/// The editor would then look frozen, as it stops redrawing until the dialog is closed.
    static nfdwindowhandle_t parentWindow()
    {
#ifdef _WIN32
        // ImGui's GLFW backend stores the window's HWND here.
		// GLFW itself can't be called from the editor, as the engine's copy of GLFW
		// created the window.
        return { NFD_WINDOW_HANDLE_TYPE_WINDOWS, ImGui::GetMainViewport()->PlatformHandleRaw };
#else
        return { NFD_WINDOW_HANDLE_TYPE_UNSET, nullptr };
#endif
    }


    /// @brief Logs the result of a dialog, and frees the path it outputted.
    /// @return The chosen path, or an empty path if the user cancelled or the dialog failed.
    static fs::path handleResult(nfdresult_t result, nfdnchar_t *outPath)
    {
        switch (result)
        {
        case NFD_OKAY:
        {
            fs::path path = outPath;
            NFD_FreePathN(outPath);
            TE_INFO(std::format("File dialog outputted path {}", path.string()));
            return path;
        }
        case NFD_CANCEL:
		{
            TE_INFO("User cancelled dialog");
            return {};
		}
        default:
        {
            const char *error = NFD_GetError();
            TE_ERROR(std::format("NFD error: {}", error ? error : "unknown"));
            return {};
        }
        }
    }


    FileDialog::TestHandler FileDialog::exchangeTestHandler(TestHandler handler)
    {
        return std::exchange(s_testHandler, std::move(handler));
    }


    void FileDialog::init()
    {
        // On Windows, this joins the main thread to a single-threaded COM apartment (STA), which Windows' file dialogs are
        // meant to run in.
		// Starting the audio engine (miniaudio) joins the calling thread to the multithreaded apartment (MTA) if COM isn't
		// already initialised there. If it is, miniaudo just carries on.
        // NFD_Quit is deliberately never called, so COM stays usable on the main thread until the process exits.
        if (NFD_Init() != NFD_OKAY)
        {
            const char *error = NFD_GetError();
            TE_ERROR(std::format("Failed to initialise file dialogs: {}", error ? error : "unknown"));
        }
    }


    fs::path FileDialog::open(Kind kind)
    {
        if (s_testHandler) return s_testHandler(kind);

        nfdnchar_t *outPath = nullptr;
		nfdresult_t result = NFD_CANCEL;
		switch (kind)
		{
		case Kind::OpenDirectory:
		{
			nfdpickfoldernargs_t args { .parentWindow = parentWindow() };
			result = NFD_PickFolderN_With(&outPath, &args);
			break;
		}
		case Kind::SaveAs:
		{
			nfdsavedialognargs_t args { .parentWindow = parentWindow() };
			result = NFD_SaveDialogN_With(&outPath, &args);
			break;
		}
		default: 
		case Kind::OpenFile:
		{
			nfdopendialognargs_t args { .parentWindow = parentWindow() };
			result = NFD_OpenDialogN_With(&outPath, &args);
			break;
		}
        }

        return handleResult(result, outPath);
    }
}
