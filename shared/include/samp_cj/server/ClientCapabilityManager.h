#pragma once

#include <unordered_map>

#include "PlayerStateManager.h"
#include "samp_cj/protocol/ClientCapability.h"

namespace samp_cj::server
{
    class ClientCapabilityManager
    {
        public:
        void Connect(PlayerId playerId)
        {
            m_clients[playerId] = protocol::ClientCapability{};
        }

        void Disconnect(PlayerId playerId)
        {
            m_clients.erase(playerId);
        }

        bool AcceptHello(PlayerId playerId, const std::uint8_t* data, std::size_t size)
        {
            auto it = m_clients.find(playerId);
            if (it == m_clients.end()) return false;

            protocol::ClientCapability capability;
            if (!protocol::DeserializeClientHello(data, size, capability)) return false;
            it->second = capability;
            return true;
        }

        const protocol::ClientCapability* Find(PlayerId playerId) const
        {
            const auto it = m_clients.find(playerId);
            return it == m_clients.end() ? nullptr : &it->second;
        }

        private:
        std::unordered_map<PlayerId, protocol::ClientCapability> m_clients;
    };
}
