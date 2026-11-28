
#include <cstdint>
#include <iostream>

#include "samp_cj/server/PlayerStateManager.h"
#include "samp_cj/character/PlayerCJDeltaValidation.h"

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

static void TestConnection()
{
    server::PlayerStateManager manager;

    Check(manager.Connect(10), "Connect player");
    Check(manager.Has(10), "Player exists");
    Check(!manager.Connect(10), "Reject duplicate connection");
    Check(manager.GetPlayerCount() == 1, "Player count");

    Check(!manager.HasPendingDelta(10), "No pending delta after connection");

    Check(manager.Disconnect(10), "Disconnect player");
    Check(!manager.Has(10), "Player removed");
    Check(!manager.Disconnect(10), "Reject duplicate disconnect");
    Check(manager.GetPlayerCount() == 0, "Empty player count");
}

static void TestUpdateBody()
{
    server::PlayerStateManager manager;
    manager.Connect(10);

    character::BodyState body{};
    body.fat = 300;
    body.muscle = 700;

    Check(manager.UpdateBody(10, body), "Update body");

    const auto* state = manager.Find(10);

    Check(state != nullptr, "Find player after body update");
    Check(state && state->body.fat == 300, "Body fat updated");
    Check(state && state->body.muscle == 700, "Body muscle updated");
    Check(state && state->revision == 1, "Revision after body update");

    Check(!manager.UpdateBody(10, body), "Reject unchanged body");

    state = manager.Find(10);
    Check(state && state->revision == 1, "Revision unchanged");

    character::BodyState invalidBody{};
    invalidBody.fat = 1001;

    Check(!manager.UpdateBody(10, invalidBody), "Reject invalid body");
    Check(!manager.UpdateBody(999, body), "Reject update for unknown player");

    Check(manager.HasPendingDelta(10), "Body update creates pending delta");
}

static void TestUpdateComponent()
{
    server::PlayerStateManager manager;
    manager.Connect(10);

    character::ComponentItem torso{};
    torso.Set("tshirtwhite", "tshirt");

    Check(
        manager.UpdateComponent(
            10,
            character::ComponentSlot::Torso,
            torso),
        "Update torso");

    const auto* state = manager.Find(10);

    Check(
        state &&
        state->appearance.Get(character::ComponentSlot::Torso).textureName
            == "tshirtwhite",
        "Torso texture updated");

    Check(
        state &&
        state->appearance.Get(character::ComponentSlot::Torso).modelName
            == "tshirt",
        "Torso model updated");

    Check(state && state->revision == 1, "Revision after component update");

    Check(
        !manager.UpdateComponent(
            10,
            character::ComponentSlot::Torso,
            torso),
        "Reject unchanged component");

    Check(
        manager.Find(10)->revision == 1,
        "Revision unchanged after duplicate component");

    character::ComponentItem tattoo{};
    tattoo.Set("4weed", "4WEED");

    Check(
        manager.UpdateComponent(
            10,
            character::ComponentSlot::Tattoo4,
            tattoo),
        "Update tattoo");

    Check(manager.Find(10)->revision == 2, "Revision after tattoo update");
}

static void TestInvalidComponent()
{
    server::PlayerStateManager manager;
    manager.Connect(10);

    character::ComponentItem invalidName{};
    invalidName.Set("invalid name", "tshirt");

    Check(
        !manager.UpdateComponent(
            10,
            character::ComponentSlot::Torso,
            invalidName),
        "Reject component with whitespace");

    character::ComponentItem incomplete{};
    incomplete.textureName = "tshirtwhite";

    Check(
        !manager.UpdateComponent(
            10,
            character::ComponentSlot::Torso,
            incomplete),
        "Reject incomplete component");

    Check(
        !manager.UpdateComponent(
            10,
            static_cast<character::ComponentSlot>(255),
            character::ComponentItem{}),
        "Reject invalid component slot");

    Check(
        !manager.UpdateComponent(
            999,
            character::ComponentSlot::Torso,
            character::ComponentItem{}),
        "Reject component update for unknown player");

    const auto* state = manager.Find(10);

    Check(state && state->revision == 0, "Invalid updates do not change revision");
    Check(!manager.HasPendingDelta(10), "Invalid updates do not create pending delta");
}

static void TestPendingDeltaBody()
{
    server::PlayerStateManager manager;
    manager.Connect(10);

    character::BodyState body{};
    body.fat = 300;
    body.muscle = 700;

    manager.UpdateBody(10, body);

    character::PlayerCJDelta delta{};

    Check(
        manager.TakePendingDelta(10, delta),
        "Take body pending delta");

    Check(delta.HasBody(), "Body delta flag is set");
    Check(!delta.HasAppearance(), "Appearance delta flag is not set");
    Check(delta.body.fat == 300, "Delta body fat");
    Check(delta.body.muscle == 700, "Delta body muscle");
    Check(delta.revision == 1, "Delta revision");

    Check(
        !manager.HasPendingDelta(10),
        "Pending delta cleared after taking");

    Check(
        !manager.TakePendingDelta(10, delta),
        "Cannot take empty pending delta");
}

static void TestPendingDeltaMerge()
{
    server::PlayerStateManager manager;
    manager.Connect(10);

    character::ComponentItem torso{};
    torso.Set("tshirtwhite", "tshirt");

    character::ComponentItem pants{};
    pants.Set("cutoffchinosblue", "cutoff");

    character::BodyState body{};
    body.fat = 300;
    body.muscle = 700;

    manager.UpdateComponent(
        10,
        character::ComponentSlot::Torso,
        torso);

    manager.UpdateComponent(
        10,
        character::ComponentSlot::Legs,
        pants);

    manager.UpdateBody(10, body);

    character::PlayerCJDelta delta{};

    Check(
        manager.TakePendingDelta(10, delta),
        "Take merged pending delta");

    Check(delta.HasBody(), "Merged delta has body");
    Check(delta.HasAppearance(), "Merged delta has appearance");

    Check(
        delta.GetChangedComponentCount() == 2,
        "Merged delta has two changed components");

    const auto torsoIndex =
        static_cast<std::size_t>(character::ComponentSlot::Torso);

    const auto legsIndex =
        static_cast<std::size_t>(character::ComponentSlot::Legs);

    Check(
        delta.changedComponents[torsoIndex],
        "Torso marked as changed");

    Check(
        delta.changedComponents[legsIndex],
        "Legs marked as changed");

    Check(
        delta.components[torsoIndex].textureName == "tshirtwhite",
        "Merged delta contains torso data");

    Check(
        delta.components[legsIndex].textureName == "cutoffchinosblue",
        "Merged delta contains legs data");

    Check(delta.body.fat == 300, "Merged delta contains body fat");
    Check(delta.body.muscle == 700, "Merged delta contains body muscle");
    Check(delta.revision == 3, "Merged delta has latest revision");
}

static void TestPendingDeltaOverwrite()
{
    server::PlayerStateManager manager;
    manager.Connect(10);

    character::ComponentItem first{};
    first.Set("tshirtwhite", "tshirt");

    character::ComponentItem second{};
    second.Set("4weed", "4WEED");

    manager.UpdateComponent(
        10,
        character::ComponentSlot::Torso,
        first);

    manager.UpdateComponent(
        10,
        character::ComponentSlot::Torso,
        second);

    character::PlayerCJDelta delta{};

    Check(
        manager.TakePendingDelta(10, delta),
        "Take overwritten component delta");

    const auto index =
        static_cast<std::size_t>(character::ComponentSlot::Torso);

    Check(
        delta.GetChangedComponentCount() == 1,
        "Overwritten component counted once");

    Check(
        delta.components[index].textureName == "4weed",
        "Delta keeps latest component texture");

    Check(
        delta.components[index].modelName == "4WEED",
        "Delta keeps latest component model");

    Check(delta.revision == 2, "Overwritten delta has latest revision");
}

static void TestPendingDeltaDisconnect()
{
    server::PlayerStateManager manager;
    manager.Connect(10);

    character::BodyState body{};
    body.fat = 500;

    manager.UpdateBody(10, body);

    Check(manager.HasPendingDelta(10), "Pending delta exists before disconnect");

    Check(manager.Disconnect(10), "Disconnect player with pending delta");

    Check(!manager.Has(10), "Disconnected player state removed");
    Check(!manager.HasPendingDelta(10), "Disconnected player pending delta removed");

    character::PlayerCJDelta delta{};

    Check(
        !manager.TakePendingDelta(10, delta),
        "Cannot take delta after disconnect");
}

static void TestAtomicResets()
{
    server::PlayerStateManager manager;
    manager.Connect(10);

    Check(!manager.ResetAppearance(10), "Reject unchanged appearance reset");
    Check(!manager.ResetBody(10), "Reject unchanged body reset");
    Check(!manager.ResetCharacter(10), "Reject unchanged character reset");

    character::ComponentItem torso{};
    torso.Set("tshirtwhite", "tshirt");
    character::ComponentItem tattoo{};
    tattoo.Set("4weed", "4WEED");
    character::BodyState body{};
    body.fat = 300;
    body.muscle = 700;

    manager.UpdateComponent(10, character::ComponentSlot::Torso, torso);
    manager.UpdateComponent(10, character::ComponentSlot::Tattoo4, tattoo);
    manager.UpdateBody(10, body);

    character::PlayerCJDelta setup{};
    manager.TakePendingDelta(10, setup);

    Check(manager.ResetCharacter(10), "Reset complete character");

    const auto* state = manager.Find(10);
    Check(state && state->revision == 4, "Character reset increments revision once");
    Check(state && state->body.fat == 0 && state->body.muscle == 0, "Character reset clears body");
    Check(state && state->appearance.Get(character::ComponentSlot::Torso).textureName == "player_torso", "Character reset restores default torso");
    Check(state && !state->appearance.Get(character::ComponentSlot::Tattoo4).IsEquipped(), "Character reset clears tattoo");

    character::PlayerCJDelta reset{};
    Check(manager.CopyPendingDelta(10, reset), "Character reset creates delta");
    Check(reset.revision == 4, "Reset delta revision");
    Check(reset.HasBody() && reset.HasAppearance(), "Reset delta contains both groups");
    Check(reset.GetChangedComponentCount() == 2, "Reset delta contains cleared components");
    Check(character::IsValidPlayerCJDelta(reset), "Reset delta is valid");
}

static void TestInitialRevision()
{
    server::PlayerStateManager manager;
    manager.Connect(10);

    Check(
        manager.Find(10)->revision == 0,
        "Initial revision is zero");
    Check(
        manager.Find(10)->appearance.Get(character::ComponentSlot::Torso).textureName == "player_torso",
        "Initial state contains default torso");
    Check(
        manager.Find(10)->appearance.Get(character::ComponentSlot::Legs).textureName == "jeansdenim",
        "Initial state contains default legs");
}

int main()
{
    std::cout << "=== PlayerStateManager Tests ===\n\n";

    TestConnection();
    TestUpdateBody();
    TestUpdateComponent();
    TestInvalidComponent();

    TestPendingDeltaBody();
    TestPendingDeltaMerge();
    TestPendingDeltaOverwrite();
    TestPendingDeltaDisconnect();
    TestAtomicResets();

    TestInitialRevision();

    std::cout << "\n===============================\n";

    if (g_failedTests > 0)
    {
        std::cout << g_failedTests << " test(s) failed.\n";
        return 1;
    }

    std::cout << "All tests passed.\n";
    return 0;
}
