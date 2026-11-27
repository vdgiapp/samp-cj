
#pragma once

#include <cstddef>

#include "samp_cj/character/PlayerCJDelta.h"
#include "samp_cj/protocol/Serialization.h"

namespace samp_cj::character
{
    inline bool IsValidPlayerCJDelta(const PlayerCJDelta& delta)
    {
        // At least one group must be changed.
        if (!delta.HasChanges())
            return false;

        // Reject unknown flag bits.
        if ((delta.flags & ~protocol::kValidDeltaFlags) != 0)
            return false;

        // Validate body payload.
        if (delta.HasBody())
        {
            if (!delta.body.IsValid())
                return false;
        }

        const std::size_t changedCount =
            delta.GetChangedComponentCount();

        // Validate appearance payload.
        if (delta.HasAppearance())
        {
            if (changedCount == 0)
                return false;

            for (std::size_t i = 0; i < kComponentCount; ++i)
            {
                if (!delta.changedComponents[i])
                    continue;

                if (!protocol::IsValidComponent(delta.components[i]))
                    return false;
            }
        }
        else
        {
            // Components must not exist without Appearance flag.
            if (changedCount != 0)
                return false;
        }

        return true;
    }
}
