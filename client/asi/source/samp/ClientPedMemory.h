#pragma once

#include <cstdint>
#include <cstring>

namespace samp_cj::client
{
    class ClientPedMemory
    {
    public:
        static bool ReadBodyStats(
            const void *clothesDesc,
            std::uint16_t &fat,
            std::uint16_t &muscle)
        {
            if (!clothesDesc)
                return false;

            constexpr std::uintptr_t kFatOffset = 0x70;
            constexpr std::uintptr_t kMuscleOffset = 0x74;

            float fatValue = 0.0f;
            float muscleValue = 0.0f;

            const auto *data =
                static_cast<const std::uint8_t *>(clothesDesc);

            std::memcpy(
                &fatValue,
                data + kFatOffset,
                sizeof(fatValue));

            std::memcpy(
                &muscleValue,
                data + kMuscleOffset,
                sizeof(muscleValue));

            if (fatValue < 0.0f || fatValue > 1000.0f ||
                muscleValue < 0.0f || muscleValue > 1000.0f)
            {
                return false;
            }

            fat = static_cast<std::uint16_t>(fatValue);
            muscle = static_cast<std::uint16_t>(muscleValue);

            return true;
        }

        static bool WriteBodyStats(
            void *clothesDesc,
            std::uint16_t fat,
            std::uint16_t muscle)
        {
            if (!clothesDesc || fat > 1000 || muscle > 1000)
                return false;

            constexpr std::uintptr_t kFatOffset = 0x70;
            constexpr std::uintptr_t kMuscleOffset = 0x74;

            const float fatValue = static_cast<float>(fat);
            const float muscleValue = static_cast<float>(muscle);

            auto *data = static_cast<std::uint8_t *>(clothesDesc);

            std::memcpy(
                data + kFatOffset,
                &fatValue,
                sizeof(fatValue));

            std::memcpy(
                data + kMuscleOffset,
                &muscleValue,
                sizeof(muscleValue));

            return true;
        }
    };
}