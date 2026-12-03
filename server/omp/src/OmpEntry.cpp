// open.mp Component Entry Point (samp-cj)
//
// Native open.mp component implementing IComponent, PlayerConnectEventHandler,
// and PawnEventHandler using open.mp-sdk.
//
// - Registers all samp-cj PAWN natives into every loaded AMX script.
// - Tracks player connect/disconnect automatically via PlayerConnectEventHandler.
// - Sends snapshot/delta RPCs directly via IPlayer::sendRPC (no external plugins).

#include <algorithm>
#include <cstdint>
#include <vector>

#include <sdk.hpp>
#include <Server/Components/Pawn/pawn.hpp>

#include "samp_cj/server/PlayerStateManager.h"
#include "samp_cj/server/PlayerStateSynchronizer.h"
#include "samp_cj/server/ServerBroadcaster.h"
#include "samp_cj/server/ClientCapabilityManager.h"
#include "samp_cj/character/CharacterAppearance.h"
#include "samp_cj/character/BodyState.h"
#include "samp_cj/protocol/Version.h"

samp_cj::server::SendRpcFn samp_cj::server::g_sendRpcFn = nullptr;

namespace samp_cj::server::omp
{
    class OmpCJComponent final : public IComponent, public PlayerConnectEventHandler, public SingleNetworkInEventHandler, public PawnEventHandler
    {
        public:
        PROVIDE_UID(0x5A4D50434A303031);

        ~OmpCJComponent() override
        {
            if (s_instance == this) s_instance = nullptr;

            samp_cj::server::g_sendRpcFn = nullptr;
        }

        // -----------------------------------------------------------------
        // IComponent
        // -----------------------------------------------------------------

        StringView componentName() const override
        {
            return "SA-MP CJ";
        }

        SemanticVersion componentVersion() const override
        {
            return SemanticVersion(samp_cj::protocol::kVersionMajor, samp_cj::protocol::kVersionMinor, samp_cj::protocol::kVersionPatch, 0);
        }

        void onLoad(ICore* c) override
        {
            m_core = c;
            s_instance = this;
            samp_cj::server::g_sendRpcFn = &SendRpcImpl;
            if (m_core)
            {
                m_core->getPlayers().getPlayerConnectDispatcher().addEventHandler(this);
                m_core->addPerRPCInEventHandler<protocol::kRpcCJ>(this);
                m_core->logLn(LogLevel::Message, "[samp-cj] open.mp component loaded.");
            }
        }

        void onInit(IComponentList* components) override
        {
            if (!components) return;

            m_pawn = components->queryComponent<IPawnComponent>();
            if (m_pawn)
            {
                m_pawn->getEventDispatcher().addEventHandler(this);
            }
            else if (m_core)
            {
                m_core->logLn(LogLevel::Warning, "[samp-cj] Pawn component not found; natives disabled.");
            }
        }

        void onFree(IComponent* component) override
        {
            if (component == m_pawn)
            {
                m_scripts.clear();
                m_pawn = nullptr;
            }
        }

        void free() override
        {
            if (m_pawn)
            {
                m_pawn->getEventDispatcher().removeEventHandler(this);
                m_scripts.clear();
                m_pawn = nullptr;
            }
            if (m_core)
            {
                m_core->removePerRPCInEventHandler<protocol::kRpcCJ>(this);
                m_core->getPlayers().getPlayerConnectDispatcher().removeEventHandler(this);
                m_core = nullptr;
            }
            delete this;
        }

        void reset() override
        {

        }

        // -----------------------------------------------------------------
        // PlayerConnectEventHandler
        // -----------------------------------------------------------------

        void onPlayerConnect(IPlayer& player) override
        {
            const PlayerId playerId = static_cast<PlayerId>(player.getID());
            m_stateManager.Connect(playerId);
            m_capabilities.Connect(playerId);
            if (!m_core) return;

            std::vector<std::uint8_t> snapshot;
            m_stateManager.ForEachPlayer
            (
                [&](PlayerId otherId, const character::PlayerCJState&)
                {
                    if (otherId == playerId) return;
                    if (m_synchronizer.BuildSnapshot(otherId, snapshot))
                    {
                        ServerBroadcaster::SendSnapshotTo(playerId, otherId, snapshot);
                    }
                }
            );
            ServerBroadcaster::SendResetToAll(playerId);
            if (m_synchronizer.BuildSnapshot(playerId, snapshot))
            {
                ServerBroadcaster::SendSnapshotToAll(playerId, snapshot);
            }
        }

        void onPlayerDisconnect(IPlayer& player, PeerDisconnectReason /*reason*/) override
        {
            const auto playerId = static_cast<PlayerId>(player.getID());
            m_stateManager.Disconnect(playerId);
            m_capabilities.Disconnect(playerId);
        }

        // Returns true to let other handlers on RPC 200 see the packet.
        // Only a packet carrying our envelope and a ClientHello is consumed.
        bool onReceive(IPlayer& player, NetworkBitStream& bitStream) override
        {
            struct BitStreamPrefix
            {
                int numberOfBitsUsed;
                int numberOfBitsAllocated;
                int readOffset;
                unsigned char* data;
            };

            const auto& stream = reinterpret_cast<const BitStreamPrefix&>(bitStream);
            if (stream.numberOfBitsUsed < 0 || (stream.numberOfBitsUsed % 8) != 0 || !stream.data) return true;

            const std::size_t size = static_cast<std::size_t>(stream.numberOfBitsUsed / 8);
            protocol::EnvelopeType type{};
            const std::uint8_t* payload = nullptr;
            std::size_t payloadSize = 0;
            if (!protocol::ParseEnvelope(stream.data, size, type, payload, payloadSize)) return true;
            if (type != protocol::EnvelopeType::ClientHello) return true;

            m_capabilities.AcceptHello(static_cast<PlayerId>(player.getID()), payload, payloadSize);
            return false;
        }

        // -----------------------------------------------------------------
        // PawnEventHandler
        // -----------------------------------------------------------------

        void onAmxLoad(IPawnScript& script) override
        {
            if (std::find(m_scripts.begin(), m_scripts.end(), &script) == m_scripts.end()) m_scripts.push_back(&script);

            static const AMX_NATIVE_INFO kNatives[] =
            {
                { "CJ_SetComponent",        &Native_CJ_SetComponent },
                { "CJ_ClearComponent",      &Native_CJ_ClearComponent },
                { "CJ_GetComponent",        &Native_CJ_GetComponent },
                { "CJ_IsComponentEquipped", &Native_CJ_IsComponentEquipped },
                { "CJ_ResetAppearance",     &Native_CJ_ResetAppearance },

                { "CJ_SetBody",             &Native_CJ_SetBody },
                { "CJ_SetFat",              &Native_CJ_SetFat },
                { "CJ_SetMuscle",           &Native_CJ_SetMuscle },
                { "CJ_GetBody",             &Native_CJ_GetBody },
                { "CJ_ResetBody",           &Native_CJ_ResetBody },

                { "CJ_ResetCharacter",      &Native_CJ_ResetCharacter },
                { "CJ_GetRevision",         &Native_CJ_GetRevision },
                { "CJ_RefreshPlayer",       &Native_CJ_RefreshPlayer },
                { "CJ_IsClientConnected",   &Native_CJ_IsClientConnected },
                { "CJ_IsClientCompatible",  &Native_CJ_IsClientCompatible },
                { "CJ_GetClientVersion",    &Native_CJ_GetClientVersion },
                { "CJ_GetClientProtocol",   &Native_CJ_GetClientProtocol },
                { "CJ_OnPlayerConnect",     &Native_CJ_OnPlayerConnect },
                { "CJ_OnPlayerSpawn",       &Native_CJ_OnPlayerSpawn },
                { "CJ_OnPlayerDisconnect",  &Native_CJ_OnPlayerDisconnect },
            };
            script.Register(kNatives, static_cast<int>(sizeof(kNatives) / sizeof(kNatives[0])));
        }

        void onAmxUnload(IPawnScript& script) override
        {
            m_scripts.erase(std::remove(m_scripts.begin(), m_scripts.end(), &script), m_scripts.end());
        }

        private:
        ICore* m_core = nullptr;
        IPawnComponent* m_pawn = nullptr;

        PlayerStateManager m_stateManager;
        PlayerStateSynchronizer m_synchronizer{ m_stateManager };
        ClientCapabilityManager m_capabilities;
        std::vector<IPawnScript*> m_scripts;

        static inline OmpCJComponent* s_instance = nullptr;

        // -----------------------------------------------------------------
        // Network RPC dispatch via IPlayer::sendRPC
        // Note: open.mp INetwork::sendRPC takes Span<uint8_t> length in BITS.
        // -----------------------------------------------------------------

        static void SendRpcImpl(int rpcId, std::uint16_t targetPlayerId, const std::uint8_t* data, std::size_t size)
        {
            if (!s_instance || !s_instance->m_core || !data || size == 0) return;

            auto* bytes = const_cast<std::uint8_t*>(data);
            const Span<std::uint8_t> bitSpan(bytes, size * 8);

            IPlayerPool& pool = s_instance->m_core->getPlayers();
            if (targetPlayerId == 0xFFFF)
            {
                for (IPlayer* player : pool.players())
                {
                    if (player)
                    {
                        player->sendRPC(rpcId, bitSpan, OrderingChannel_Reliable, false);
                    }
                }
                return;
            }

            if (IPlayer* target = pool.get(static_cast<int>(targetPlayerId)))
            {
                target->sendRPC(rpcId, bitSpan, OrderingChannel_Reliable, false);
            }
        }

        // -----------------------------------------------------------------
        // Helpers
        // -----------------------------------------------------------------

        void SynchronizePlayer(PlayerId targetId) const
        {
            std::vector<std::uint8_t> snapshot;
            m_stateManager.ForEachPlayer([&](PlayerId otherId, const character::PlayerCJState&)
            {
                if (m_synchronizer.BuildSnapshot(otherId, snapshot))
                {
                    ServerBroadcaster::SendSnapshotTo(targetId, otherId, snapshot);
                }
            });
        }

        void BroadcastSnapshot(PlayerId playerId) const
        {
            std::vector<std::uint8_t> snapshot;
            if (!m_synchronizer.BuildSnapshot(playerId, snapshot)) return;
            ServerBroadcaster::SendSnapshotToAll(playerId, snapshot);
        }

        void BroadcastDelta(PlayerId playerId)
        {
            const auto* pending = m_stateManager.FindPendingDelta(playerId);
            if (!pending) return;

            const std::uint32_t revision = pending->revision;
            std::vector<std::uint8_t> delta;
            if (!m_synchronizer.BuildDelta(playerId, delta)) return;

            ServerBroadcaster::SendDeltaToAll(playerId, delta);
            m_stateManager.AcknowledgePendingDelta(playerId, revision);
        }

        void DispatchAppearanceChanged(PlayerId playerId, character::ComponentSlot slot)
        {
            const auto scripts = m_scripts;
            for (IPawnScript* script : scripts)
            {
                if (!script || !script->IsLoaded()) continue;
                script->Call("OnCJAppearanceChanged", DefaultReturnValue_True, static_cast<cell>(playerId), static_cast<cell>(slot));
            }
        }

        void DispatchBodyChanged(PlayerId playerId)
        {
            const auto* state = m_stateManager.Find(playerId);
            if (!state) return;

            const auto scripts = m_scripts;
            for (IPawnScript* script : scripts)
            {
                if (!script || !script->IsLoaded()) continue;
                script->Call("OnCJBodyChanged", DefaultReturnValue_True, static_cast<cell>(playerId), state->body.fat, state->body.muscle);
            }
        }

        void DispatchCharacterReset(PlayerId playerId)
        {
            const auto scripts = m_scripts;
            for (IPawnScript* script : scripts)
            {
                if (!script || !script->IsLoaded()) continue;
                script->Call("OnCJCharacterReset", DefaultReturnValue_True, static_cast<cell>(playerId));
            }
        }

        static bool ReadString(IPawnScript* script, cell addr, char* buf, std::size_t maxLen)
        {
            if (!script || maxLen == 0) return false;
            cell* ptr = nullptr;
            if (script->GetAddr(addr, &ptr) != 0 || !ptr) return false;
            script->GetString(buf, ptr, false, maxLen);
            buf[maxLen - 1] = '\0';
            return true;
        }

        // -----------------------------------------------------------------
        // PAWN Natives
        // -----------------------------------------------------------------

        static cell AMX_NATIVE_CALL Native_CJ_SetComponent(AMX* amx, const cell* params)
        {
            if (!s_instance || !s_instance->m_pawn || params[0] < 4 * static_cast<cell>(sizeof(cell))) return 0;

            IPawnScript* script = s_instance->m_pawn->getScript(amx);
            const auto playerId = static_cast<PlayerId>(params[1]);
            const auto slot = static_cast<character::ComponentSlot>(params[2]);

            char texture[65]{};
            char model[65]{};
            if (!ReadString(script, params[3], texture, sizeof(texture))) return 0;
            if (!ReadString(script, params[4], model, sizeof(model))) return 0;

            character::ComponentItem item;
            item.textureName = texture;
            item.modelName = model;

            if (!s_instance->m_stateManager.Has(playerId) || !s_instance->m_stateManager.UpdateComponent(playerId, slot, item)) return 0;

            s_instance->BroadcastDelta(playerId);
            s_instance->DispatchAppearanceChanged(playerId, slot);
            return 1;
        }

        static cell AMX_NATIVE_CALL Native_CJ_ClearComponent(AMX* /*amx*/, const cell* params)
        {
            if (!s_instance || params[0] < 2 * static_cast<cell>(sizeof(cell))) return 0;

            const auto playerId = static_cast<PlayerId>(params[1]);
            const auto slot = static_cast<character::ComponentSlot>(params[2]);

            character::ComponentItem empty;
            empty.Clear();

            if (!s_instance->m_stateManager.UpdateComponent(playerId, slot, empty)) return 0;

            s_instance->BroadcastDelta(playerId);
            s_instance->DispatchAppearanceChanged(playerId, slot);
            return 1;
        }

        static cell AMX_NATIVE_CALL Native_CJ_GetComponent(AMX* amx, const cell* params)
        {
            if (!s_instance || !s_instance->m_pawn || params[0] < 6 * static_cast<cell>(sizeof(cell))) return 0;

            IPawnScript* script = s_instance->m_pawn->getScript(amx);
            if (!script || params[2] < 0 || static_cast<std::size_t>(params[2]) >= character::kComponentCount || params[4] <= 0 || params[6] <= 0) return 0;

            const auto playerId = static_cast<PlayerId>(params[1]);
            const auto slot = static_cast<character::ComponentSlot>(params[2]);
            const auto* state = s_instance->m_stateManager.Find(playerId);
            if (!state) return 0;

            const auto& comp = state->appearance.Get(slot);
            if (!comp.IsEquipped()) return 0;

            cell* textureAddr = nullptr;
            if (script->GetAddr(params[3], &textureAddr) == 0 && textureAddr)
            {
                script->SetString(textureAddr, comp.textureName, false, false, static_cast<size_t>(params[4]));
            }

            cell* modelAddr = nullptr;
            if (script->GetAddr(params[5], &modelAddr) == 0 && modelAddr)
            {
                script->SetString(modelAddr, comp.modelName, false, false, static_cast<size_t>(params[6]));
            }
            return 1;
        }

        static cell AMX_NATIVE_CALL Native_CJ_IsComponentEquipped(AMX* /*amx*/, const cell* params)
        {
            if (!s_instance || params[0] < 2 * static_cast<cell>(sizeof(cell)) || params[2] < 0 || static_cast<std::size_t>(params[2]) >= character::kComponentCount) return 0;

            const auto playerId = static_cast<PlayerId>(params[1]);
            const auto slot = static_cast<character::ComponentSlot>(params[2]);
            const auto* state = s_instance->m_stateManager.Find(playerId);
            if (!state) return 0;

            return state->appearance.Get(slot).IsEquipped() ? 1 : 0;
        }

        static cell AMX_NATIVE_CALL Native_CJ_ResetAppearance(AMX* /*amx*/, const cell* params)
        {
            if (!s_instance || params[0] < static_cast<cell>(sizeof(cell))) return 0;

            const auto playerId = static_cast<PlayerId>(params[1]);
            const auto* state = s_instance->m_stateManager.Find(playerId);
            if (!state) return 0;

            std::vector<character::ComponentSlot> changedSlots;
            for (std::size_t i = 0; i < character::kComponentCount; ++i)
            {
                const auto slot = static_cast<character::ComponentSlot>(i);
                if (state->appearance.Get(slot).IsEquipped()) changedSlots.push_back(slot);
            }

            if (!s_instance->m_stateManager.ResetAppearance(playerId)) return 0;

            s_instance->BroadcastDelta(playerId);
            for (const auto slot : changedSlots)
            {
                s_instance->DispatchAppearanceChanged(playerId, slot);
            }
            return 1;
        }

        static cell AMX_NATIVE_CALL Native_CJ_SetBody(AMX* /*amx*/, const cell* params)
        {
            if (!s_instance || params[0] < 3 * static_cast<cell>(sizeof(cell))) return 0;

            const auto playerId = static_cast<PlayerId>(params[1]);
            character::BodyState body;
            body.fat = amx_ctof(params[2]);
            body.muscle = amx_ctof(params[3]);

            if (!s_instance->m_stateManager.Has(playerId) || !s_instance->m_stateManager.UpdateBody(playerId, body)) return 0;

            s_instance->BroadcastDelta(playerId);
            s_instance->DispatchBodyChanged(playerId);
            return 1;
        }

        static cell AMX_NATIVE_CALL Native_CJ_SetFat(AMX* /*amx*/, const cell* params)
        {
            if (!s_instance || params[0] < 2 * static_cast<cell>(sizeof(cell))) return 0;

            const auto playerId = static_cast<PlayerId>(params[1]);
            const auto* state = s_instance->m_stateManager.Find(playerId);
            if (!state) return 0;

            character::BodyState body = state->body;
            body.fat = amx_ctof(params[2]);
            if (!s_instance->m_stateManager.UpdateBody(playerId, body)) return 0;

            s_instance->BroadcastDelta(playerId);
            s_instance->DispatchBodyChanged(playerId);
            return 1;
        }

        static cell AMX_NATIVE_CALL Native_CJ_SetMuscle(AMX* /*amx*/, const cell* params)
        {
            if (!s_instance || params[0] < 2 * static_cast<cell>(sizeof(cell))) return 0;

            const auto playerId = static_cast<PlayerId>(params[1]);
            const auto* state = s_instance->m_stateManager.Find(playerId);
            if (!state) return 0;

            character::BodyState body = state->body;
            body.muscle = amx_ctof(params[2]);
            if (!s_instance->m_stateManager.UpdateBody(playerId, body)) return 0;

            s_instance->BroadcastDelta(playerId);
            s_instance->DispatchBodyChanged(playerId);
            return 1;
        }

        static cell AMX_NATIVE_CALL Native_CJ_GetBody(AMX* amx, const cell* params)
        {
            if (!s_instance || !s_instance->m_pawn || params[0] < 3 * static_cast<cell>(sizeof(cell))) return 0;

            IPawnScript* script = s_instance->m_pawn->getScript(amx);
            if (!script) return 0;

            const auto playerId = static_cast<PlayerId>(params[1]);
            const auto* state = s_instance->m_stateManager.Find(playerId);
            if (!state) return 0;

            cell* fatAddr = nullptr;
            cell* muscleAddr = nullptr;
            if (script->GetAddr(params[2], &fatAddr) == 0 && fatAddr)
            {
                *fatAddr = amx_ftoc(state->body.fat);
            }
            if (script->GetAddr(params[3], &muscleAddr) == 0 && muscleAddr)
            {
                *muscleAddr = amx_ftoc(state->body.muscle);
            }

            return 1;
        }

        static cell AMX_NATIVE_CALL Native_CJ_ResetBody(AMX* /*amx*/, const cell* params)
        {
            if (!s_instance || params[0] < static_cast<cell>(sizeof(cell))) return 0;

            const auto playerId = static_cast<PlayerId>(params[1]);
            if (!s_instance->m_stateManager.ResetBody(playerId)) return 0;

            s_instance->BroadcastDelta(playerId);
            s_instance->DispatchBodyChanged(playerId);
            return 1;
        }

        static cell AMX_NATIVE_CALL Native_CJ_ResetCharacter(AMX* /*amx*/, const cell* params)
        {
            if (!s_instance || params[0] < static_cast<cell>(sizeof(cell))) return 0;

            const auto playerId = static_cast<PlayerId>(params[1]);
            if (!s_instance->m_stateManager.ResetCharacter(playerId)) return 0;

            s_instance->BroadcastDelta(playerId);
            s_instance->DispatchCharacterReset(playerId);
            return 1;
        }

        static cell AMX_NATIVE_CALL Native_CJ_GetRevision(AMX* /*amx*/, const cell* params)
        {
            if (!s_instance || params[0] < static_cast<cell>(sizeof(cell))) return -1;

            const auto playerId = static_cast<PlayerId>(params[1]);
            const auto* state = s_instance->m_stateManager.Find(playerId);
            if (!state) return -1;

            return static_cast<cell>(state->revision);
        }

        static cell AMX_NATIVE_CALL Native_CJ_RefreshPlayer(AMX* /*amx*/, const cell* params)
        {
            if (!s_instance || params[0] < static_cast<cell>(sizeof(cell))) return 0;

            const auto playerId = static_cast<PlayerId>(params[1]);
            if (!s_instance->m_stateManager.Has(playerId)) return 0;

            s_instance->BroadcastSnapshot(playerId);
            return 1;
        }

        static cell AMX_NATIVE_CALL Native_CJ_IsClientConnected(AMX*, const cell* params)
        {
            if (!s_instance || params[0] < static_cast<cell>(sizeof(cell))) return 0;
            const auto* capability = s_instance->m_capabilities.Find(static_cast<PlayerId>(params[1]));
            return capability && capability->connected ? 1 : 0;
        }

        static cell AMX_NATIVE_CALL Native_CJ_IsClientCompatible(AMX*, const cell* params)
        {
            if (!s_instance || params[0] < static_cast<cell>(sizeof(cell))) return 0;
            const auto* capability = s_instance->m_capabilities.Find(static_cast<PlayerId>(params[1]));
            return capability && capability->IsCompatible() ? 1 : 0;
        }

        static cell AMX_NATIVE_CALL Native_CJ_GetClientProtocol(AMX*, const cell* params)
        {
            if (!s_instance || params[0] < static_cast<cell>(sizeof(cell))) return -1;
            const auto* capability = s_instance->m_capabilities.Find(static_cast<PlayerId>(params[1]));
            return capability && capability->connected ? static_cast<cell>(capability->protocol) : -1;
        }

        static cell AMX_NATIVE_CALL Native_CJ_GetClientVersion(AMX* amx, const cell* params)
        {
            if (!s_instance || !s_instance->m_pawn || params[0] < 4 * static_cast<cell>(sizeof(cell))) return 0;
            const auto* capability = s_instance->m_capabilities.Find(static_cast<PlayerId>(params[1]));
            if (!capability || !capability->connected) return 0;

            IPawnScript* script = s_instance->m_pawn->getScript(amx);
            if (!script) return 0;
            cell* outputs[3]{};
            for (int i = 0; i < 3; ++i)
            {
                if (script->GetAddr(params[2 + i], &outputs[i]) != 0 || !outputs[i]) return 0;
            }

            *outputs[0] = capability->major;
            *outputs[1] = capability->minor;
            *outputs[2] = capability->patch;
            return 1;
        }

        static cell AMX_NATIVE_CALL Native_CJ_OnPlayerConnect(AMX* /*amx*/, const cell* params)
        {
            if (!s_instance || params[0] < static_cast<cell>(sizeof(cell))) return 0;

            const auto playerId = static_cast<PlayerId>(params[1]);
            s_instance->m_stateManager.Connect(playerId);
            return 1;
        }

        static cell AMX_NATIVE_CALL Native_CJ_OnPlayerSpawn(AMX* /*amx*/, const cell* params)
        {
            if (!s_instance || params[0] < static_cast<cell>(sizeof(cell))) return 0;

            const auto playerId = static_cast<PlayerId>(params[1]);
            if (!s_instance->m_stateManager.Has(playerId)) return 0;
            s_instance->SynchronizePlayer(playerId);
            s_instance->BroadcastSnapshot(playerId);
            return 1;
        }

        static cell AMX_NATIVE_CALL Native_CJ_OnPlayerDisconnect(AMX* /*amx*/, const cell* params)
        {
            if (!s_instance || params[0] < static_cast<cell>(sizeof(cell))) return 0;

            const auto playerId = static_cast<PlayerId>(params[1]);
            s_instance->m_stateManager.Disconnect(playerId);
            return 1;
        }
    };
} // namespace samp_cj::server::omp

COMPONENT_ENTRY_POINT()
{
    return new samp_cj::server::omp::OmpCJComponent();
}
