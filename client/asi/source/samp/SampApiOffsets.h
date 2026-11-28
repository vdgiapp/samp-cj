#pragma once

#include <cstdint>

#include "SampVersionDetector.h"

namespace samp_cj::client
{
    struct SampApiOffsets
    {
        std::uintptr_t refNetGame;
        std::uintptr_t getPlayerPool;
        std::uintptr_t getPlayer;
        std::uintptr_t getLocalPlayer;

        std::uintptr_t remotePed;
        std::uintptr_t localPed;

        std::uintptr_t localPlayerId;
        std::uintptr_t gamePed;
        std::uintptr_t getRakClient;
        std::uintptr_t rakClientMember;
        std::uintptr_t getState;
        int connectedState;
    };

    class SampApiOffsetTable
    {
        public:
        static bool Get(SampVersion version, SampApiOffsets &offsets)
        {
            offsets = {};

            switch (version)
            {
                case SampVersion::V037R1:
                {
                    offsets = {0x21A0F8, 0x1160, 0x10F0, 0x1A30, 0x000, 0x000, 0x004, 0x2A4, 0x1A40, 0x000, 0x2E20, 14};
                    return true;
                }

                case SampVersion::V037R3_1:
                {
                    offsets = {0x26E8DC, 0x1160, 0x10F0, 0x1A30, 0x000, 0x000, 0x2F1C, 0x2A4, 0x1A40, 0x000, 0x2E10, 5};
                    return true;
                }

                case SampVersion::V037R5_1:
                {
                    offsets = {0x26EB94, 0x1170, 0x10F0, 0x1A40, 0x1DD, 0x104, 0x004, 0x2A4, 0xBBC0, 0x000, 0x2E30, 5};
                    return true;
                }

                case SampVersion::V03DL_1:
                {
                    offsets = {0x2ACA24, 0x1170, 0x10F0, 0x1A80, 0x004, 0x000, 0x000, 0x2A4, 0x000, 0x02C, 0x2E60, 5};
                    return true;
                }

                default:
                    return false;
            }
        }
    };
}