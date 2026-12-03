#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

namespace samp_cj::protocol
{
    // Single RakNet RPC ID used for every samp-cj message.
    // Other plugins on the same server may register other IDs; the magic
    // prefix below lets receivers discard anything that is not ours.
    constexpr std::uint8_t kRpcCJ = 200;

    constexpr std::uint8_t kEnvelopeMagic0 = 'C';
    constexpr std::uint8_t kEnvelopeMagic1 = 'J';
    constexpr std::size_t kEnvelopeHeaderSize = 3;

    enum class EnvelopeType : std::uint8_t
    {
        Snapshot = 1,
        Delta = 2,
        Reset = 3,
        ClientHello = 4
    };

    // Writes [magic 'C' 'J'][type] followed by payload.
    inline std::vector<std::uint8_t> WrapEnvelope(EnvelopeType type, const std::uint8_t* payload, std::size_t size)
    {
        std::vector<std::uint8_t> out;
        out.reserve(kEnvelopeHeaderSize + size);
        out.push_back(kEnvelopeMagic0);
        out.push_back(kEnvelopeMagic1);
        out.push_back(static_cast<std::uint8_t>(type));
        if (payload && size > 0)
            out.insert(out.end(), payload, payload + size);
        return out;
    }

    // Returns true only for buffers that carry our magic and a known type.
    // Anything else belongs to another plugin and must be ignored (not consumed).
    inline bool ParseEnvelope(const std::uint8_t* data, std::size_t size, EnvelopeType& type, const std::uint8_t*& payload, std::size_t& payloadSize)
    {
        if (!data || size < kEnvelopeHeaderSize) return false;
        if (data[0] != kEnvelopeMagic0 || data[1] != kEnvelopeMagic1) return false;

        const auto raw = data[2];
        if (raw < static_cast<std::uint8_t>(EnvelopeType::Snapshot) ||
            raw > static_cast<std::uint8_t>(EnvelopeType::ClientHello))
            return false;

        type = static_cast<EnvelopeType>(raw);
        payload = data + kEnvelopeHeaderSize;
        payloadSize = size - kEnvelopeHeaderSize;
        return true;
    }
}
