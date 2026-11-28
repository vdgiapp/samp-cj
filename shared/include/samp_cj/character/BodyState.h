
#pragma once

#include <cmath>

namespace samp_cj::character
{
    struct BodyState
    {
        static constexpr float kMaxValue = 1000.0f;

        // GTA SA body stats.
        float fat = 0.0f;
        float muscle = 0.0f;

        bool IsValid() const
        {
            return std::isfinite(fat) && std::isfinite(muscle) &&
                fat >= 0.0f && muscle >= 0.0f &&
                fat <= kMaxValue && muscle <= kMaxValue;
        }

        constexpr void Reset()
        {
            fat = 0.0f;
            muscle = 0.0f;
        }
    };
}