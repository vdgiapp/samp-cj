
#pragma once

#include <cstdint>

#include "PedHandle.h"
#include "samp_cj/character/PlayerCJState.h"

namespace samp_cj::client
{

    enum class PedApplyResult
    {
        Applied,
        InvalidPed,
        NotCJ,
        InvalidState,
        BackendFailure
    };

    class IPedAppearanceBackend
    {
    public:
        virtual ~IPedAppearanceBackend() = default;

        virtual bool IsPedValid(PedHandle handle) const = 0;

        virtual std::uint16_t GetPedSkin(PedHandle handle) const = 0;

        virtual bool ApplyBody(
            PedHandle handle,
            const character::BodyState &body) = 0;

        virtual bool ApplyComponent(
            PedHandle handle,
            character::ComponentSlot slot,
            const character::ComponentItem &component) = 0;

        virtual bool RebuildPed(PedHandle handle) = 0;
    };

    class ClientPedApplier
    {
    public:
        explicit ClientPedApplier(IPedAppearanceBackend &backend)
            : m_backend(backend)
        {
        }

        PedApplyResult Apply(
            PedHandle handle,
            const character::PlayerCJState &state);

    private:
        IPedAppearanceBackend &m_backend;
    };

}
