#pragma once

#include <cstddef>
#include <cstdint>
#include <cstring>

#include "samp_cj/protocol/ClientCapability.h"

namespace samp_cj::client
{
    struct RakBitStream
    {
        int numberOfBitsUsed = 0;
        int numberOfBitsAllocated = 256 * 8;
        int readOffset = 0;
        unsigned char* data = stackData;
        bool copyData = true;
        unsigned char stackData[256]{};
    };

    static_assert(sizeof(RakBitStream) == 0x114, "RakBitStream ABI mismatch");

    class CJNetworkSender
    {
        public:
        static bool SendHello(void* rakClient)
        {
            if (!rakClient) return false;

            std::uint8_t payload[protocol::kClientHelloPayloadSize]{};
            protocol::SerializeClientHello(payload);

            RakBitStream stream;
            std::memcpy(stream.stackData, payload, sizeof(payload));
            stream.numberOfBitsUsed = static_cast<int>(sizeof(payload) * 8);

            auto** vtable = *reinterpret_cast<void***>(rakClient);
            if (!vtable || !vtable[25]) return false;

            using RpcFn = bool(__thiscall*)(
                void*, int*, RakBitStream*, int, int, char, bool);
            auto function = reinterpret_cast<RpcFn>(vtable[25]);

            int rpcId = protocol::kRpcClientHello;
            return function(rakClient, &rpcId, &stream, 1, 9, 0, false);
        }
    };
}
