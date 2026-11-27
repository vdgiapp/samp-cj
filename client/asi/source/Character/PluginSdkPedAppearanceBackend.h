
#pragma once

#include <cstdint>

#include <plugin.h>

#include "samp/SampApiAdapter.h"
#include "samp_cj/client/ClientPedApplier.h"

namespace samp_cj::client
{
    class PluginSdkPedAppearanceBackend final
        : public IPedAppearanceBackend
    {
    public:
        explicit PluginSdkPedAppearanceBackend(
            SampApiAdapter &samp)
            : m_samp(samp)
        {
        }

        bool IsPedValid(PlayerId playerId) const override
        {
            // TODO: Resolve local/remote ped.
            return false;
        }

        std::uint16_t GetPedSkin(PlayerId playerId) const override
        {
            // TODO: Read GTA model index.
            return 0xFFFF;
        }

        bool ApplyBody(
            PlayerId playerId,
            const character::BodyState &body) override
        {
            // TODO: Apply fat and muscle.
            return false;
        }

        bool ApplyComponent(
            PlayerId playerId,
            character::ComponentSlot slot,
            const character::ComponentItem &component) override
        {
            // TODO: Apply clothing/tattoo.
            return false;
        }

        bool RebuildPed(PlayerId playerId) override
        {
            // TODO: Rebuild GTA ped.
            return false;
        }

    private:
        SampApiAdapter &m_samp;
    };
}
