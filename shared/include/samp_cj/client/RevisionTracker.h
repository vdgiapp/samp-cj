
#pragma once

#include <cstdint>
#include <unordered_map>

namespace samp_cj::client
{
    enum class RevisionCheckResult
    {
        Accepted,
        NoSnapshot,
        NotNewer
    };

    class RevisionTracker
    {
    public:
        // Check whether candidate revision is newer.
        // Supports uint32_t wraparound.
        static bool IsNewer(
            std::uint32_t candidate,
            std::uint32_t current)
        {
            const std::uint32_t difference = candidate - current;

            return difference != 0 &&
                   difference < 0x80000000u;
        }

        // Register or update revision after receiving a full snapshot.
        bool AcceptSnapshot(
            std::uint32_t playerId,
            std::uint32_t revision)
        {
            auto it = m_revisions.find(playerId);

            if (it == m_revisions.end())
            {
                m_revisions.emplace(playerId, revision);
                return true;
            }

            // Reject an older snapshot.
            if (revision != it->second &&
                !IsNewer(revision, it->second))
            {
                return false;
            }

            // Equal revision is allowed for snapshot refresh.
            it->second = revision;
            return true;
        }

        // Check and update revision after receiving a delta.
        RevisionCheckResult AcceptDelta(
            std::uint32_t playerId,
            std::uint32_t revision)
        {
            auto it = m_revisions.find(playerId);

            if (it == m_revisions.end())
                return RevisionCheckResult::NoSnapshot;

            if (!IsNewer(revision, it->second))
                return RevisionCheckResult::NotNewer;

            it->second = revision;

            return RevisionCheckResult::Accepted;
        }

        // Check whether a player has received a snapshot.
        bool HasSnapshot(std::uint32_t playerId) const
        {
            return m_revisions.find(playerId) != m_revisions.end();
        }

        // Get the last accepted revision.
        bool GetRevision(
            std::uint32_t playerId,
            std::uint32_t &revision) const
        {
            auto it = m_revisions.find(playerId);

            if (it == m_revisions.end())
                return false;

            revision = it->second;
            return true;
        }

        // Remove tracking when player streams out or disconnects.
        bool RemovePlayer(std::uint32_t playerId)
        {
            return m_revisions.erase(playerId) > 0;
        }

        // Clear all tracked players.
        void Clear()
        {
            m_revisions.clear();
        }

        std::size_t GetPlayerCount() const
        {
            return m_revisions.size();
        }

    private:
        std::unordered_map<std::uint32_t, std::uint32_t> m_revisions;
    };
}
