
#include <string>
#include <cstdint>
#include <iostream>
#include <vector>

#include "samp_cj/protocol/DeltaSerialization.h"

using namespace samp_cj;

static int g_failedTests = 0;

static void Check(bool condition, const char* testName)
{
    if (condition)
    {
        std::cout << "[PASS] " << testName << '\n';
    }
    else
    {
        std::cout << "[FAIL] " << testName << '\n';
        ++g_failedTests;
    }
}

static bool RoundTrip(
    const character::PlayerCJDelta& source,
    character::PlayerCJDelta& restored)
{
    std::vector<std::uint8_t> packet;

    if (!protocol::SerializePlayerCJDelta(source, packet))
        return false;

    return protocol::DeserializePlayerCJDelta(packet, restored);
}

static void TestBodyDelta()
{
    character::PlayerCJDelta delta{};

    delta.revision = 10;
    delta.flags = protocol::kDeltaBodyFlag;
    delta.body.fat = 300;
    delta.body.muscle = 700;

    character::PlayerCJDelta restored{};

    Check(
        RoundTrip(delta, restored),
        "Body delta round trip"
    );

    Check(restored.revision == 10, "Body revision");
    Check(restored.HasBody(), "Body flag");
    Check(!restored.HasAppearance(), "No appearance flag");
    Check(restored.body.fat == 300, "Body fat");
    Check(restored.body.muscle == 700, "Body muscle");
}

static void TestAppearanceDelta()
{
    character::PlayerCJDelta delta{};

    delta.revision = 11;
    delta.flags = protocol::kDeltaAppearanceFlag;

    delta.changedComponents[0] = true;
    delta.components[0].Set("tshirtwhite", "tshirt");

    character::PlayerCJDelta restored{};

    Check(
        RoundTrip(delta, restored),
        "Appearance delta round trip"
    );

    Check(restored.revision == 11, "Appearance revision");
    Check(!restored.HasBody(), "No body flag");
    Check(restored.HasAppearance(), "Appearance flag");

    Check(
        restored.GetChangedComponentCount() == 1,
        "One changed component"
    );

    const auto& torso =
        restored.components[0];

    Check(
        torso.textureName == "tshirtwhite",
        "Appearance texture"
    );

    Check(
        torso.modelName == "tshirt",
        "Appearance model"
    );
}

static void TestCombinedDelta()
{
    character::PlayerCJDelta delta{};

    delta.revision = 12;
    delta.flags =
        protocol::kDeltaBodyFlag |
        protocol::kDeltaAppearanceFlag;

    delta.body.fat = 500;
    delta.body.muscle = 250;

    delta.changedComponents[0] = true;
    delta.components[0].Set("tshirtwhite", "tshirt");

    delta.changedComponents[4] = true;
    delta.components[4].Set("4weed", "4WEED");

    character::PlayerCJDelta restored{};

    Check(
        RoundTrip(delta, restored),
        "Combined delta round trip"
    );

    Check(restored.HasBody(), "Combined body flag");
    Check(restored.HasAppearance(), "Combined appearance flag");

    Check(restored.body.fat == 500, "Combined body fat");
    Check(restored.body.muscle == 250, "Combined body muscle");

    Check(
        restored.GetChangedComponentCount() == 2,
        "Combined component count"
    );

    Check(
        restored.components[4].textureName == "4weed",
        "Combined tattoo texture"
    );
}

static void TestClearComponent()
{
    character::PlayerCJDelta delta{};

    delta.revision = 13;
    delta.flags = protocol::kDeltaAppearanceFlag;

    delta.changedComponents[0] = true;

    // Empty texture and model means remove this component.
    delta.components[0].Clear();

    character::PlayerCJDelta restored{};

    Check(
        RoundTrip(delta, restored),
        "Clear component round trip"
    );

    Check(
        restored.changedComponents[0],
        "Clear component remains marked as changed"
    );

    Check(
        !restored.components[0].IsEquipped(),
        "Clear component is empty"
    );
}

static void TestInvalidDeltas()
{
    character::PlayerCJDelta delta{};

    delta.revision = 20;
    delta.flags = protocol::kDeltaAppearanceFlag;

    delta.changedComponents[0] = true;
    delta.components[0].Set("tshirtwhite", "tshirt");

    std::vector<std::uint8_t> packet;

    Check(
        protocol::SerializePlayerCJDelta(delta, packet),
        "Prepare invalid packet test"
    );

    // Truncated packet.
    auto truncated = packet;
    truncated.pop_back();

    character::PlayerCJDelta output{};

    Check(
        !protocol::DeserializePlayerCJDelta(truncated, output),
        "Reject truncated packet"
    );

    // Invalid component slot.
    auto invalidSlot = packet;
    invalidSlot[9] = 18;

    Check(
        !protocol::DeserializePlayerCJDelta(invalidSlot, output),
        "Reject invalid component slot"
    );

    // Trailing bytes.
    auto trailing = packet;
    trailing.push_back(0xFF);

    Check(
        !protocol::DeserializePlayerCJDelta(trailing, output),
        "Reject trailing bytes"
    );

    // Wrong message type.
    auto wrongType = packet;
    wrongType[2] = 1;

    Check(
        !protocol::DeserializePlayerCJDelta(wrongType, output),
        "Reject wrong message type"
    );

    // Duplicate component slot.
    character::PlayerCJDelta twoComponents{};

    twoComponents.revision = 21;
    twoComponents.flags = protocol::kDeltaAppearanceFlag;

    twoComponents.changedComponents[0] = true;
    twoComponents.components[0].Set("tshirtwhite", "tshirt");

    twoComponents.changedComponents[1] = true;
    twoComponents.components[1].Set("shortskhaki", "shorts");

    std::vector<std::uint8_t> duplicatePacket;

    Check(
        protocol::SerializePlayerCJDelta(twoComponents, duplicatePacket),
        "Prepare duplicate slot test"
    );

    // Header: 8 bytes.
    // Count: 1 byte.
    // First component: slot + texture length/data + model length/data.
    const std::size_t secondSlotOffset =
        9 + 1 + 11 + 1 + 6;

    duplicatePacket[secondSlotOffset] = 0;

    Check(
        !protocol::DeserializePlayerCJDelta(duplicatePacket, output),
        "Reject duplicate component slot"
    );

    // Invalid ASCII name.
    character::PlayerCJDelta invalidName{};

    invalidName.revision = 22;
    invalidName.flags = protocol::kDeltaAppearanceFlag;
    invalidName.changedComponents[0] = true;

    invalidName.components[0].Set(
        std::string("shirt\n"),
        "tshirt"
    );

    Check(
        !protocol::SerializePlayerCJDelta(invalidName, packet),
        "Reject invalid ASCII name"
    );
}

int main()
{
    std::cout << "=== Delta Serialization Tests ===\n\n";

    TestBodyDelta();
    TestAppearanceDelta();
    TestCombinedDelta();
    TestClearComponent();
    TestInvalidDeltas();

    std::cout << "\n=================================\n";

    if (g_failedTests > 0)
    {
        std::cout << g_failedTests << " test(s) failed.\n";
        return 1;
    }

    std::cout << "All tests passed.\n";
    return 0;
}
