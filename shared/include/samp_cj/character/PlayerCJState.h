
#pragma once

#include <cstdint>

#include "CharacterAppearance.h"
#include "BodyState.h"

namespace samp_cj::character
{
    struct PlayerCJState
    {
        // Clothing, hairstyles, tattoos and accessories.
        CharacterAppearance appearance = CharacterAppearance::DefaultCJ();

        // Fat and muscle.
        BodyState body{};

        // Increases whenever the server changes this state.
        std::uint32_t revision = 0;

        void Reset()
        {
            appearance = CharacterAppearance::DefaultCJ();
            body.Reset();
            revision = 0;
        }

        bool IsValid() const
        {
            return body.IsValid();
        }
    };
}