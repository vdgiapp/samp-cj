
#include <cstdint>
#include <iostream>
#include <string>
#include <vector>

#include "samp_cj/protocol/Serialization.h"

using namespace samp_cj;

static bool TestRoundTrip()
{
    character::PlayerCJState original{};

    original.revision = 5;
    original.body.fat = 300;
    original.body.muscle = 700;

    original.appearance.Get(
        character::ComponentSlot::Torso
    ).Set("tshirtwhite", "tshirt");

    original.appearance.Get(
        character::ComponentSlot::Tattoo4
    ).Set("4weed", "4WEED");

    std::vector<std::uint8_t> buffer;

    if (!protocol::SerializePlayerCJState(original, buffer))
    {
        std::cout << "[FAIL] Serialize\n";
        return false;
    }

    character::PlayerCJState restored{};

    if (!protocol::DeserializePlayerCJState(buffer, restored))
    {
        std::cout << "[FAIL] Deserialize\n";
        return false;
    }

    const auto& originalTorso =
        original.appearance.Get(character::ComponentSlot::Torso);

    const auto& restoredTorso =
        restored.appearance.Get(character::ComponentSlot::Torso);

    const auto& originalTattoo =
        original.appearance.Get(character::ComponentSlot::Tattoo4);

    const auto& restoredTattoo =
        restored.appearance.Get(character::ComponentSlot::Tattoo4);

    const bool equal =
        original.revision == restored.revision &&
        original.body.fat == restored.body.fat &&
        original.body.muscle == restored.body.muscle &&
        originalTorso.textureName == restoredTorso.textureName &&
        originalTorso.modelName == restoredTorso.modelName &&
        originalTattoo.textureName == restoredTattoo.textureName &&
        originalTattoo.modelName == restoredTattoo.modelName;

    if (!equal)
    {
        std::cout << "[FAIL] Round-trip values mismatch\n";
        return false;
    }

    std::cout << "[PASS] Round-trip\n";
    std::cout << "Payload size: " << buffer.size() << '\n';
    std::cout << "Revision: " << restored.revision << '\n';
    std::cout << "Fat: " << restored.body.fat << '\n';
    std::cout << "Muscle: " << restored.body.muscle << '\n';
    std::cout << "Torso: "
              << restoredTorso.textureName << " / "
              << restoredTorso.modelName << '\n';
    std::cout << "Tattoo: "
              << restoredTattoo.textureName << " / "
              << restoredTattoo.modelName << '\n';

    return true;
}

static bool TestInvalidPayload(
    const std::string& name,
    const std::vector<std::uint8_t>& buffer)
{
    character::PlayerCJState output{};

    const bool result =
        protocol::DeserializePlayerCJState(buffer, output);

    if (result)
    {
        std::cout << "[FAIL] " << name << " was accepted\n";
        return false;
    }

    std::cout << "[PASS] " << name << " rejected\n";
    return true;
}

static bool TestInvalidInputs()
{
    character::PlayerCJState original{};

    original.revision = 10;
    original.body.fat = 100;
    original.body.muscle = 200;

    original.appearance.Get(
        character::ComponentSlot::Torso
    ).Set("tshirtwhite", "tshirt");

    std::vector<std::uint8_t> validBuffer;

    if (!protocol::SerializePlayerCJState(original, validBuffer))
        return false;

    bool success = true;

    // Invalid protocol version.
    auto badVersion = validBuffer;
    badVersion[0] = 99;

    success &= TestInvalidPayload(
        "Invalid version", badVersion);

    // Truncated payload.
    auto truncated = validBuffer;
    truncated.pop_back();

    success &= TestInvalidPayload(
        "Truncated payload", truncated);

    // Unexpected trailing byte.
    auto trailing = validBuffer;
    trailing.push_back(0);

    success &= TestInvalidPayload(
        "Trailing byte", trailing);

    // Invalid non-ASCII character in torso texture.
    auto invalidAscii = validBuffer;
    invalidAscii[16] = 0xFF;

    success &= TestInvalidPayload(
        "Invalid ASCII", invalidAscii);

    // Texture name length exceeds 64 bytes.
    auto oversizedName = validBuffer;
    oversizedName[15] = 65;

    success &= TestInvalidPayload(
        "Oversized texture name", oversizedName);

    // Invalid body value.
    auto invalidBody = original;
    invalidBody.body.fat = 1001;

    std::vector<std::uint8_t> output;

    if (protocol::SerializePlayerCJState(invalidBody, output))
    {
        std::cout << "[FAIL] Invalid body was serialized\n";
        success = false;
    }
    else
    {
        std::cout << "[PASS] Invalid body rejected\n";
    }

    // Only one of the component names is present.
    auto incompleteComponent = original;
    incompleteComponent.appearance.Get(
        character::ComponentSlot::Torso
    ).modelName.clear();

    if (protocol::SerializePlayerCJState(incompleteComponent, output))
    {
        std::cout << "[FAIL] Incomplete component was serialized\n";
        success = false;
    }
    else
    {
        std::cout << "[PASS] Incomplete component rejected\n";
    }

    return success;
}

int main()
{
    std::cout << "=== Serialization Protocol v3 Tests ===\n";

    const bool roundTrip = TestRoundTrip();
    const bool invalidInputs = TestInvalidInputs();

    std::cout << "\n=== Result ===\n";

    if (roundTrip && invalidInputs)
    {
        std::cout << "ALL TESTS PASSED\n";
        return 0;
    }

    std::cout << "TESTS FAILED\n";
    return 1;
}
