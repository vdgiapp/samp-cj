
#pragma once

#include <cstdint>

namespace samp_cj::protocol
{
    constexpr std::uint16_t kProtocolVersion = 2;

    enum class MessageType : std::uint8_t
    {
        AppearanceUpdate = 1,
        BodyStateUpdate = 2
    };
}