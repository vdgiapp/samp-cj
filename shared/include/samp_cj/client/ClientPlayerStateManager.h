#pragma once

#include <cstddef>
#include <cstdint>
#include <unordered_map>

#include "samp_cj/character/PlayerCJState.h"
#include "samp_cj/character/PlayerCJDelta.h"
#include "samp_cj/character/PlayerCJDeltaValidation.h"
#include "samp_cj/client/RevisionTracker.h"
#include "samp_cj/protocol/Serialization.h"

namespace samp_cj::client
{
    using PlayerId = std::uint32_t;

    enum class StateApplyResult
    {
        Accepted,
        NoSnapshot,
        NotNewer,
        InvalidData
    };

    class ClientPlayerStateManager
    {
    public:
        StateApplyResult ApplySnapshot(
            PlayerId playerId,
            const character::PlayerCJState& snapshot)
        {
            if (!protocol::IsValidPlayerCJState(snapshot))
                return StateApplyResult::InvalidData;

            auto it = m_states.find(playerId);

            if (it != m_states.end())
            {
                if (!m_revisionTracker.AcceptSnapshot(
                    playerId,
                    snapshot.revision))
                {
                    return StateApplyResult::NotNewer;
                }

                it->second = snapshot;
                return StateApplyResult::Accepted;
            }

            if (!m_revisionTracker.AcceptSnapshot(
                playerId,
                snapshot.revision))
            {
                return StateApplyResult::NotNewer;
            }

            m_states.emplace(playerId, snapshot);

            return StateApplyResult::Accepted;
        }

        StateApplyResult ApplyDelta(
            PlayerId playerId,
            const character::PlayerCJDelta& delta)
        {
            if (!character::IsValidPlayerCJDelta(delta))
                return StateApplyResult::InvalidData;

            auto it = m_states.find(playerId);

            if (it == m_states.end())
                return StateApplyResult::NoSnapshot;

            const RevisionCheckResult revisionResult =
                m_revisionTracker.AcceptDelta(
                    playerId,
                    delta.revision);

            if (revisionResult == RevisionCheckResult::NoSnapshot)
                return StateApplyResult::NoSnapshot;

            if (revisionResult == RevisionCheckResult::NotNewer)
                return StateApplyResult::NotNewer;

            character::PlayerCJState& state = it->second;

            if (delta.HasBody())
                state.body = delta.body;

            if (delta.HasAppearance())
            {
                for (std::size_t i = 0;
                     i < character::kComponentCount;
                     ++i)
                {
                    if (!delta.changedComponents[i])
                        continue;

                    state.appearance.components[i] =
                        delta.components[i];
                }
            }

            state.revision = delta.revision;

            return StateApplyResult::Accepted;
        }

        const character::PlayerCJState* Find(
            PlayerId playerId) const
        {
            auto it = m_states.find(playerId);

            if (it == m_states.end())
                return nullptr;

            return &it->second;
        }

        bool Has(PlayerId playerId) const
        {
            return m_states.find(playerId) != m_states.end();
        }

        bool RemovePlayer(PlayerId playerId)
        {
            m_revisionTracker.RemovePlayer(playerId);
            return m_states.erase(playerId) > 0;
        }

        void Clear()
        {
            m_states.clear();
            m_revisionTracker.Clear();
        }

        template <typename Visitor>
        void ForEachState(Visitor&& visitor) const
        {
            for (const auto& entry : m_states)
                visitor(entry.first, entry.second);
        }

        std::size_t GetPlayerCount() const
        {
            return m_states.size();
        }

    private:
        std::unordered_map<PlayerId, character::PlayerCJState> m_states;
        RevisionTracker m_revisionTracker;
    };
}