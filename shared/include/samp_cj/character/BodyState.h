
#pragma once

#include <cstdint>

namespace samp_cj::character
{
    struct BodyState
    {
        static constexpr std::uint16_t kMaxValue = 1000;

        // GTA SA body stats.
        std::uint16_t fat = 0;
        std::uint16_t muscle = 0;

        constexpr bool IsValid() const
        {
            return fat <= kMaxValue && muscle <= kMaxValue;
        }

        constexpr void Reset()
        {
            fat = 0;
            muscle = 0;
        }
    };
}