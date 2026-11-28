#pragma once

#include <cstdint>
#include <vector>

#include "samp_cj/server/PlayerStateManager.h"
#include "samp_cj/protocol/Serialization.h"
#include "samp_cj/protocol/DeltaSerialization.h"

namespace samp_cj::server
{
    class PlayerStateSynchronizer
    {
        public:
        explicit PlayerStateSynchronizer(PlayerStateManager &stateManager) : m_stateManager(stateManager)
        {

        }

        // Build a complete state snapshot for a player.
        bool BuildSnapshot(PlayerId playerId, std::vector<std::uint8_t> &output) const
        {
            const auto *state = m_stateManager.Find(playerId);
            if (state == nullptr)
            {
                output.clear();
                return false;
            }

            return protocol::SerializePlayerCJState(*state, output);
        }

        // Build and consume pending delta for a player.
        // Build pending delta without consuming it.
        bool BuildDelta(PlayerId playerId, std::vector<std::uint8_t> &output) const
        {
            output.clear();
            character::PlayerCJDelta delta;
            if (!m_stateManager.CopyPendingDelta(playerId, delta)) return false;
            if (!protocol::SerializePlayerCJDelta(delta, output))
            {
                output.clear();
                return false;
            }

            return true;
        }

        private:
        PlayerStateManager &m_stateManager;
    };
}