#include <Windows.h>

#include "samp/ClientDebugLog.h"

BOOL APIENTRY DllMain(
    HMODULE module,
    DWORD reason,
    LPVOID reserved)
{
    if (reason == DLL_PROCESS_ATTACH)
    {
        samp_cj::client::ClientDebugLog::Write(
            "DLL_PROCESS_ATTACH");
    }

    return TRUE;
}