
#pragma once

#include <cstddef>
#include <cstdint>
#include <unordered_map>
#include <utility>

#include "samp_cj/character/PlayerCJState.h"
#include "samp_cj/character/PlayerCJDelta.h"
#include "samp_cj/protocol/Serialization.h"

namespace samp_cj::server
{
    using PlayerId = std::uint32_t;

    class PlayerStateManager
    {
        public:
        // Create state when player connects.
        bool Connect(PlayerId playerId)
        {
            auto result = m_states.emplace(playerId, character::PlayerCJState{});
            if (!result.second) return false;

            // PlayerCJDelta defaults to both flags enabled.
            // Clear it so the initial pending delta is empty.
            character::PlayerCJDelta delta;
            delta.Clear();
            m_pendingDeltas.emplace(playerId, std::move(delta));

            return true;
        }

        // Remove state when player disconnects.
        bool Disconnect(PlayerId playerId)
        {
            const bool removed = m_states.erase(playerId) > 0;
            m_pendingDeltas.erase(playerId);

            return removed;
        }

        // Check whether player has a state.
        bool Has(PlayerId playerId) const
        {
            return m_states.find(playerId) != m_states.end();
        }

        // Get read-only player state.
        const character::PlayerCJState *Find(PlayerId playerId) const
        {
            auto it = m_states.find(playerId);
            if (it == m_states.end()) return nullptr;

            return &it->second;
        }

        // Update body state.
        bool UpdateBody(PlayerId playerId, const character::BodyState &body)
        {
            if (!body.IsValid()) return false;

            auto stateIt = m_states.find(playerId);
            auto deltaIt = m_pendingDeltas.find(playerId);
            if (stateIt == m_states.end() || deltaIt == m_pendingDeltas.end()) return false;

            auto &state = stateIt->second;
            auto &delta = deltaIt->second;

            // Ignore unchanged data.
            if (state.body.fat == body.fat && state.body.muscle == body.muscle) return false;

            // Update authoritative state.
            state.body = body;
            ++state.revision;

            // Merge into pending delta.
            delta.revision = state.revision;
            delta.flags |= protocol::kDeltaBodyFlag;
            delta.body = body;

            return true;
        }

        // Update one appearance component.
        bool UpdateComponent(PlayerId playerId, character::ComponentSlot slot, const character::ComponentItem &item)
        {
            const auto index = static_cast<std::size_t>(slot);
            if (index >= character::kComponentCount) return false;
            if (!protocol::IsValidComponent(item)) return false;

            auto stateIt = m_states.find(playerId);
            auto deltaIt = m_pendingDeltas.find(playerId);
            if (stateIt == m_states.end() || deltaIt == m_pendingDeltas.end()) return false;

            auto &state = stateIt->second;
            auto &delta = deltaIt->second;
            auto &current = state.appearance.Get(slot);

            // Ignore unchanged data.
            if (current.textureName == item.textureName && current.modelName == item.modelName) return false;

            // Update authoritative state.
            current = item;
            ++state.revision;

            // Merge into pending delta.
            delta.revision = state.revision;
            delta.flags |= protocol::kDeltaAppearanceFlag;
            delta.changedComponents[index] = true;
            delta.components[index] = item;

            return true;
        }

        bool ResetAppearance(PlayerId playerId)
        {
            auto stateIt = m_states.find(playerId);
            auto deltaIt = m_pendingDeltas.find(playerId);
            if (stateIt == m_states.end() || deltaIt == m_pendingDeltas.end()) return false;

            auto &state = stateIt->second;
            auto &delta = deltaIt->second;
            const auto defaults = character::CharacterAppearance::DefaultCJ();
            bool changed = false;

            for (std::size_t i = 0; i < character::kComponentCount; ++i)
            {
                auto &component = state.appearance.components[i];
                const auto &defaultComponent = defaults.components[i];
                if (component.textureName == defaultComponent.textureName &&
                    component.modelName == defaultComponent.modelName) continue;

                component = defaultComponent;
                delta.changedComponents[i] = true;
                delta.components[i] = defaultComponent;
                changed = true;
            }

            if (!changed) return false;

            ++state.revision;
            delta.revision = state.revision;
            delta.flags |= protocol::kDeltaAppearanceFlag;
            return true;
        }

        bool ResetBody(PlayerId playerId)
        {
            auto stateIt = m_states.find(playerId);
            auto deltaIt = m_pendingDeltas.find(playerId);
            if (stateIt == m_states.end() || deltaIt == m_pendingDeltas.end()) return false;

            auto &state = stateIt->second;
            if (state.body.fat == 0 && state.body.muscle == 0) return false;

            state.body.Reset();
            ++state.revision;

            auto &delta = deltaIt->second;
            delta.revision = state.revision;
            delta.flags |= protocol::kDeltaBodyFlag;
            delta.body = state.body;
            return true;
        }

        bool ResetCharacter(PlayerId playerId)
        {
            auto stateIt = m_states.find(playerId);
            auto deltaIt = m_pendingDeltas.find(playerId);
            if (stateIt == m_states.end() || deltaIt == m_pendingDeltas.end()) return false;

            auto &state = stateIt->second;
            auto &delta = deltaIt->second;
            const auto defaults = character::CharacterAppearance::DefaultCJ();
            const bool bodyChanged = state.body.fat != 0 || state.body.muscle != 0;
            bool appearanceChanged = false;

            for (std::size_t i = 0; i < character::kComponentCount; ++i)
            {
                auto &component = state.appearance.components[i];
                const auto &defaultComponent = defaults.components[i];
                if (component.textureName == defaultComponent.textureName &&
                    component.modelName == defaultComponent.modelName) continue;

                component = defaultComponent;
                delta.changedComponents[i] = true;
                delta.components[i] = defaultComponent;
                appearanceChanged = true;
            }

            if (!bodyChanged && !appearanceChanged) return false;

            if (bodyChanged)
            {
                state.body.Reset();
                delta.flags |= protocol::kDeltaBodyFlag;
                delta.body = state.body;
            }

            if (appearanceChanged)
                delta.flags |= protocol::kDeltaAppearanceFlag;

            ++state.revision;
            delta.revision = state.revision;
            return true;
        }

        // Check whether a player has pending changes.
        bool HasPendingDelta(PlayerId playerId) const
        {
            auto it = m_pendingDeltas.find(playerId);
            if (it == m_pendingDeltas.end()) return false;

            return it->second.HasChanges();
        }

        // Get read-only pending delta.
        const character::PlayerCJDelta *FindPendingDelta(PlayerId playerId) const
        {
            auto it = m_pendingDeltas.find(playerId);
            if (it == m_pendingDeltas.end()) return nullptr;
            if (!it->second.HasChanges()) return nullptr;

            return &it->second;
        }

        // Clear pending delta only if its revision still matches.
        bool ClearPendingDelta(PlayerId playerId, std::uint32_t expectedRevision)
        {
            auto it = m_pendingDeltas.find(playerId);
            if (it == m_pendingDeltas.end()) return false;

            auto &delta = it->second;
            if (!delta.HasChanges() || delta.revision != expectedRevision) return false;

            delta.Clear();

            return true;
        }

        // Acknowledge a delta only after successful broadcast enqueue.
        bool AcknowledgePendingDelta(PlayerId playerId, std::uint32_t sentRevision)
        {
            return ClearPendingDelta(playerId, sentRevision);
        }

        // Take pending delta and clear it.
        bool TakePendingDelta(PlayerId playerId, character::PlayerCJDelta &output)
        {
            auto it = m_pendingDeltas.find(playerId);
            if (it == m_pendingDeltas.end()) return false;
            if (!it->second.HasChanges()) return false;

            output = std::move(it->second);
            it->second.Clear();

            return true;
        }

        template <typename Visitor>
        void ForEachPlayer(Visitor&& visitor) const
        {
            for (const auto& entry : m_states)
                visitor(entry.first, entry.second);
        }

        std::size_t GetPlayerCount() const
        {
            return m_states.size();
        }

        // Copy pending delta without clearing it.
        bool CopyPendingDelta(PlayerId playerId, character::PlayerCJDelta &output) const
        {
            auto it = m_pendingDeltas.find(playerId);
            if (it == m_pendingDeltas.end()) return false;
            if (!it->second.HasChanges()) return false;

            output = it->second;

            return true;
        }

        private:
        std::unordered_map<PlayerId, character::PlayerCJState> m_states;

        std::unordered_map<PlayerId, character::PlayerCJDelta> m_pendingDeltas;
    };
}
