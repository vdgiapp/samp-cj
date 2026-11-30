#include <cassert>
#include <cstdint>

#include "samp_cj/protocol/ClientCapability.h"
#include "samp_cj/server/ClientCapabilityManager.h"

int main()
{
    std::uint8_t payload[samp_cj::protocol::kClientHelloPayloadSize]{};
    samp_cj::protocol::SerializeClientHello(payload);

    samp_cj::protocol::ClientCapability capability;
    assert(samp_cj::protocol::DeserializeClientHello(payload, sizeof(payload), capability));
    assert(capability.connected);
    assert(capability.major == 1);
    assert(capability.minor == 0);
    assert(capability.patch == 1);
    assert(capability.IsCompatible());

    samp_cj::server::ClientCapabilityManager manager;
    manager.Connect(7);
    assert(manager.AcceptHello(7, payload, sizeof(payload)));
    assert(manager.Find(7)->IsCompatible());
    manager.Disconnect(7);
    assert(manager.Find(7) == nullptr);

    return 0;
}
