#pragma once
#include <cstdint>
namespace samp_cj::character {
struct CharacterAppearance {
    std::int16_t torso = -1, legs = -1, shoes = -1;
    std::int16_t hairstyle = -1, facialHair = -1, hat = -1, glasses = -1;
};
}
