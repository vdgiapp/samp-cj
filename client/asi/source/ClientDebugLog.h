#pragma once

#include <Windows.h>
#include <cstdio>
#include <cstdarg>
#include <cstring>

namespace samp_cj::client
{
    class ClientDebugLog
    {
    public:
        static void Write(const char *format, ...)
        {
            char path[MAX_PATH]{};

            DWORD length = GetModuleFileNameA(
                nullptr,
                path,
                MAX_PATH);

            if (length == 0 || length >= MAX_PATH)
                return;

            char *slash = strrchr(path, '\\');
            if (!slash)
                return;

            *(slash + 1) = '\0';
            strcat_s(path, MAX_PATH, "samp-cj-debug.log");

            FILE *file = nullptr;

            if (fopen_s(&file, path, "a") != 0 || !file)
                return;

            va_list args;
            va_start(args, format);
            vfprintf(file, format, args);
            va_end(args);

            fputc('\n', file);
            fflush(file);
            fclose(file);
        }
    };
}