#include <Log.h>
#include "FileDialog.h"


static std::string handleResult(nfdresult_t result, nfdchar_t **outPath)
{
    /// @brief Called instead of showing a dialog, if set (see FileDialog::setTestHandler).
    static FileDialog::TestHandler s_testHandler;
    switch (result)
    {
    case NFD_OKAY:
        TE_INFO( std::format("File dialog outputted path {}", *outPath) );
        return *outPath;
    case NFD_CANCEL:
        TE_INFO( "User cancelled dialog" );
        return "";
    default:
        TE_INFO( std::format("NFD error: {}", NFD_GetError()) );
        return "";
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

        nfdchar_t *outPath = NULL;

        switch (target)
        {
        case FileDialog::Target::File:
            result = NFD_OpenDialog(NULL, NULL, &outPath);
            break;
        case FileDialog::Target::Directory:
            result = NFD_PickFolder(NULL, &outPath);
            break;
        }

        return handleResult(result, &outPath);
    }


    fs::path FileDialog::saveAs()
    {
        if (s_testHandler) return s_testHandler(Kind::SaveAs);

        result = NFD_SaveDialog(NULL, NULL, &outPath);
        return handleResult(result, &outPath);
    }
}
