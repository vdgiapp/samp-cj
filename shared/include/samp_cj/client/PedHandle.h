
#pragma once

#include <cstdint>

namespace samp_cj::client
{
    using PlayerId = std::uint32_t;

    enum class PedKind : std::uint8_t
    {
        Local,
        Remote
    };

    struct PedHandle
    {
        PedKind kind = PedKind::Remote;
        PlayerId playerId = 0;

        static constexpr PedHandle Local()
        {
            return {PedKind::Local, 0};
        }

        static constexpr PedHandle Remote(PlayerId playerId)
        {
            return {PedKind::Remote, playerId};
        }

        constexpr bool IsLocal() const
        {
            return kind == PedKind::Local;
        }

        constexpr bool IsRemote() const
        {
            return kind == PedKind::Remote;
        }
    };
}
