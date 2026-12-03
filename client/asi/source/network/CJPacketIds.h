
#pragma once

#include <cstdint>

// ------------------------------------------------------------
// Custom RPC / packet identifiers used by samp-cj.
// These must match the values used in the server plugin.
//
// SA-MP reserves RPCs 0-199 internally.
// We use the range 200+ for custom RPCs.
// ------------------------------------------------------------

namespace samp_cj::client
{
    // RPC sent from server -> client carrying a full state snapshot.
    constexpr std::uint8_t kRpcCJSnapshot = 200;

    // RPC sent from server -> client carrying a delta update.
    constexpr std::uint8_t kRpcCJDelta = 201;

    // RPC sent from server -> client when a player connects; clears stale state for that player ID.
    constexpr std::uint8_t kRpcCJReset = 203;
}
