
#define _WIN32_WINNT 0x0601

#include <cmath>
#include <cstdint>
#include <cstring>

#include <Windows.h>
#include <TlHelp32.h>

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
            ClientDebugLog::Write(
                "ASI LOADED | PID=%lu",
                GetCurrentProcessId());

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
        bool m_localPedDebugLogged = false;
        bool m_remotePedDebugLogged = false;

        std::uint32_t m_remotePedDebugCounter = 0;
        std::uint32_t m_bodyStatsMonitorCounter = 0;

        bool m_localBodyStatsLogged = false;
        bool m_remoteBodyStatsLogged = false;

        bool m_f9WasDown = false;
        bool m_f10WasDown = false;

        float m_lastLocalFat = 0.0f;
        float m_lastLocalMuscle = 0.0f;

        float m_lastRemoteFat = 0.0f;
        float m_lastRemoteMuscle = 0.0f;

    private:
        // ---------------------------------------------------------
        // Process callback
        // ---------------------------------------------------------

        void OnProcessScripts()
        {
            ++m_processScriptsCount;

            HandleDebugHotkeys();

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

        // ---------------------------------------------------------
        // Memory helpers
        // ---------------------------------------------------------

        static bool IsMemoryRangeAccessible(
            const void *address,
            std::size_t size,
            bool writable)
        {
            if (!address || size == 0)
                return false;

            const std::uintptr_t start =
                reinterpret_cast<std::uintptr_t>(address);

            if (start > UINTPTR_MAX - size)
                return false;

            std::uintptr_t cursor = start;
            std::size_t remaining = size;

            while (remaining > 0)
            {
                MEMORY_BASIC_INFORMATION mbi{};

                if (VirtualQuery(
                        reinterpret_cast<const void *>(cursor),
                        &mbi,
                        sizeof(mbi)) != sizeof(mbi))
                {
                    return false;
                }

                if (mbi.State != MEM_COMMIT)
                    return false;

                if ((mbi.Protect & PAGE_GUARD) != 0 ||
                    (mbi.Protect & PAGE_NOACCESS) != 0)
                {
                    return false;
                }

                const DWORD protection = mbi.Protect & 0xFF;

                bool allowed = false;

                if (writable)
                {
                    allowed =
                        protection == PAGE_READWRITE ||
                        protection == PAGE_WRITECOPY ||
                        protection == PAGE_EXECUTE_READWRITE ||
                        protection == PAGE_EXECUTE_WRITECOPY;
                }
                else
                {
                    allowed =
                        protection == PAGE_READONLY ||
                        protection == PAGE_READWRITE ||
                        protection == PAGE_WRITECOPY ||
                        protection == PAGE_EXECUTE_READ ||
                        protection == PAGE_EXECUTE_READWRITE ||
                        protection == PAGE_EXECUTE_WRITECOPY;
                }

                if (!allowed)
                    return false;

                const std::uintptr_t regionStart =
                    reinterpret_cast<std::uintptr_t>(mbi.BaseAddress);

                if (mbi.RegionSize > UINTPTR_MAX - regionStart)
                    return false;

                const std::uintptr_t regionEnd =
                    regionStart + mbi.RegionSize;

                if (cursor < regionStart || cursor >= regionEnd)
                    return false;

                const std::size_t available =
                    static_cast<std::size_t>(regionEnd - cursor);

                if (available >= remaining)
                    return true;

                remaining -= available;
                cursor += available;
            }

            return true;
        }

        static bool TryReadPointer(
            const void *address,
            void *&result)
        {
            result = nullptr;

            if (!IsMemoryRangeAccessible(
                    address,
                    sizeof(void *),
                    false))
            {
                return false;
            }

            std::memcpy(
                &result,
                address,
                sizeof(void *));

            return true;
        }

        // ---------------------------------------------------------
        // Local CJ clothes descriptor
        // ---------------------------------------------------------

        void *GetLocalCJClothesDesc()
        {
            // Adapter đã kiểm tra model ID == 0.
            void *gamePed = m_sampApi.GetLocalCJPed();

            if (!gamePed)
                return nullptr;

            // GTA CPed + 0x480 -> CPlayerData*
            auto *pedDataAddress =
                static_cast<std::uint8_t *>(gamePed) + 0x480;

            void *playerData = nullptr;

            if (!TryReadPointer(
                    pedDataAddress,
                    playerData))
            {
                return nullptr;
            }

            if (!playerData)
                return nullptr;

            // CPlayerData + 0x04 -> CPedClothesDesc*
            auto *descAddress =
                static_cast<std::uint8_t *>(playerData) + 0x04;

            void *clothesDesc = nullptr;

            if (!TryReadPointer(
                    descAddress,
                    clothesDesc))
            {
                return nullptr;
            }

            if (!clothesDesc)
                return nullptr;

            // Descriptor phải đọc được ít nhất đến offset 0x74.
            if (!IsMemoryRangeAccessible(
                    clothesDesc,
                    0x78,
                    false))
            {
                return nullptr;
            }

            return clothesDesc;
        }

        bool TryReadLocalBodyStats(
            void *clothesDesc,
            float &fat,
            float &muscle)
        {
            fat = 0.0f;
            muscle = 0.0f;

            if (!clothesDesc)
                return false;

            auto *data =
                static_cast<std::uint8_t *>(clothesDesc);

            const void *fatAddress = data + 0x70;
            const void *muscleAddress = data + 0x74;

            if (!IsMemoryRangeAccessible(
                    fatAddress,
                    sizeof(float),
                    false))
            {
                return false;
            }

            if (!IsMemoryRangeAccessible(
                    muscleAddress,
                    sizeof(float),
                    false))
            {
                return false;
            }

            std::memcpy(
                &fat,
                fatAddress,
                sizeof(float));

            std::memcpy(
                &muscle,
                muscleAddress,
                sizeof(float));

            if (!std::isfinite(fat) ||
                !std::isfinite(muscle))
            {
                return false;
            }

            return fat >= 0.0f &&
                   fat <= 1000.0f &&
                   muscle >= 0.0f &&
                   muscle <= 1000.0f;
        }

        bool TryWriteLocalBodyStats(
            void *clothesDesc,
            float fat,
            float muscle)
        {
            if (!clothesDesc)
                return false;

            if (!std::isfinite(fat) ||
                !std::isfinite(muscle))
            {
                return false;
            }

            if (fat < 0.0f || fat > 1000.0f ||
                muscle < 0.0f || muscle > 1000.0f)
            {
                return false;
            }

            auto *data =
                static_cast<std::uint8_t *>(clothesDesc);

            void *fatAddress = data + 0x70;
            void *muscleAddress = data + 0x74;

            if (!IsMemoryRangeAccessible(
                    fatAddress,
                    sizeof(float),
                    true))
            {
                return false;
            }

            if (!IsMemoryRangeAccessible(
                    muscleAddress,
                    sizeof(float),
                    true))
            {
                return false;
            }

            std::memcpy(
                fatAddress,
                &fat,
                sizeof(float));

            std::memcpy(
                muscleAddress,
                &muscle,
                sizeof(float));

            return true;
        }

        // ---------------------------------------------------------
        // Debug hotkeys
        // ---------------------------------------------------------

        void HandleDebugHotkeys()
        {
            const bool f9Down =
                (GetAsyncKeyState(VK_F9) & 0x8000) != 0;

            const bool f10Down =
                (GetAsyncKeyState(VK_F10) & 0x8000) != 0;

            if (m_adapterInitialized)
            {
                if (f9Down && !m_f9WasDown)
                    ToggleLocalBodyStat(true);

                if (f10Down && !m_f10WasDown)
                    ToggleLocalBodyStat(false);
            }

            m_f9WasDown = f9Down;
            m_f10WasDown = f10Down;
        }

        void ToggleLocalBodyStat(bool toggleFat)
        {
            void *clothesDesc = GetLocalCJClothesDesc();

            if (!clothesDesc)
            {
                ClientDebugLog::Write(
                    "DEBUG HOTKEY FAILED | key=%s | local CJ descriptor unavailable",
                    toggleFat ? "F9" : "F10");

                return;
            }

            float fat = 0.0f;
            float muscle = 0.0f;

            if (!TryReadLocalBodyStats(
                    clothesDesc,
                    fat,
                    muscle))
            {
                ClientDebugLog::Write(
                    "DEBUG HOTKEY FAILED | key=%s | cannot read body stats",
                    toggleFat ? "F9" : "F10");

                return;
            }

            if (toggleFat)
                fat = fat >= 500.0f ? 0.0f : 1000.0f;
            else
                muscle = muscle >= 500.0f ? 0.0f : 1000.0f;

            if (!TryWriteLocalBodyStats(
                    clothesDesc,
                    fat,
                    muscle))
            {
                ClientDebugLog::Write(
                    "DEBUG HOTKEY FAILED | key=%s | descriptor write failed",
                    toggleFat ? "F9" : "F10");

                return;
            }

            // Monitor sẽ ghi nhận thay đổi ở lần kiểm tra tiếp theo.
            m_localBodyStatsLogged = false;

            ClientDebugLog::Write(
                "DEBUG HOTKEY APPLIED | PID=%lu key=%s fat=%.2f muscle=%.2f",
                GetCurrentProcessId(),
                toggleFat ? "F9" : "F10",
                fat,
                muscle);
        }

        // ---------------------------------------------------------
        // Body stats monitor
        // ---------------------------------------------------------

        void MonitorBodyStats()
        {
            constexpr float kEpsilon = 0.01f;

            // Local ped
            float localFat = 0.0f;
            float localMuscle = 0.0f;

            if (m_sampApi.TryReadLocalBodyStats(
                    localFat,
                    localMuscle))
            {
                const bool changed =
                    !m_localBodyStatsLogged ||
                    std::fabs(localFat - m_lastLocalFat) > kEpsilon ||
                    std::fabs(localMuscle - m_lastLocalMuscle) > kEpsilon;

                if (changed)
                {
                    ClientDebugLog::Write(
                        "LOCAL BODY STATS | PID=%lu fat=%.2f muscle=%.2f",
                        GetCurrentProcessId(),
                        localFat,
                        localMuscle);

                    m_lastLocalFat = localFat;
                    m_lastLocalMuscle = localMuscle;
                    m_localBodyStatsLogged = true;
                }
            }
            else
            {
                m_localBodyStatsLogged = false;
            }

            // Resolve the other player ID
            std::uint16_t localPlayerId = 0;

            if (!m_sampApi.GetLocalPlayerId(localPlayerId))
                return;

            std::uint16_t remotePlayerId = 0;

            if (localPlayerId == 0)
                remotePlayerId = 1;
            else if (localPlayerId == 1)
                remotePlayerId = 0;
            else
                return;

            // Remote ped
            float remoteFat = 0.0f;
            float remoteMuscle = 0.0f;

            if (m_sampApi.TryReadRemoteBodyStats(
                    remotePlayerId,
                    remoteFat,
                    remoteMuscle))
            {
                const bool changed =
                    !m_remoteBodyStatsLogged ||
                    std::fabs(remoteFat - m_lastRemoteFat) > kEpsilon ||
                    std::fabs(remoteMuscle - m_lastRemoteMuscle) > kEpsilon;

                if (changed)
                {
                    ClientDebugLog::Write(
                        "REMOTE BODY STATS | PID=%lu playerId=%u fat=%.2f muscle=%.2f",
                        GetCurrentProcessId(),
                        remotePlayerId,
                        remoteFat,
                        remoteMuscle);

                    m_lastRemoteFat = remoteFat;
                    m_lastRemoteMuscle = remoteMuscle;
                    m_remoteBodyStatsLogged = true;
                }
            }
            else
            {
                m_remoteBodyStatsLogged = false;
            }
        }

        // ---------------------------------------------------------
        // SA-MP module detection
        // ---------------------------------------------------------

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

        // ---------------------------------------------------------
        // SA-MP connection probe
        // ---------------------------------------------------------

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

            if (++m_bodyStatsMonitorCounter >= 8)
            {
                m_bodyStatsMonitorCounter = 0;
                MonitorBodyStats();
            }
        }

        // ---------------------------------------------------------
        // Module enumeration
        // ---------------------------------------------------------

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

            ClientDebugLog::Write(
                "========== MODULE SCAN ==========");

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

                        if (GetModuleFileNameA(
                                module,
                                modulePath,
                                MAX_PATH))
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
                        SampVersionDetector::GetVersionName(
                            info.version));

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

            ClientDebugLog::Write(
                "========== END MODULE SCAN ==========");

            CloseHandle(snapshot);

            return found;
        }
    };
}

samp_cj::client::Main gInstance;
