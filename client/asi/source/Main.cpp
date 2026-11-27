
#define _WIN32_WINNT 0x0601

#include <Windows.h>
#include <TlHelp32.h>

#include <cstdint>
#include <cstring>

#include <plugin.h>

#include "ClientDebugLog.h"
#include "samp/SampApiAdapter.h"
#include "samp/SampVersionDetector.h"

namespace samp_cj::client
{
    struct SampModuleInfo
    {
        HMODULE module = nullptr;
        SampVersion version = SampVersion::Unknown;
        char name[64]{};
    };

    class Main
    {
    public:
        Main()
        {
            ClientDebugLog::Write("ASI LOADED");

            ClientDebugLog::Write(
                "GTA version ID: %u",
                plugin::GetGameVersion());

            plugin::Events::processScriptsEvent += [this]()
            {
                OnProcessScripts();
            };

            ClientDebugLog::Write(
                "processScriptsEvent registered");
        }

    private:
        SampApiAdapter m_sampApi{};

        SampModuleInfo m_sampModule{};

        std::uint32_t m_processScriptsCount = 0;
        std::uint32_t m_probeCounter = 0;
        std::uint32_t m_scanCount = 0;

        bool m_moduleDetected = false;
        bool m_adapterInitialized = false;
        bool m_netGameDetected = false;
        bool m_playerPoolDetected = false;
        bool m_localPlayerDetected = false;

    private:
        void OnProcessScripts()
        {
            ++m_processScriptsCount;
            ++m_probeCounter;

            // Chưa tìm thấy SA-MP: kiểm tra mỗi 30 callback.
            if (!m_moduleDetected)
            {
                if (m_probeCounter < 30)
                    return;

                m_probeCounter = 0;
                ScanSampModules();
                return;
            }

            // Đã tìm thấy DLL nhưng Adapter chưa khởi tạo được.
            if (!m_adapterInitialized)
                return;

            // Adapter đã sẵn sàng: kiểm tra connection mỗi 15 callback.
            if (m_probeCounter < 15)
                return;

            m_probeCounter = 0;
            ProbeSampConnection();
        }

        void ScanSampModules()
        {
            ++m_scanCount;

            SampModuleInfo found{};

            if (!FindSampModule(found))
            {
                if (m_scanCount == 1 || m_scanCount % 10 == 0)
                {
                    ClientDebugLog::Write(
                        "SA-MP module not found. Scan=%u",
                        m_scanCount);
                }

                return;
            }

            m_sampModule = found;
            m_moduleDetected = true;

            ClientDebugLog::Write(
                "================================");

            ClientDebugLog::Write(
                "SA-MP MODULE FOUND");

            ClientDebugLog::Write(
                "Module name: %s",
                m_sampModule.name);

            ClientDebugLog::Write(
                "Module base: %p",
                m_sampModule.module);

            ClientDebugLog::Write(
                "Version: %s",
                SampVersionDetector::GetVersionName(
                    m_sampModule.version));

            InitializeSampApi();
        }

        void InitializeSampApi()
        {
            ClientDebugLog::Write(
                "Initializing SampApiAdapter...");

            if (!m_sampApi.Initialize(
                    m_sampModule.module,
                    m_sampModule.version))
            {
                ClientDebugLog::Write(
                    "SampApiAdapter initialization FAILED");

                return;
            }

            m_adapterInitialized = true;

            ClientDebugLog::Write(
                "SampApiAdapter initialization SUCCESS");

            ClientDebugLog::Write(
                "SA-MP module base: %p",
                m_sampModule.module);
        }

        void ProbeSampConnection()
        {
            // Stage 1: CNetGame
            void *netGame = m_sampApi.GetNetGame();

            if (!netGame)
            {
                if (!m_netGameDetected)
                {
                    ClientDebugLog::Write(
                        "Waiting for CNetGame...");
                }

                return;
            }

            if (!m_netGameDetected)
            {
                m_netGameDetected = true;

                ClientDebugLog::Write(
                    "CNetGame FOUND: %p",
                    netGame);
            }

            // Stage 2: CPlayerPool
            void *playerPool = m_sampApi.GetPlayerPool();

            if (!playerPool)
            {
                if (!m_playerPoolDetected)
                {
                    ClientDebugLog::Write(
                        "Waiting for CPlayerPool...");
                }

                return;
            }

            if (!m_playerPoolDetected)
            {
                m_playerPoolDetected = true;

                ClientDebugLog::Write(
                    "CPlayerPool FOUND: %p",
                    playerPool);
            }

            // Stage 3: CLocalPlayer
            void *localPlayer = m_sampApi.GetLocalPlayer();

            if (!localPlayer)
            {
                if (!m_localPlayerDetected)
                {
                    ClientDebugLog::Write(
                        "Waiting for CLocalPlayer...");
                }

                return;
            }

            if (!m_localPlayerDetected)
            {
                m_localPlayerDetected = true;

                ClientDebugLog::Write(
                    "CLocalPlayer FOUND: %p",
                    localPlayer);

                ClientDebugLog::Write(
                    "================================");

                ClientDebugLog::Write(
                    "SA-MP CONNECTION SUCCESS");
            }
        }

        static bool FindSampModule(SampModuleInfo &result)
        {
            HANDLE snapshot = CreateToolhelp32Snapshot(
                TH32CS_SNAPMODULE | TH32CS_SNAPMODULE32,
                GetCurrentProcessId());

            if (snapshot == INVALID_HANDLE_VALUE)
            {
                ClientDebugLog::Write(
                    "CreateToolhelp32Snapshot failed: %lu",
                    GetLastError());
                return false;
            }

            MODULEENTRY32 entry{};
            entry.dwSize = sizeof(entry);

            bool found = false;

            ClientDebugLog::Write("========== MODULE SCAN ==========");

            if (Module32First(snapshot, &entry))
            {
                do
                {
                    HMODULE module = entry.hModule;

                    if (!module)
                        continue;

                    if (_stricmp(entry.szModule, "samp.dll") == 0)
                    {
                        char modulePath[MAX_PATH]{};

                        if (GetModuleFileNameA(module, modulePath, MAX_PATH))
                        {
                            ClientDebugLog::Write(
                                "[samp-cj] Loaded samp.dll path: %s",
                                modulePath);
                        }
                    }

                    SampVersionInfo info =
                        SampVersionDetector::DetectInfo(module);

                    ClientDebugLog::Write(
                        "Module: %s | Base: %p | Timestamp: 0x%08lX | ImageSize: 0x%08lX | Version: %s",
                        entry.szModule,
                        module,
                        info.timeDateStamp,
                        info.sizeOfImage,
                        SampVersionDetector::GetVersionName(info.version));

                    if (info.version == SampVersion::Unknown)
                        continue;

                    result.module = module;
                    result.version = info.version;

                    strcpy_s(
                        result.name,
                        sizeof(result.name),
                        entry.szModule);

                    found = true;
                    break;

                } while (Module32Next(snapshot, &entry));
            }
            else
            {
                ClientDebugLog::Write(
                    "Module32First failed: %lu",
                    GetLastError());
            }

            ClientDebugLog::Write("========== END MODULE SCAN ==========");

            CloseHandle(snapshot);

            return found;
        }
    };
}

samp_cj::client::Main gInstance;
