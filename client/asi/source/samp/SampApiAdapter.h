
#pragma once

#include <cmath>
#include <cstring>
#include <cstdint>
#include <Windows.h>

#include "ClientDebugLog.h"
#include "ClientPedMemory.h"
#include "SampApiOffsets.h"

namespace samp_cj::client
{
    class SampApiAdapter
    {
    public:
        bool Initialize(HMODULE module, SampVersion version)
        {
            m_initialized = false;
            m_module = nullptr;
            m_netGameAddress = 0;
            m_offsets = {};

            if (module == nullptr)
                return false;

            if (!SampApiOffsetTable::Get(version, m_offsets))
                return false;

            m_module = module;

            m_netGameAddress =
                reinterpret_cast<std::uintptr_t>(module) +
                m_offsets.refNetGame;

            m_initialized = true;
            return true;
        }

        bool IsInitialized() const
        {
            return m_initialized;
        }

        void *GetNetGame() const
        {
            if (!m_initialized)
                return nullptr;

            auto **netGame =
                reinterpret_cast<void **>(m_netGameAddress);

            return *netGame;
        }

        void *GetPlayerPool() const
        {
            void *netGame = GetNetGame();

            if (netGame == nullptr)
                return nullptr;

            using Function = void *(__thiscall *)(void *);

            auto function =
                reinterpret_cast<Function>(
                    reinterpret_cast<std::uintptr_t>(m_module) + m_offsets.getPlayerPool);

            return function(netGame);
        }

        void *GetRemotePlayer(std::uint16_t playerId) const
        {
            void *playerPool = GetPlayerPool();

            if (playerPool == nullptr)
                return nullptr;

            using Function = void *(__thiscall *)(void *, std::uint16_t);

            auto function =
                reinterpret_cast<Function>(
                    reinterpret_cast<std::uintptr_t>(m_module) + m_offsets.getPlayer);

            return function(playerPool, playerId);
        }

        void *GetLocalPlayer() const
        {
            void *playerPool = GetPlayerPool();

            if (playerPool == nullptr)
                return nullptr;

            using Function = void *(__thiscall *)(void *);

            auto function =
                reinterpret_cast<Function>(
                    reinterpret_cast<std::uintptr_t>(m_module) + m_offsets.getLocalPlayer);

            return function(playerPool);
        }

        void *GetRemoteSampPed(std::uint16_t playerId) const
        {
            void *remotePlayer = GetRemotePlayer(playerId);
            if (!remotePlayer)
                return nullptr;

            return ReadPedPointer(remotePlayer, m_offsets.remotePed);
        }

        void *GetLocalSampPed() const
        {
            void *localPlayer = GetLocalPlayer();
            if (!localPlayer)
                return nullptr;

            return ReadPedPointer(localPlayer, m_offsets.localPed);
        }

        void *GetRemoteGamePed(std::uint16_t playerId) const
        {
            void *sampPed = GetRemoteSampPed(playerId);
            if (!sampPed)
                return nullptr;

            return ReadPedPointer(sampPed, m_offsets.gamePed);
        }

        void *GetLocalGamePed() const
        {
            void *sampPed = GetLocalSampPed();
            if (!sampPed)
                return nullptr;

            return ReadPedPointer(sampPed, m_offsets.gamePed);
        }

        void *GetRemoteCJPed(std::uint16_t playerId) const
        {
            void *ped = GetRemoteGamePed(playerId);
            return IsCJPed(ped) ? ped : nullptr;
        }

        void *GetLocalCJPed() const
        {
            void *ped = GetLocalGamePed();
            return IsCJPed(ped) ? ped : nullptr;
        }

        void *GetPedClothesDesc(const void *ped) const
        {
            constexpr std::uintptr_t kPlayerDataOffset = 0x480;
            constexpr std::uintptr_t kClothesDescOffset = 0x004;
            constexpr std::size_t kClothesDescSize = 0x78;

            if (!ped)
                return nullptr;

            // CPed::m_pPlayerData
            const auto *playerDataAddress =
                reinterpret_cast<const std::uint8_t *>(ped) + kPlayerDataOffset;

            if (!IsMemoryReadable(playerDataAddress, sizeof(void *)))
                return nullptr;

            void *playerData = nullptr;
            std::memcpy(
                &playerData,
                playerDataAddress,
                sizeof(playerData));

            if (!playerData)
                return nullptr;

            // CPlayerData::m_pPedClothesDesc
            const auto *clothesDescAddress =
                static_cast<const std::uint8_t *>(playerData) + kClothesDescOffset;

            if (!IsMemoryReadable(clothesDescAddress, sizeof(void *)))
                return nullptr;

            void *clothesDesc = nullptr;
            std::memcpy(
                &clothesDesc,
                clothesDescAddress,
                sizeof(clothesDesc));

            if (!clothesDesc)
                return nullptr;

            if (!IsMemoryReadable(clothesDesc, kClothesDescSize))
                return nullptr;

            return clothesDesc;
        }

        void *GetRemoteCJPedClothesDesc(std::uint16_t playerId) const
        {
            void *ped = GetRemoteCJPed(playerId);

            return GetPedClothesDesc(ped);
        }

        void *GetLocalCJPedClothesDesc() const
        {
            void *ped = GetLocalCJPed();

            return GetPedClothesDesc(ped);
        }

        void DebugPedClothesDesc(const char *label, const void *ped) const
        {
            if (!ped)
            {
                ClientDebugLog::Write("%s: game ped = nullptr", label);
                return;
            }

            void *playerData = nullptr;
            void *clothesDesc = nullptr;

            constexpr uintptr_t kPlayerDataOffset = 0x480;
            constexpr uintptr_t kClothesDescOffset = 0x004;

            const auto *pedBytes = static_cast<const std::uint8_t *>(ped);

            if (!IsMemoryReadable(
                    pedBytes + kPlayerDataOffset,
                    sizeof(playerData)))
            {
                ClientDebugLog::Write("%s: player data field unreadable", label);
                return;
            }

            memcpy(&playerData, pedBytes + kPlayerDataOffset, sizeof(playerData));

            if (!playerData)
            {
                ClientDebugLog::Write("%s: playerData = nullptr", label);
                return;
            }

            const auto *playerDataBytes =
                static_cast<const std::uint8_t *>(playerData);

            if (!IsMemoryReadable(
                    playerDataBytes + kClothesDescOffset,
                    sizeof(clothesDesc)))
            {
                ClientDebugLog::Write("%s: clothes desc field unreadable", label);
                return;
            }

            memcpy(
                &clothesDesc,
                playerDataBytes + kClothesDescOffset,
                sizeof(clothesDesc));

            if (!clothesDesc)
            {
                ClientDebugLog::Write("%s: clothesDesc = nullptr", label);
                return;
            }

            std::uint16_t fat = 0;
            std::uint16_t muscle = 0;

            if (!ClientPedMemory::ReadBodyStats(clothesDesc, fat, muscle))
            {
                ClientDebugLog::Write("%s: invalid body stats", label);
                return;
            }

            ClientDebugLog::Write(
                "%s: SUCCESS ped=%p playerData=%p clothesDesc=%p fat=%u muscle=%u",
                label,
                ped,
                playerData,
                clothesDesc,
                fat,
                muscle);
        }

        bool DebugLocalPed() const
        {
            void *localPlayer = GetLocalPlayer();

            if (!localPlayer)
                return false;

            void *sampPed = ReadPedPointer(
                localPlayer,
                m_offsets.localPed);

            if (!sampPed)
                return false;

            void *gamePed = ReadPedPointer(
                sampPed,
                m_offsets.gamePed);

            if (!gamePed)
                return false;

            constexpr std::uintptr_t kModelIndexOffset = 0x22;

            const auto *modelAddress =
                static_cast<const std::uint8_t *>(gamePed) +
                kModelIndexOffset;

            if (!IsMemoryReadable(
                    modelAddress,
                    sizeof(std::uint16_t)))
            {
                return false;
            }

            std::uint16_t modelIndex = 0;

            std::memcpy(
                &modelIndex,
                modelAddress,
                sizeof(modelIndex));

            ClientDebugLog::Write(
                "LOCAL PED FOUND: localPlayer=%p sampPed=%p gamePed=%p modelId=%u isCJ=%u",
                localPlayer,
                sampPed,
                gamePed,
                modelIndex,
                modelIndex == 0);

            return true;
        }

        bool DebugRemotePed(std::uint16_t playerId) const
        {
            void *sampPed = GetRemoteSampPed(playerId);

            if (!sampPed)
            {
                ClientDebugLog::Write(
                    "REMOTE PED NOT FOUND: playerId=%u sampPed=null",
                    playerId);
                return false;
            }

            void *gamePed = GetRemoteGamePed(playerId);

            if (!gamePed)
            {
                ClientDebugLog::Write(
                    "REMOTE GAME PED NOT FOUND: playerId=%u sampPed=%p",
                    playerId,
                    sampPed);
                return false;
            }

            constexpr std::uintptr_t kModelIndexOffset = 0x22;

            const auto *modelAddress =
                static_cast<const std::uint8_t *>(gamePed) +
                kModelIndexOffset;

            if (!IsMemoryReadable(
                    modelAddress,
                    sizeof(std::uint16_t)))
            {
                return false;
            }

            std::uint16_t modelId = 0;

            std::memcpy(
                &modelId,
                modelAddress,
                sizeof(modelId));

            ClientDebugLog::Write(
                "REMOTE PED FOUND: playerId=%u sampPed=%p gamePed=%p modelId=%u isCJ=%u",
                playerId,
                sampPed,
                gamePed,
                modelId,
                modelId == 0);

            return true;
        }

        bool GetLocalPlayerId(std::uint16_t &playerId) const
        {
            void *playerPool = GetPlayerPool();

            if (!playerPool)
                return false;

            const auto *address =
                static_cast<const std::uint8_t *>(playerPool) +
                m_offsets.localPlayerId;

            if (!IsMemoryReadable(address, sizeof(playerId)))
                return false;

            std::uint16_t result = 0;

            std::memcpy(&result, address, sizeof(result));

            if (result >= 1004)
                return false;

            playerId = result;
            return true;
        }

        bool DebugOtherPlayerPed() const
        {
            std::uint16_t localPlayerId = 0;

            if (!GetLocalPlayerId(localPlayerId))
            {
                ClientDebugLog::Write(
                    "LOCAL PLAYER ID NOT AVAILABLE");
                return false;
            }

            std::uint16_t remotePlayerId = 0;

            if (localPlayerId == 0)
            {
                remotePlayerId = 1;
            }
            else if (localPlayerId == 1)
            {
                remotePlayerId = 0;
            }
            else
            {
                ClientDebugLog::Write(
                    "LOCAL PLAYER ID=%u, not part of two-client test",
                    localPlayerId);
                return false;
            }

            ClientDebugLog::Write(
                "PLAYER ID MAP: local=%u remote=%u",
                localPlayerId,
                remotePlayerId);

            if (!DebugRemotePed(remotePlayerId))
                return false;

            return DebugRemoteCJPedClothesDesc(remotePlayerId);
        }

        bool DebugRemoteCJPedClothesDesc(std::uint16_t playerId) const
        {
            void *ped = GetRemoteCJPed(playerId);

            if (!ped)
            {
                ClientDebugLog::Write(
                    "REMOTE CJ PED NOT FOUND: playerId=%u",
                    playerId);
                return false;
            }

            const void *desc = GetRemoteCJPedClothesDesc(playerId);

            if (!desc)
            {
                ClientDebugLog::Write(
                    "REMOTE CLOTHES DESC NOT FOUND: playerId=%u ped=%p",
                    playerId,
                    ped);
                return false;
            }

            constexpr std::uintptr_t kFatOffset = 0x70;
            constexpr std::uintptr_t kMuscleOffset = 0x74;
            constexpr std::size_t kDescriptorSize = 0x78;

            if (!IsMemoryReadable(desc, kDescriptorSize))
            {
                ClientDebugLog::Write(
                    "REMOTE CLOTHES DESC UNREADABLE: playerId=%u desc=%p",
                    playerId,
                    desc);
                return false;
            }

            const auto *data = static_cast<const std::uint8_t *>(desc);

            float fat = 0.0f;
            float muscle = 0.0f;

            std::memcpy(&fat, data + kFatOffset, sizeof(fat));
            std::memcpy(&muscle, data + kMuscleOffset, sizeof(muscle));

            if (!(fat >= 0.0f && fat <= 1000.0f &&
                  muscle >= 0.0f && muscle <= 1000.0f))
            {
                ClientDebugLog::Write(
                    "REMOTE CLOTHES DESC INVALID: playerId=%u fat=%f muscle=%f",
                    playerId,
                    fat,
                    muscle);
                return false;
            }

            ClientDebugLog::Write(
                "REMOTE CLOTHES DESC FOUND: playerId=%u ped=%p desc=%p fat=%.2f muscle=%.2f",
                playerId,
                ped,
                desc,
                fat,
                muscle);

            return true;
        }

        bool TryReadLocalBodyStats(float &fat, float &muscle) const
        {
            return TryReadBodyStats(GetLocalCJPedClothesDesc(), fat, muscle);
        }

        bool TryReadRemoteBodyStats(
            std::uint16_t playerId,
            float &fat,
            float &muscle) const
        {
            return TryReadBodyStats(
                GetRemoteCJPedClothesDesc(playerId),
                fat,
                muscle);
        }

    private:
        HMODULE m_module = nullptr;

        SampApiOffsets m_offsets{};

        std::uintptr_t m_netGameAddress = 0;

        bool m_initialized = false;

        void *ReadPedPointer(
            const void *object,
            std::uintptr_t offset) const
        {
            if (!object)
                return nullptr;

            const auto *address =
                static_cast<const std::uint8_t *>(object) + offset;

            if (!IsMemoryReadable(address, sizeof(void *)))
                return nullptr;

            void *result = nullptr;

            std::memcpy(
                &result,
                address,
                sizeof(result));

            if (!result || !IsMemoryReadable(result, sizeof(void *)))
                return nullptr;

            return result;
        }

        bool IsPedPointerReadable(const void *ped) const
        {
            if (ped == nullptr)
                return false;

            MEMORY_BASIC_INFORMATION info{};

            if (VirtualQuery(ped, &info, sizeof(info)) != sizeof(info))
                return false;

            if (info.State != MEM_COMMIT)
                return false;

            if ((info.Protect & (PAGE_NOACCESS | PAGE_GUARD)) != 0)
                return false;

            return true;
        }

        bool IsCJPed(const void *ped) const
        {
            constexpr std::uintptr_t kModelIndexOffset = 0x22;

            if (ped == nullptr)
                return false;

            const auto *address =
                static_cast<const std::uint8_t *>(ped) +
                kModelIndexOffset;

            if (!IsMemoryReadable(address, sizeof(std::uint16_t)))
                return false;

            std::uint16_t modelIndex = 0;

            std::memcpy(&modelIndex, address, sizeof(modelIndex));

            return modelIndex == 0;
        }

        bool IsMemoryReadable(
            const void *address,
            std::size_t size) const
        {
            if (address == nullptr || size == 0)
                return false;

            MEMORY_BASIC_INFORMATION info{};

            if (VirtualQuery(address, &info, sizeof(info)) != sizeof(info))
                return false;

            if (info.State != MEM_COMMIT)
                return false;

            if ((info.Protect & (PAGE_NOACCESS | PAGE_GUARD)) != 0)
                return false;

            const auto start =
                reinterpret_cast<std::uintptr_t>(address);

            const auto regionEnd =
                reinterpret_cast<std::uintptr_t>(info.BaseAddress) +
                info.RegionSize;

            return start <= regionEnd &&
                   size <= regionEnd - start;
        }

        bool ValidatePedClothesDesc(const void *ped) const
        {
            void *clothesDesc = GetPedClothesDesc(ped);
            if (!clothesDesc)
                return false;

            std::uint16_t fat = 0;
            std::uint16_t muscle = 0;

            return ClientPedMemory::ReadBodyStats(
                clothesDesc,
                fat,
                muscle);
        }

        bool TryReadBodyStats(
            const void *desc,
            float &fat,
            float &muscle) const
        {
            if (!desc || !IsMemoryReadable(desc, 0x78))
                return false;

            const auto *data =
                static_cast<const std::uint8_t *>(desc);

            float readFat = 0.0f;
            float readMuscle = 0.0f;

            std::memcpy(&readFat, data + 0x70, sizeof(readFat));
            std::memcpy(&readMuscle, data + 0x74, sizeof(readMuscle));

            if (!std::isfinite(readFat) ||
                !std::isfinite(readMuscle))
                return false;

            if (readFat < 0.0f || readFat > 1000.0f ||
                readMuscle < 0.0f || readMuscle > 1000.0f)
                return false;

            fat = readFat;
            muscle = readMuscle;

            return true;
        }
    };
}
