
#pragma once

#include <cstdint>
#include <cstring>
#include <functional>
#include <vector>

#include "samp_cj/protocol/Envelope.h"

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
        CJNetworkReceiver(ClientPlayerStateManager& stateManager, std::function<void(PlayerId)> stateAccepted) : m_stateManager(stateManager), m_stateAccepted(std::move(stateAccepted))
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
            m_rpcId = protocol::kRpcCJ;
            regFn(rakClient, &m_rpcId, &OnCJRPC_Static);

            m_registered = true;
            s_instance = this;
        }

        void Unregister()
        {
            if (!m_rakClient || !m_registered) return;

            using UnregisterFn = void(__thiscall*)(void* self, int* id);
            auto* vtbl = *reinterpret_cast<void***>(m_rakClient);
            auto unregFn = reinterpret_cast<UnregisterFn>(vtbl[24]);

            unregFn(m_rakClient, &m_rpcId);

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
        int m_rpcId = 0;

        // Static instance pointer for static callbacks.
        static CJNetworkReceiver* s_instance;

        // --------------------------------------------------------
        // Static RPC callbacks (called by RakNet)
        // --------------------------------------------------------

        static void OnCJRPC_Static(RPCParameters* rpc)
        {
            if (s_instance) s_instance->HandleEnvelope(rpc);
        }

        // Dispatches by envelope type. Packets without our magic are ignored
        // so other plugins' RPCs on the same ID are not affected.
        void HandleEnvelope(RPCParameters* rpc)
        {
            if (!rpc || !rpc->input || (rpc->numberOfBitsOfData % 8) != 0) return;

            const std::size_t size = static_cast<std::size_t>(rpc->numberOfBitsOfData) / 8;
            protocol::EnvelopeType type{};
            const std::uint8_t* body = nullptr;
            std::size_t bodySize = 0;
            if (!protocol::ParseEnvelope(reinterpret_cast<const std::uint8_t*>(rpc->input), size, type, body, bodySize)) return;

            switch (type)
            {
                case protocol::EnvelopeType::Snapshot: HandleSnapshot(body, bodySize); break;
                case protocol::EnvelopeType::Delta: HandleDelta(body, bodySize); break;
                case protocol::EnvelopeType::Reset: HandleReset(body, bodySize); break;
                default: break;
            }
        }

        // --------------------------------------------------------
        // Payload handlers
        // --------------------------------------------------------

        void HandleSnapshot(const std::uint8_t* raw, std::size_t size)
        {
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

        void HandleDelta(const std::uint8_t* raw, std::size_t size)
        {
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

        void HandleReset(const std::uint8_t* raw, std::size_t size)
        {
            if (size < 2) return;

            std::uint16_t playerId = 0;
            std::memcpy(&playerId, raw, sizeof(playerId));

            const auto id = static_cast<PlayerId>(playerId);
            m_stateManager.RemovePlayer(id);
            if (m_stateAccepted) m_stateAccepted(id);
        }
    };

    // Out-of-line definition of static member
    inline CJNetworkReceiver* CJNetworkReceiver::s_instance = nullptr;

} // namespace samp_cj::client
