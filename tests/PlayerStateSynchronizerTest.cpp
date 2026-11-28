
#include <cstdint>
#include <iostream>
#include <vector>

#include "samp_cj/server/PlayerStateSynchronizer.h"

using namespace samp_cj;

static int g_failedTests = 0;

static void Check(bool condition, const char *testName)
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

static void TestBuildSnapshot()
{
    server::PlayerStateManager manager;
    server::PlayerStateSynchronizer synchronizer(manager);

    Check(manager.Connect(10), "Connect player");

    character::BodyState body{};
    body.fat = 300;
    body.muscle = 700;

    Check(manager.UpdateBody(10, body), "Update body");

    character::ComponentItem torso{};
    torso.Set("tshirtwhite", "tshirt");

    Check(
        manager.UpdateComponent(
            10,
            character::ComponentSlot::Torso,
            torso),
        "Update torso");

    std::vector<std::uint8_t> packet;

    Check(
        synchronizer.BuildSnapshot(10, packet),
        "Build snapshot");

    Check(!packet.empty(), "Snapshot is not empty");

    character::PlayerCJState restored{};

    Check(
        protocol::DeserializePlayerCJState(packet, restored),
        "Deserialize snapshot");

    Check(restored.revision == 2, "Snapshot revision");
    Check(restored.body.fat == 300, "Snapshot body fat");
    Check(restored.body.muscle == 700, "Snapshot body muscle");

    const auto &restoredTorso =
        restored.appearance.Get(character::ComponentSlot::Torso);

    Check(
        restoredTorso.textureName == "tshirtwhite",
        "Snapshot torso texture");

    Check(
        restoredTorso.modelName == "tshirt",
        "Snapshot torso model");
}

static void TestSnapshotUpdates()
{
    server::PlayerStateManager manager;
    server::PlayerStateSynchronizer synchronizer(manager);

    manager.Connect(20);

    std::vector<std::uint8_t> firstPacket;
    Check(
        synchronizer.BuildSnapshot(20, firstPacket),
        "Build initial snapshot");

    character::PlayerCJState firstState{};

    Check(
        protocol::DeserializePlayerCJState(firstPacket, firstState),
        "Deserialize initial snapshot");

    Check(firstState.revision == 0, "Initial snapshot revision");

    character::ComponentItem tattoo{};
    tattoo.Set("4weed", "4WEED");

    Check(
        manager.UpdateComponent(
            20,
            character::ComponentSlot::Tattoo4,
            tattoo),
        "Update tattoo");

    std::vector<std::uint8_t> secondPacket;

    Check(
        synchronizer.BuildSnapshot(20, secondPacket),
        "Build updated snapshot");

    character::PlayerCJState secondState{};

    Check(
        protocol::DeserializePlayerCJState(secondPacket, secondState),
        "Deserialize updated snapshot");

    Check(secondState.revision == 1, "Updated snapshot revision");

    Check(
        secondState.appearance.Get(
                                  character::ComponentSlot::Tattoo4)
                .textureName == "4weed",
        "Updated snapshot tattoo");
}

static void TestUnknownPlayer()
{
    server::PlayerStateManager manager;
    server::PlayerStateSynchronizer synchronizer(manager);

    std::vector<std::uint8_t> packet{1, 2, 3};

    Check(
        !synchronizer.BuildSnapshot(999, packet),
        "Reject unknown player");

    Check(packet.empty(), "Clear output for unknown player");
}

static void TestSnapshotDoesNotConsumePendingDelta()
{
    server::PlayerStateManager manager;
    server::PlayerStateSynchronizer synchronizer(manager);

    manager.Connect(10);

    character::BodyState body{};
    body.fat = 300;
    body.muscle = 700;

    manager.UpdateBody(10, body);

    Check(
        manager.HasPendingDelta(10),
        "Pending delta exists before snapshot");

    std::vector<std::uint8_t> snapshot;

    Check(
        synchronizer.BuildSnapshot(10, snapshot),
        "Build snapshot while delta is pending");

    Check(
        manager.HasPendingDelta(10),
        "Snapshot does not consume pending delta");
}

static void TestBuildDelta()
{
    server::PlayerStateManager manager;
    server::PlayerStateSynchronizer synchronizer(manager);

    manager.Connect(10);

    character::ComponentItem torso{};
    torso.Set("tshirtwhite", "tshirt");

    character::BodyState body{};
    body.fat = 300;
    body.muscle = 700;

    manager.UpdateComponent(
        10,
        character::ComponentSlot::Torso,
        torso);

    manager.UpdateBody(10, body);

    std::vector<std::uint8_t> packet;

    Check(
        synchronizer.BuildDelta(10, packet),
        "Build delta");

    Check(!packet.empty(), "Delta packet is not empty");

    character::PlayerCJDelta restored{};

    Check(
        protocol::DeserializePlayerCJDelta(packet, restored),
        "Deserialize synchronized delta");

    Check(restored.revision == 2, "Synchronized delta revision");
    Check(restored.HasBody(), "Synchronized delta has body");
    Check(restored.HasAppearance(), "Synchronized delta has appearance");

    Check(restored.body.fat == 300, "Synchronized delta body fat");
    Check(restored.body.muscle == 700, "Synchronized delta body muscle");

    const auto torsoIndex =
        static_cast<std::size_t>(character::ComponentSlot::Torso);

    Check(
        restored.changedComponents[torsoIndex],
        "Synchronized delta contains torso");

    Check(
        restored.components[torsoIndex].textureName == "tshirtwhite",
        "Synchronized delta torso texture");

    Check(
        manager.HasPendingDelta(10),
        "BuildDelta does not consume pending before acknowledge");

    Check(
        manager.AcknowledgePendingDelta(10, restored.revision),
        "Acknowledge sent delta");

    Check(
        !manager.HasPendingDelta(10),
        "Acknowledge clears pending delta");

    packet.clear();

    Check(
        !synchronizer.BuildDelta(10, packet),
        "Cannot build delta without pending changes");

    Check(packet.empty(), "Empty delta output after no pending changes");
}

static void TestBuildDeltaAfterPreviousDelta()
{
    server::PlayerStateManager manager;
    server::PlayerStateSynchronizer synchronizer(manager);

    manager.Connect(10);

    character::ComponentItem torso{};
    torso.Set("tshirtwhite", "tshirt");

    Check(
        manager.UpdateComponent(
            10,
            character::ComponentSlot::Torso,
            torso),
        "First appearance update");

    std::vector<std::uint8_t> firstPacket;

    Check(
        synchronizer.BuildDelta(10, firstPacket),
        "Build first delta");

    character::PlayerCJDelta firstRestored{};
    Check(
        protocol::DeserializePlayerCJDelta(firstPacket, firstRestored),
        "Deserialize first delta");

    Check(
        manager.AcknowledgePendingDelta(10, firstRestored.revision),
        "Acknowledge first delta");

    character::ComponentItem tattoo{};
    tattoo.Set("4weed", "4WEED");

    Check(
        manager.UpdateComponent(
            10,
            character::ComponentSlot::Tattoo4,
            tattoo),
        "Second appearance update");

    std::vector<std::uint8_t> secondPacket;

    Check(
        synchronizer.BuildDelta(10, secondPacket),
        "Build second delta");

    character::PlayerCJDelta restored{};

    Check(
        protocol::DeserializePlayerCJDelta(secondPacket, restored),
        "Deserialize second delta");

    Check(restored.revision == 2, "Second delta revision");

    Check(
        restored.GetChangedComponentCount() == 1,
        "Second delta contains only new change");

    const auto tattooIndex =
        static_cast<std::size_t>(character::ComponentSlot::Tattoo4);

    Check(
        restored.changedComponents[tattooIndex],
        "Second delta contains tattoo");
}

static void TestBuildDeltaUnknownPlayer()
{
    server::PlayerStateManager manager;
    server::PlayerStateSynchronizer synchronizer(manager);

    std::vector<std::uint8_t> packet{1, 2, 3};

    Check(
        !synchronizer.BuildDelta(999, packet),
        "Reject delta for unknown player");

    Check(packet.empty(), "Clear delta output for unknown player");
}


int main()
{
    std::cout << "=== PlayerStateSynchronizer Tests ===\n\n";

    TestBuildSnapshot();
    TestSnapshotUpdates();
    TestUnknownPlayer();
    TestSnapshotDoesNotConsumePendingDelta();
    TestBuildDelta();
    TestBuildDeltaAfterPreviousDelta();
    TestBuildDeltaUnknownPlayer();

    std::cout << "\n=====================================\n";

    if (g_failedTests > 0)
    {
        std::cout << g_failedTests << " test(s) failed.\n";
        return 1;
    }

    std::cout << "All tests passed.\n";
    return 0;
}
