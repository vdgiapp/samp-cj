
#pragma once

// -----------------------------------------------------------------
// ServerBroadcaster
//
// Utility that sends snapshot / delta payloads to all connected
// SA-MP clients via the RakNet RPC mechanism.
//
// Wire format:
//   [2 bytes]  uint16 LE  playerId   (who the state belongs to)
//   [N bytes]            serialized payload (from Serialization.h)
//
// RPC IDs must match CJPacketIds.h on the client side.
// -----------------------------------------------------------------

#include <cstdint>
#include <cstring>
#include <vector>

#include "samp_cj/protocol/Envelope.h"
#include "samp_cj/server/PlayerStateManager.h"

namespace samp_cj::server
{
    // All samp-cj traffic uses one RPC ID (protocol::kRpcCJ) with an envelope.

    // Pluggable send function.  Provided by LegacyEntry / OmpEntry
    // during Load().  Calling convention: broadcast to targetPlayerId
    // (0xFFFF = all players) or a specific player id.
    using SendRpcFn = void(*)(int rpcId, std::uint16_t targetPlayerId, const std::uint8_t* data, std::size_t   size);

    // Filled by the entry-point before any broadcasts.
    extern SendRpcFn g_sendRpcFn;

    // -----------------------------------------------------------------

    class ServerBroadcaster
    {
        public:
        // Broadcast a full snapshot for `aboutPlayerId` to all clients.
        static void SendSnapshotToAll(PlayerId aboutPlayerId, const std::vector<std::uint8_t>& snapshot)
        {
            Dispatch(protocol::EnvelopeType::Snapshot, 0xFFFF, aboutPlayerId, snapshot);
        }

        // Broadcast a delta for `aboutPlayerId` to all clients.
        static void SendDeltaToAll(PlayerId aboutPlayerId, const std::vector<std::uint8_t>& delta)
        {
            Dispatch(protocol::EnvelopeType::Delta, 0xFFFF, aboutPlayerId, delta);
        }

        // Tell all clients to discard any cached state for `aboutPlayerId`.
        static void SendResetToAll(PlayerId aboutPlayerId)
        {
            static const std::vector<std::uint8_t> empty;
            Dispatch(protocol::EnvelopeType::Reset, 0xFFFF, aboutPlayerId, empty);
        }

        // Send a snapshot for `aboutPlayerId` to one specific client.
        static void SendSnapshotTo(PlayerId targetId, PlayerId aboutPlayerId, const std::vector<std::uint8_t>& snapshot)
        {
            Dispatch(protocol::EnvelopeType::Snapshot, static_cast<std::uint16_t>(targetId), aboutPlayerId, snapshot);
        }

        private:
        static void Dispatch(protocol::EnvelopeType type, std::uint16_t targetId, PlayerId aboutPlayerId, const std::vector<std::uint8_t>& payload)
        {
            if (!g_sendRpcFn) return;

            // Wire: [magic 'C' 'J'][type][2-byte LE playerId][payload]
            std::vector<std::uint8_t> body;
            body.reserve(2 + payload.size());

            const auto id = static_cast<std::uint16_t>(aboutPlayerId);
            body.push_back(static_cast<std::uint8_t>(id & 0xFF));
            body.push_back(static_cast<std::uint8_t>((id >> 8) & 0xFF));
            body.insert(body.end(), payload.begin(), payload.end());

            const auto msg = protocol::WrapEnvelope(type, body.data(), body.size());
            g_sendRpcFn(protocol::kRpcCJ, targetId, msg.data(), msg.size());
        }
    };

    // Out-of-line definition (included in exactly one TU per plugin)
    // Define this in your entry-point .cpp:
    //   #define SAMP_CJ_DEFINE_BROADCASTER
    //   #include "samp_cj/server/ServerBroadcaster.h"
    //
    // Or simply define the variable in LegacyEntry.cpp / OmpEntry.cpp:
    //   samp_cj::server::SendRpcFn samp_cj::server::g_sendRpcFn = nullptr;

} // namespace samp_cj::server
