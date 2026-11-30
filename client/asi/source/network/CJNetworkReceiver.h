
#pragma once

#include <cstdint>
#include <cstring>
#include <functional>
#include <vector>

#include "CJPacketIds.h"

#include "samp_cj/client/ClientPlayerStateManager.h"
#include "samp_cj/client/ClientPedApplier.h"
#include "samp_cj/client/PedHandle.h"
#include "samp_cj/character/PlayerCJState.h"
#include "samp_cj/character/PlayerCJDelta.h"
#include "samp_cj/protocol/Serialization.h"
#include "samp_cj/protocol/DeltaSerialization.h"

#include "samp/SampApiAdapter.h"

// Minimal RakNet RPCParameters layout (matches SA-MP's RakNet 2.x ABI)
struct RPCParameters
{
    unsigned char* input;
    unsigned int numberOfBitsOfData;
};

namespace samp_cj::client
{

    // ------------------------------------------------------------
    // CJNetworkReceiver
    //
    // Registers custom RPC handlers using
    // RakClientInterface::RegisterAsRemoteProcedureCall, which is
    // the standard SA-MP ASI RPC hook mechanism.
    //
    // Wire format for each RPC payload:
    // [2 bytes] uint16 LE playerId
    // [N bytes] serialized state / delta
    // ------------------------------------------------------------

    class CJNetworkReceiver
    {
        public:
        CJNetworkReceiver(ClientPlayerStateManager& stateManager, std::function<void(PlayerId)> stateAccepted) :
            m_stateManager(stateManager),
            m_stateAccepted(std::move(stateAccepted))
        {
        }

        // Call once after RakClientInterface is available.
        // rakClient: pointer from CNetGame::GetRakClient()
        void Register(void* rakClient)
        {
            if (!rakClient || m_registered) return;
            m_rakClient = rakClient;

            // RakClientInterface vtable layout (SA-MP RakNet 2.41):
            // [index 22] RegisterAsRemoteProcedureCall
            using RegisterFn = void(__thiscall*)(void* self, int* id, void(*handler)(RPCParameters*));

            auto* vtbl = *reinterpret_cast<void***>(rakClient);
            if (!vtbl || !vtbl[22]) return;
            auto regFn = reinterpret_cast<RegisterFn>(vtbl[22]);
            m_snapshotId = kRpcCJSnapshot;
            m_deltaId = kRpcCJDelta;
            m_resetId = kRpcCJReset;
            regFn(rakClient, &m_snapshotId, &OnSnapshotRPC_Static);
            regFn(rakClient, &m_deltaId, &OnDeltaRPC_Static);
            regFn(rakClient, &m_resetId, &OnResetRPC_Static);

            m_registered = true;
            s_instance = this;
        }

        void Unregister()
        {
            if (!m_rakClient || !m_registered) return;

            using UnregisterFn = void(__thiscall*)(void* self, int* id);
            auto* vtbl = *reinterpret_cast<void***>(m_rakClient);
            auto unregFn = reinterpret_cast<UnregisterFn>(vtbl[24]);

            unregFn(m_rakClient, &m_snapshotId);
            unregFn(m_rakClient, &m_deltaId);
            unregFn(m_rakClient, &m_resetId);

            AbandonRegistration();
        }

        void AbandonRegistration()
        {
            m_registered = false;
            s_instance = nullptr;
            m_rakClient = nullptr;
        }

        bool IsRegisteredTo(void* rakClient) const
        {
            return m_registered && m_rakClient == rakClient;
        }

        private:
        ClientPlayerStateManager& m_stateManager;
        std::function<void(PlayerId)> m_stateAccepted;

        void* m_rakClient = nullptr;
        bool m_registered = false;
        int m_snapshotId = 0;
        int m_deltaId = 0;
        int m_resetId = 0;

        // Static instance pointer for static callbacks.
        static CJNetworkReceiver* s_instance;

        // --------------------------------------------------------
        // Static RPC callbacks (called by RakNet)
        // --------------------------------------------------------

        static void OnSnapshotRPC_Static(RPCParameters* rpc)
        {
            if (s_instance) s_instance->HandleSnapshot(rpc);
        }

        static void OnDeltaRPC_Static(RPCParameters* rpc)
        {
            if (s_instance) s_instance->HandleDelta(rpc);
        }

        static void OnResetRPC_Static(RPCParameters* rpc)
        {
            if (s_instance) s_instance->HandleReset(rpc);
        }

        // --------------------------------------------------------
        // Payload handlers
        // --------------------------------------------------------

        void HandleSnapshot(RPCParameters* rpc)
        {
            if (!rpc || !rpc->input || (rpc->numberOfBitsOfData % 8) != 0) return;
            const auto* raw = reinterpret_cast<const std::uint8_t*>(rpc->input);
            const std::size_t size = static_cast<std::size_t>(rpc->numberOfBitsOfData) / 8;

            if (size < 2) return;

            std::uint16_t playerId = 0;
            std::memcpy(&playerId, raw, sizeof(playerId));

            const std::vector<std::uint8_t> payload(raw + 2, raw + size);

            character::PlayerCJState state{};
            if (!protocol::DeserializePlayerCJState(payload, state)) return;

            const auto id = static_cast<PlayerId>(playerId);
            if (m_stateManager.ApplySnapshot(id, state) == StateApplyResult::Accepted && m_stateAccepted)
                m_stateAccepted(id);
        }

        void HandleDelta(RPCParameters* rpc)
        {
            if (!rpc || !rpc->input || (rpc->numberOfBitsOfData % 8) != 0) return;
            const auto* raw = reinterpret_cast<const std::uint8_t*>(rpc->input);
            const std::size_t size = static_cast<std::size_t>(rpc->numberOfBitsOfData) / 8;

            if (size < 2) return;

            std::uint16_t playerId = 0;
            std::memcpy(&playerId, raw, sizeof(playerId));

            const std::vector<std::uint8_t> payload(raw + 2, raw + size);

            character::PlayerCJDelta delta{};
            if (!protocol::DeserializePlayerCJDelta(payload, delta)) return;

            const auto id = static_cast<PlayerId>(playerId);
            if (m_stateManager.ApplyDelta(id, delta) == StateApplyResult::Accepted && m_stateAccepted)
                m_stateAccepted(id);
        }

        void HandleReset(RPCParameters* rpc)
        {
            if (!rpc || !rpc->input || (rpc->numberOfBitsOfData % 8) != 0) return;
            if (rpc->numberOfBitsOfData / 8 < 2) return;

            std::uint16_t playerId = 0;
            std::memcpy(&playerId, rpc->input, sizeof(playerId));

            const auto id = static_cast<PlayerId>(playerId);
            m_stateManager.RemovePlayer(id);
            if (m_stateAccepted) m_stateAccepted(id);
        }
    };

    // Out-of-line definition of static member
    inline CJNetworkReceiver* CJNetworkReceiver::s_instance = nullptr;

} // namespace samp_cj::client
