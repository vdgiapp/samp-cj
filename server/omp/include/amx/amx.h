#pragma once

// Minimal standard Pawn AMX header required by open.mp-sdk's
// <Server/Components/Pawn/pawn.hpp>.

#include <climits>
#include <cstdint>
#include <cstring>

#if defined(_WIN32)
#    define AMXAPI __stdcall
#    define AMX_NATIVE_CALL
#else
#    define AMXAPI
#    define AMX_NATIVE_CALL
#endif

using cell  = std::int32_t;
using ucell = std::uint32_t;

struct tagAMX;
using AMX = tagAMX;

using AMX_NATIVE   = cell (AMX_NATIVE_CALL *)(AMX* amx, const cell* params);
using AMX_CALLBACK = int (AMXAPI *)(AMX* amx, cell index, cell* result, const cell* params);
using AMX_DEBUG    = int (AMXAPI *)(AMX* amx);

struct tagAMX_NATIVE_INFO
{
    const char* name;
    AMX_NATIVE  func;
};
using AMX_NATIVE_INFO = tagAMX_NATIVE_INFO;

enum
{
    AMX_ERR_NONE = 0,
};

inline float amx_ctof(cell c)
{
    float f = 0.0f;
    static_assert(sizeof(float) == sizeof(cell), "float and cell must be 32-bit");
    std::memcpy(&f, &c, sizeof(f));
    return f;
}

inline cell amx_ftoc(float f)
{
    cell c = 0;
    static_assert(sizeof(float) == sizeof(cell), "float and cell must be 32-bit");
    std::memcpy(&c, &f, sizeof(c));
    return c;
}
