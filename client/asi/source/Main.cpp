
#define _WIN32_WINNT 0x0601

#include <cstdint>
#include <fstream>
#include <memory>
#include <sstream>
#include <unordered_map>

#include <Windows.h>
#include <TlHelp32.h>

#include <plugin.h>

#include "samp/SampApiAdapter.h"
#include "samp/SampVersionDetector.h"

#include "character/PluginSdkPedAppearanceBackend.h"
#include "network/CJNetworkReceiver.h"

#include "samp_cj/client/ClientPlayerStateManager.h"
#include "samp_cj/client/ClientPedApplier.h"

namespace samp_cj::client
{
    inline void LogClientEvent(const char* message)
    {
        std::ofstream log("samp-cj.log", std::ios::app);
        if (log) log << message << '\n';
    }

    inline void LogClientState(PlayerId playerId, const character::PlayerCJState& state, void* ped)
    {
        std::ostringstream message;
        message << "apply player=" << playerId
            << " revision=" << state.revision
            << " ped=" << ped
            << " torso=" << state.appearance.Get(character::ComponentSlot::Torso).textureName.c_str()
            << '/' << state.appearance.Get(character::ComponentSlot::Torso).modelName.c_str()
            << " fat=" << state.body.fat
            << " muscle=" << state.body.muscle;
        LogClientEvent(message.str().c_str());
    }

    struct SampModuleInfo
    {
        HMODULE module = nullptr;
        SampVersion version = SampVersion::Unknown;
    };

    class Main
    {
        public:
        Main()
        {
            plugin::Events::processScriptsEvent += [this]()
            {
                OnProcessScripts();
            };
        }

        private:
        // ---- SA-MP detection ----
        SampApiAdapter m_sampApi{};
        SampModuleInfo m_sampModule{};

        std::uint32_t m_probeCounter     = 0;
        bool m_adapterInitialized = false;
        bool m_wasConnected = false;
        void* m_lastNetGame = nullptr;
        void* m_lastRakClient = nullptr;

        struct AppliedPedState
        {
            void* ped = nullptr;
            void* rwObject = nullptr;
            std::uint32_t revision = 0;
            std::uint32_t verifyFrames = 0;
            bool applied = false;
        };

        std::unordered_map<PlayerId, AppliedPedState> m_appliedStates;

        // ---- Core subsystems (created after SA-MP detected) ----
        std::unique_ptr<PluginSdkPedAppearanceBackend> m_backend;
        std::unique_ptr<ClientPedApplier> m_pedApplier;
        std::unique_ptr<ClientPlayerStateManager> m_stateManager;
        std::unique_ptr<CJNetworkReceiver> m_receiver;

        private:
        void OnProcessScripts()
        {
            ++m_probeCounter;

            if (!m_adapterInitialized)
            {
                if (m_probeCounter < 30) return;
                m_probeCounter = 0;
                ScanSampModules();
                return;
            }

            ProbeSampConnection();
            ProbePedStates();
        }

        // ---------------------------------------------------------
        // SA-MP module detection
        // ---------------------------------------------------------

        void ScanSampModules()
        {
            SampModuleInfo found{};
            if (!FindSampModule(found)) return;

            m_sampModule = found;
            InitializeSampApi();
        }

        void InitializeSampApi()
        {
            if (!m_sampApi.Initialize(m_sampModule.module, m_sampModule.version)) return;

            m_adapterInitialized = true;

            // Allocate subsystems now that we know the SAMP version.
            m_backend = std::make_unique<PluginSdkPedAppearanceBackend>(m_sampApi);
            m_pedApplier = std::make_unique<ClientPedApplier>(*m_backend);
            m_stateManager = std::make_unique<ClientPlayerStateManager>();
            m_receiver = std::make_unique<CJNetworkReceiver>(*m_stateManager);
            LogClientEvent("initialized");
        }

        // ---------------------------------------------------------
        // SA-MP connection probe
        // ---------------------------------------------------------

        void ProbeSampConnection()
        {
            void* netGame = m_sampApi.GetNetGame();
            const bool connected = netGame && m_sampApi.IsConnected();
            void* rakClient = netGame ? m_sampApi.GetRakClient() : nullptr;

            const bool transportChanged =
                netGame != m_lastNetGame ||
                rakClient != m_lastRakClient;
            const bool disconnected = m_wasConnected && !connected;

            if (transportChanged && m_receiver)
            {
                if (m_receiver->IsRegisteredTo(m_lastRakClient) && m_lastRakClient == rakClient)
                    m_receiver->Unregister();
                else
                    m_receiver->AbandonRegistration();
            }

            if (transportChanged || disconnected)
            {
                if (m_stateManager) m_stateManager->Clear();
                m_appliedStates.clear();
            }

            if (rakClient && m_receiver && !m_receiver->IsRegisteredTo(rakClient))
            {
                m_receiver->Register(rakClient);
                LogClientEvent("rpc registered");
            }

            m_lastNetGame = netGame;
            m_lastRakClient = rakClient;
            m_wasConnected = connected;
        }

        void ProbePedStates()
        {
            if (!m_wasConnected || !m_stateManager || !m_pedApplier) return;

            std::uint16_t localId = 0;
            const bool hasLocalId = m_sampApi.GetLocalPlayerId(localId);

            m_stateManager->ForEachState([&](PlayerId playerId, const character::PlayerCJState& state)
            {
                const bool isLocal = hasLocalId && playerId == static_cast<PlayerId>(localId);
                void* ped = isLocal
                    ? m_sampApi.GetLocalGamePed()
                    : m_sampApi.GetRemoteGamePed(static_cast<std::uint16_t>(playerId));

                auto& applied = m_appliedStates[playerId];
                if (!ped)
                {
                    applied.ped = nullptr;
                    applied.rwObject = nullptr;
                    applied.verifyFrames = 0;
                    applied.applied = false;
                    return;
                }

                void* rwObject = *reinterpret_cast<void**>(static_cast<std::uint8_t*>(ped) + 0x18);
                const bool stable = applied.applied && applied.ped == ped && applied.rwObject == rwObject && applied.revision == state.revision;
                if (stable && applied.verifyFrames == 0)
                    return;

                const PedHandle handle = isLocal ? PedHandle::Local() : PedHandle::Remote(playerId);
                if (m_pedApplier->Apply(handle, state) == PedApplyResult::Applied)
                {
                    LogClientState(playerId, state, ped);
                    applied.ped = ped;
                    applied.rwObject = *reinterpret_cast<void**>(static_cast<std::uint8_t*>(ped) + 0x18);
                    if (applied.revision != state.revision || applied.ped != ped)
                        applied.verifyFrames = 30;
                    else if (applied.verifyFrames > 0)
                        --applied.verifyFrames;

                    applied.revision = state.revision;
                    applied.applied = true;
                }
            });
        }

        // ---------------------------------------------------------
        // Module enumeration
        // ---------------------------------------------------------

        static bool FindSampModule(SampModuleInfo& result)
        {
            HANDLE snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPMODULE | TH32CS_SNAPMODULE32, GetCurrentProcessId());
            if (snapshot == INVALID_HANDLE_VALUE) return false;

            MODULEENTRY32 entry{};
            entry.dwSize = sizeof(entry);
            bool found = false;

            if (Module32First(snapshot, &entry))
            {
                do
                {
                    HMODULE module = entry.hModule;
                    if (!module) continue;

                    SampVersionInfo info = SampVersionDetector::DetectInfo(module);
                    if (info.version == SampVersion::Unknown) continue;

                    result.module  = module;
                    result.version = info.version;
                    found = true;
                    break;

                } while (Module32Next(snapshot, &entry));
            }
            CloseHandle(snapshot);
            return found;
        }
    };
} // namespace samp_cj::client

samp_cj::client::Main gInstance;
