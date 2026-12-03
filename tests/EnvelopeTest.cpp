#include <cassert>
#include <cstdint>
#include <vector>

#include "samp_cj/protocol/Envelope.h"

using namespace samp_cj::protocol;

int main()
{
    const std::uint8_t body[] = {0x01, 0x02, 0x03};

    // Round trip keeps type and payload.
    const auto wire = WrapEnvelope(EnvelopeType::Delta, body, sizeof(body));
    EnvelopeType type{};
    const std::uint8_t* payload = nullptr;
    std::size_t payloadSize = 0;
    assert(ParseEnvelope(wire.data(), wire.size(), type, payload, payloadSize));
    assert(type == EnvelopeType::Delta);
    assert(payloadSize == sizeof(body));
    assert(payload[0] == 0x01 && payload[2] == 0x03);

    // Foreign payload (wrong magic) is rejected, so it is not consumed.
    const std::uint8_t foreign[] = {'X', 'Y', 1, 9, 9};
    assert(!ParseEnvelope(foreign, sizeof(foreign), type, payload, payloadSize));

    // Unknown type byte is rejected.
    const std::uint8_t unknownType[] = {'C', 'J', 0x7F, 0};
    assert(!ParseEnvelope(unknownType, sizeof(unknownType), type, payload, payloadSize));

    // Too short to hold the header is rejected.
    const std::uint8_t tooShort[] = {'C', 'J'};
    assert(!ParseEnvelope(tooShort, sizeof(tooShort), type, payload, payloadSize));

    // Empty payload is allowed (e.g. reset).
    const auto empty = WrapEnvelope(EnvelopeType::Reset, nullptr, 0);
    assert(ParseEnvelope(empty.data(), empty.size(), type, payload, payloadSize));
    assert(type == EnvelopeType::Reset && payloadSize == 0);

    return 0;
}
