#pragma once

#include <cstdint>

#include "samp_cj/character/CharacterAppearance.h"
#include "samp_cj/character/BodyState.h"

namespace samp_cj::client
{
    struct ClientCharacterState
    {
        character::CharacterAppearance appearance{};
        character::BodyState body{};

        std::uint32_t revision = 0;

        bool initialized = false;
    };
}
