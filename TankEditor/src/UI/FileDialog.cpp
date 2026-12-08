#include <imgui/imgui.h>
#include <Log.h>
#include "FileDialog.h"


namespace Tank
{
    /// @brief Called instead of showing a dialog, if set (see FileDialog::setTestHandler).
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
{
    fs::path FileDialog::open(FileDialog::Target target)
    {
        if (s_testHandler)
        {
            return s_testHandler(target == FileDialog::Target::Directory ? Kind::OpenDirectory : Kind::OpenFile);
        }

        nfdnchar_t *outPath = nullptr;
        nfdresult_t result;
		switch (target)
        {
		case FileDialog::Target::Directory:
		{
			nfdpickfoldernargs_t args { .parentWindow = parentWindow() };
            result = NFD_PickFolderN_With(&outPath, &args);
			break;
        }
		case FileDialog::Target::File:
        {
			nfdopendialognargs_t args { .parentWindow = parentWindow() };
			result = NFD_OpenDialogN_With(&outPath, &args);
			break;
		}
        }

        return handleResult(result, outPath);
    }


    fs::path FileDialog::saveAs()
    {
        if (s_testHandler) return s_testHandler(Kind::SaveAs);

        nfdnchar_t *outPath = nullptr;
        nfdsavedialognargs_t args { .parentWindow = parentWindow() };
        nfdresult_t result = NFD_SaveDialogN_With(&outPath, &args);
        return handleResult(result, outPath);
    }
}
