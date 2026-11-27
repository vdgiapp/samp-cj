
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

#include "samp_cj/character/BodyState.h"
#include "samp_cj/character/CharacterAppearance.h"
#include "samp_cj/protocol/Protocol.h"

namespace samp_cj::character
{
    struct PlayerCJDelta
    {
        std::uint32_t revision = 0;

        std::uint8_t flags =
            protocol::kDeltaBodyFlag |
            protocol::kDeltaAppearanceFlag;

        BodyState body{};

        std::array<bool, kComponentCount> changedComponents{};

        std::array<ComponentItem, kComponentCount> components{};

        bool HasBody() const
        {
            return (flags & protocol::kDeltaBodyFlag) != 0;
        }

        bool HasAppearance() const
        {
            return (flags & protocol::kDeltaAppearanceFlag) != 0;
        }

        bool HasChanges() const
        {
            return flags != 0;
        }

        std::size_t GetChangedComponentCount() const
        {
            std::size_t count = 0;

            for (bool changed : changedComponents)
            {
                if (changed)
                    ++count;
            }

            return count;
        }

        void Clear()
        {
            revision = 0;
            flags = 0;
            body.Reset();

            changedComponents.fill(false);

            for (ComponentItem& component : components)
                component.Clear();
        }
    };
}
