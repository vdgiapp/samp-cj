#pragma once

#include <cstddef>
#include <cstdint>

namespace samp_cj::server::legacy
{
#pragma pack(push, 1)
    struct IncomingPlayerID
    {
        std::uint32_t binaryAddress;
        std::uint16_t port;
    };

    struct IncomingRPCParameters
    {
        std::uint8_t* input;
        std::uint32_t numberOfBitsOfData;
        IncomingPlayerID sender;
    };
#pragma pack(pop)

    using IncomingRpcCallback = void(*)(IncomingRPCParameters*);

#if defined(_WIN32)
    constexpr std::size_t kRegisterRpcVtableIndex = 29;
    constexpr std::size_t kUnregisterRpcVtableIndex = 31;
    constexpr std::size_t kGetIndexFromPlayerIdVtableIndex = 57;
    using RegisterRpcFn = void(__thiscall*)(void*, std::uint8_t*, IncomingRpcCallback);
    using UnregisterRpcFn = void(__thiscall*)(void*, std::uint8_t*);
    using GetIndexFromPlayerIdFn = int(__thiscall*)(void*, IncomingPlayerID);
#else
    constexpr std::size_t kRegisterRpcVtableIndex = 30;
    constexpr std::size_t kUnregisterRpcVtableIndex = 32;
    constexpr std::size_t kGetIndexFromPlayerIdVtableIndex = 58;
    using RegisterRpcFn = void(*)(void*, std::uint8_t*, IncomingRpcCallback);
    using UnregisterRpcFn = void(*)(void*, std::uint8_t*);
    using GetIndexFromPlayerIdFn = int(*)(void*, IncomingPlayerID);
#endif

    inline void RegisterIncomingRpc(void* rakServer, std::uint8_t id, IncomingRpcCallback callback)
    {
        auto** vtable = *reinterpret_cast<void***>(rakServer);
        auto function = reinterpret_cast<RegisterRpcFn>(vtable[kRegisterRpcVtableIndex]);
        function(rakServer, &id, callback);
    }

    inline void UnregisterIncomingRpc(void* rakServer, std::uint8_t id)
    {
        auto** vtable = *reinterpret_cast<void***>(rakServer);
        auto function = reinterpret_cast<UnregisterRpcFn>(vtable[kUnregisterRpcVtableIndex]);
        function(rakServer, &id);
    }

    inline int GetPlayerIndex(void* rakServer, IncomingPlayerID playerId)
    {
        auto** vtable = *reinterpret_cast<void***>(rakServer);
        auto function = reinterpret_cast<GetIndexFromPlayerIdFn>(vtable[kGetIndexFromPlayerIdVtableIndex]);
        return function(rakServer, playerId);
    }
}
