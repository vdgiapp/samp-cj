
#pragma once

#include <cstdint>
#include <cstring>
#include <limits>

#include <CClothes.h>
#include <CKeyGen.h>
#include <CClumpModelInfo.h>
#include <CModelInfo.h>
#include <CPlayerPed.h>
#include <CPedClothesDesc.h>
#include <CStats.h>
#include <eStats.h>
#include <common.h>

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

        void* GetClothesDescRaw(PedHandle handle) const
        {
            return GetClothesDesc(handle);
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
            const float fat = body.fat;
            const float muscle = body.muscle;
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
            const int modelPart = TextureToModelPart(texturePart);

            const char* texture = component.IsEquipped() ? component.textureName.c_str() : DefaultTexture(texturePart);
            const char* model = component.IsEquipped() ? component.modelName.c_str() : DefaultModel(texturePart);

            desc->m_anTextureKeys[texturePart] = HashOrZero(texture);
            if (modelPart >= 0)
                desc->m_anModelKeys[modelPart] = HashOrZero(model);

            return true;
        }

        bool MatchesState(PedHandle handle, const character::PlayerCJState& state) const
        {
            auto* desc = reinterpret_cast<CPedClothesDesc*>(GetClothesDesc(handle));
            if (!desc || desc->m_fFatStat != state.body.fat || desc->m_fMuscleStat != state.body.muscle)
                return false;

            for (std::size_t i = 0; i < character::kComponentCount; ++i)
            {
                const int texturePart = static_cast<int>(i);
                const int modelPart = TextureToModelPart(texturePart);
                const auto& component = state.appearance.components[i];
                const char* texture = component.IsEquipped() ? component.textureName.c_str() : DefaultTexture(texturePart);
                const char* model = component.IsEquipped() ? component.modelName.c_str() : DefaultModel(texturePart);

                if (desc->m_anTextureKeys[texturePart] != HashOrZero(texture))
                    return false;
                if (modelPart >= 0 && desc->m_anModelKeys[modelPart] != HashOrZero(model))
                    return false;
            }

            return true;
        }

        bool RebuildPed(PedHandle handle) override
        {
            CPlayerPed* playerPed = handle.IsLocal() ? FindPlayerPed() : GetPlayerPed(handle);
            auto* desc = playerPed && playerPed->m_pPlayerData
                ? playerPed->m_pPlayerData->m_pPedClothesDesc
                : nullptr;
            if (!playerPed || !desc) return false;

            auto* modelInfo = reinterpret_cast<CClumpModelInfo*>(CModelInfo::GetModelInfo(0));
            if (!modelInfo || !modelInfo->m_pRwClump) return false;

            RpClump* originalTemplate = modelInfo->m_pRwClump;
            RpClump* workingTemplate = RpClumpClone(originalTemplate);
            if (!workingTemplate) return false;

            float& globalFat = CStats::StatTypesFloat[STAT_FAT];
            float& globalMuscle = CStats::StatTypesFloat[STAT_MUSCLE];
            const float oldFat = globalFat;
            const float oldMuscle = globalMuscle;
            globalFat = desc->m_fFatStat;
            globalMuscle = desc->m_fMuscleStat;

            modelInfo->m_pRwClump = workingTemplate;
            CClothes::ConstructPedModel(0, *desc, nullptr, false);

            RpClump* clothesTemplate = modelInfo->m_pRwClump;
            if (!clothesTemplate || clothesTemplate == workingTemplate)
            {
                modelInfo->m_pRwClump = originalTemplate;
                RpClumpDestroy(workingTemplate);
                globalFat = oldFat;
                globalMuscle = oldMuscle;
                return false;
            }

            CAnimBlendAssociation* associations = playerPed->m_pRwClump
                ? RpAnimBlendClumpExtractAssociations(playerPed->m_pRwClump)
                : nullptr;

            const unsigned int oldAnimGroup = playerPed->m_nAnimGroup;
            playerPed->DeleteRwObject();
            playerPed->m_nModelIndex = static_cast<unsigned short>(-1);
            playerPed->SetModelIndex(0);
            playerPed->m_nAnimGroup = oldAnimGroup;

            if (associations && playerPed->m_pRwClump)
                RpAnimBlendClumpGiveAssociations(playerPed->m_pRwClump, associations);

            modelInfo->DeleteRwObject();
            modelInfo->SetClump(originalTemplate);

            globalFat = oldFat;
            globalMuscle = oldMuscle;

            return true;
        }

        private:
        static unsigned int HashOrZero(const char* value)
        {
            return value && value[0] != '\0' ? CKeyGen::GetUppercaseKey(value) : 0;
        }

        static int TextureToModelPart(int texturePart)
        {
            switch (texturePart)
            {
                case 0: return 0;
                case 1: return 1;
                case 2: return 3;
                case 3: return 4;
                case 13: return 5;
                case 14: return 6;
                case 15: return 7;
                case 16: return 8;
                case 17: return 9;
                default: return -1;
            }
        }

        static const char* DefaultTexture(int texturePart)
        {
            switch (texturePart)
            {
                case 0: return "vest";
                case 1: return "player_face";
                case 2: return "jeansdenim";
                case 3: return "sneakerbincblk";
                default: return "";
            }
        }

        static const char* DefaultModel(int texturePart)
        {
            switch (texturePart)
            {
                case 0: return "vest";
                case 1: return "head";
                case 2: return "jeans";
                case 3: return "sneaker";
                default: return "";
            }
        }

        SampApiAdapter& m_adapter;

        // --------------------------------------------------------
        // Helpers
        // --------------------------------------------------------

        void* GetGamePed(PedHandle handle) const
        {
            if (handle.IsLocal()) return FindPlayerPed();
            return m_adapter.GetRemoteGamePed(static_cast<std::uint16_t>(handle.playerId));
        }

        void* GetClothesDesc(PedHandle handle) const
        {
            auto* playerPed = GetPlayerPed(handle);
            if (!playerPed || !playerPed->m_pPlayerData) return nullptr;
            return playerPed->m_pPlayerData->m_pPedClothesDesc;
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
