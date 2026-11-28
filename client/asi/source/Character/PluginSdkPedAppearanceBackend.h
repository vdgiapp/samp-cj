
#pragma once

#include <cstdint>
#include <cstring>
#include <limits>

#include <CClothes.h>
#include <CPlayerPed.h>
#include <CPedClothesDesc.h>

#include "samp_cj/client/ClientPedApplier.h"
#include "samp_cj/client/PedHandle.h"
#include "samp_cj/character/CharacterAppearance.h"
#include "samp_cj/character/BodyState.h"

#include "samp/SampApiAdapter.h"

namespace samp_cj::client
{

    // ------------------------------------------------------------
    // Maps ComponentSlot -> eClothesTexturePart index.
    //
    // GTA SA's CPedClothesDesc::SetTextureAndModel(char*, char*, int)
    // takes an integer eClothesTexturePart.
    //
    // ComponentSlot values are intentionally aligned with
    // eClothesTexturePart to allow a direct cast:
    //   Torso  =0 -> CLOTHES_TEXTURE_TORSO  =0
    //   Head   =1 -> CLOTHES_TEXTURE_HEAD   =1
    //   Legs   =2 -> CLOTHES_TEXTURE_LEGS   =2
    //   Shoes  =3 -> CLOTHES_TEXTURE_SHOES  =3
    //   Tattoo4-12 -> slots 4-12 (tattoo texture parts)
    //   Necklace=13, Watch=14, Glasses=15, Hat=16, Extra=17
    // ------------------------------------------------------------

    inline int SlotToTexturePart(character::ComponentSlot slot)
    {
        return static_cast<int>(slot);
    }

    // ------------------------------------------------------------
    // IPedAppearanceBackend implementation using Plugin-SDK
    // ------------------------------------------------------------

    class PluginSdkPedAppearanceBackend final : public IPedAppearanceBackend
    {
        public:
        explicit PluginSdkPedAppearanceBackend(SampApiAdapter& adapter) : m_adapter(adapter)
        {

        }

        // --------------------------------------------------------
        // IPedAppearanceBackend
        // --------------------------------------------------------

        bool IsPedValid(PedHandle handle) const override
        {
            return GetGamePed(handle) != nullptr;
        }

        std::uint16_t GetPedSkin(PedHandle handle) const override
        {
            void* gamePed = GetGamePed(handle);
            if (!gamePed) return std::numeric_limits<std::uint16_t>::max();

            // CPed::m_nModelIndex @ offset 0x22 (uint16_t) in GTA SA
            constexpr std::uintptr_t kModelIndexOffset = 0x22;
            const auto* addr = static_cast<const std::uint8_t*>(gamePed) + kModelIndexOffset;
            std::uint16_t modelIndex = 0;
            std::memcpy(&modelIndex, addr, sizeof(modelIndex));

            return modelIndex;
        }

        bool ApplyBody(PedHandle handle, const character::BodyState& body) override
        {
            // CPedClothesDesc offsets (confirmed by plugin-sdk):
            //   m_fFatStat    @ 0x70 (float)
            //   m_fMuscleStat @ 0x74 (float)
            void* clothesDesc = GetClothesDesc(handle);
            if (!clothesDesc) return false;

            auto* desc = static_cast<std::uint8_t*>(clothesDesc);
            const float fat = static_cast<float>(body.fat);
            const float muscle = static_cast<float>(body.muscle);
            std::memcpy(desc + 0x70, &fat, sizeof(float));
            std::memcpy(desc + 0x74, &muscle, sizeof(float));

            return true;
        }

        bool ApplyComponent(PedHandle handle, character::ComponentSlot slot, const character::ComponentItem& component) override
        {
            void* clothesDescRaw = GetClothesDesc(handle);
            if (!clothesDescRaw) return false;

            auto* desc = reinterpret_cast<CPedClothesDesc*>(clothesDescRaw);
            const int texturePart = SlotToTexturePart(slot);
            if (component.IsEquipped())
            {
                desc->SetTextureAndModel(component.textureName.c_str(), component.modelName.c_str(), texturePart);
            }
            else
            {
                // Clear by passing empty hash 0
                desc->SetTextureAndModel(static_cast<unsigned int>(0), static_cast<unsigned int>(0), texturePart);
            }

            return true;
        }

        bool RebuildPed(PedHandle handle) override
        {
            CPlayerPed* playerPed = GetPlayerPed(handle);
            if (!playerPed) return false;

            // bIgnoreFatAndMuscle = false → fat & muscle also applied
            CClothes::RebuildPlayer(playerPed, false);

            return true;
        }

        private:
        SampApiAdapter& m_adapter;

        // --------------------------------------------------------
        // Helpers
        // --------------------------------------------------------

        void* GetGamePed(PedHandle handle) const
        {
            if (handle.IsLocal()) return m_adapter.GetLocalGamePed();
            return m_adapter.GetRemoteGamePed(static_cast<std::uint16_t>(handle.playerId));
        }

        void* GetClothesDesc(PedHandle handle) const
        {
            if (handle.IsLocal()) return m_adapter.GetLocalCJPedClothesDesc();
            return m_adapter.GetRemoteCJPedClothesDesc(static_cast<std::uint16_t>(handle.playerId));
        }

        // Returns GTA SA CPlayerPed* via reinterpret_cast.
        // Plugin-SDK's CPlayerPed layout matches the in-process GTA binary
        // so we can reinterpret_cast the raw pointer safely.
        CPlayerPed* GetPlayerPed(PedHandle handle) const
        {
            void* gamePed = GetGamePed(handle);
            if (!gamePed) return nullptr;
            return reinterpret_cast<CPlayerPed*>(gamePed);
        }
    };
} // namespace samp_cj::client
