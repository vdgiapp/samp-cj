
#include <cstddef>

#include "samp_cj/client/ClientPedApplier.h"
#include "samp_cj/protocol/Serialization.h"

namespace samp_cj::client
{

    PedApplyResult ClientPedApplier::Apply(
        PedHandle handle,
        const character::PlayerCJState &state)
    {
        // Validate the complete state before touching the ped.
        if (!protocol::IsValidPlayerCJState(state))
            return PedApplyResult::InvalidState;

        if (!m_backend.IsPedValid(handle))
            return PedApplyResult::InvalidPed;

        // Only modify CJ.
        if (m_backend.GetPedSkin(handle) != 0)
            return PedApplyResult::NotCJ;

        // Apply body first.
        if (!m_backend.ApplyBody(handle, state.body))
            return PedApplyResult::BackendFailure;

        // Apply all component slots.
        // Empty components are passed too, allowing the backend to clear old items.
        for (std::size_t i = 0; i < character::kComponentCount; ++i)
        {
            const auto slot =
                static_cast<character::ComponentSlot>(i);

            const auto &component = state.appearance.components[i];

            if (!m_backend.ApplyComponent(handle, slot, component))
                return PedApplyResult::BackendFailure;
        }

        // Rebuild exactly once after all changes.
        if (!m_backend.RebuildPed(handle))
            return PedApplyResult::BackendFailure;

        return PedApplyResult::Applied;
    }

}
