
#pragma once

#include <cstdint>

namespace samp_cj::protocol
{
    constexpr std::uint16_t kProtocolVersion = 3;

    enum class MessageType : std::uint8_t
    {
        AppearanceUpdate = 1,
        BodyStateUpdate = 2,
        DeltaUpdate = 3
    };

    enum class DeltaFlags : std::uint8_t
    {
        None = 0,
        Body = 1 << 0,
        Appearance = 1 << 1
    };

    constexpr std::uint8_t kDeltaBodyFlag =
        static_cast<std::uint8_t>(DeltaFlags::Body);

    constexpr std::uint8_t kDeltaAppearanceFlag =
        static_cast<std::uint8_t>(DeltaFlags::Appearance);

    constexpr std::uint8_t kValidDeltaFlags =
        kDeltaBodyFlag | kDeltaAppearanceFlag;
}
