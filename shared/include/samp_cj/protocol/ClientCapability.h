#pragma once

#include <cstddef>
#include <cstdint>

#include "Protocol.h"
#include "Version.h"

namespace samp_cj::protocol
{
    constexpr std::uint8_t kRpcClientHello = 202;
    constexpr std::size_t kClientHelloPayloadSize = 8;

    struct ClientCapability
    {
        bool connected = false;
        std::uint16_t major = 0;
        std::uint16_t minor = 0;
        std::uint16_t patch = 0;
        std::uint16_t protocol = 0;

        bool IsCompatible() const
        {
            return connected && protocol == kProtocolVersion;
        }

        void Clear()
        {
            *this = ClientCapability{};
        }
    };

    inline void SerializeClientHello(std::uint8_t* output)
    {
        const std::uint16_t values[] = {
            kVersionMajor,
            kVersionMinor,
            kVersionPatch,
            kProtocolVersion
        };

        for (std::size_t i = 0; i < 4; ++i)
        {
            output[i * 2] = static_cast<std::uint8_t>(values[i] & 0xFF);
            output[i * 2 + 1] = static_cast<std::uint8_t>((values[i] >> 8) & 0xFF);
        }
    }

    inline bool DeserializeClientHello(const std::uint8_t* input, std::size_t size, ClientCapability& output)
    {
        if (!input || size != kClientHelloPayloadSize) return false;

        auto read = [input](std::size_t offset)
        {
            return static_cast<std::uint16_t>(input[offset]) |
                (static_cast<std::uint16_t>(input[offset + 1]) << 8);
        };

        output.connected = true;
        output.major = read(0);
        output.minor = read(2);
        output.patch = read(4);
        output.protocol = read(6);
        return true;
    }
}
