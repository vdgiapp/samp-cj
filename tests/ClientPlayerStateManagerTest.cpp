#include <cassert>
#include <cstdint>
#include <iostream>

#include "samp_cj/client/ClientPlayerStateManager.h"

using namespace samp_cj;

static void TestApplySnapshot()
{
    client::ClientPlayerStateManager manager;

    character::PlayerCJState snapshot;
    snapshot.revision = 10;
    snapshot.body.fat = 300;
    snapshot.body.muscle = 700;

    const auto result = manager.ApplySnapshot(1, snapshot);

    assert(result == client::StateApplyResult::Accepted);
    assert(manager.Has(1));

    const auto* state = manager.Find(1);

    assert(state != nullptr);
    assert(state->revision == 10);
    assert(state->body.fat == 300);
    assert(state->body.muscle == 700);
}

static void TestRejectOlderSnapshot()
{
    client::ClientPlayerStateManager manager;

    character::PlayerCJState first;
    first.revision = 10;

    character::PlayerCJState older;
    older.revision = 9;

    assert(manager.ApplySnapshot(1, first) ==
        client::StateApplyResult::Accepted);

    assert(manager.ApplySnapshot(1, older) ==
        client::StateApplyResult::NotNewer);

    assert(manager.Find(1)->revision == 10);
}

static void TestApplyBodyDelta()
{
    client::ClientPlayerStateManager manager;

    character::PlayerCJState snapshot;
    snapshot.revision = 10;
    snapshot.body.fat = 100;
    snapshot.body.muscle = 200;

    assert(manager.ApplySnapshot(1, snapshot) ==
        client::StateApplyResult::Accepted);

    character::PlayerCJDelta delta;
    delta.revision = 11;
    delta.flags = protocol::kDeltaBodyFlag;
    delta.body.fat = 500;
    delta.body.muscle = 800;

    assert(manager.ApplyDelta(1, delta) ==
        client::StateApplyResult::Accepted);

    const auto* state = manager.Find(1);

    assert(state->revision == 11);
    assert(state->body.fat == 500);
    assert(state->body.muscle == 800);
}

static void TestApplyAppearanceDelta()
{
    client::ClientPlayerStateManager manager;

    character::PlayerCJState snapshot;
    snapshot.revision = 1;

    assert(manager.ApplySnapshot(1, snapshot) ==
        client::StateApplyResult::Accepted);

    character::PlayerCJDelta delta;
    delta.revision = 2;
    delta.flags = protocol::kDeltaAppearanceFlag;

    delta.changedComponents[0] = true;
    delta.components[0].Set("tshirtwhite", "tshirt");

    assert(manager.ApplyDelta(1, delta) ==
        client::StateApplyResult::Accepted);

    const auto* state = manager.Find(1);

    assert(state->revision == 2);

    const auto& torso = state->appearance.Get(
        character::ComponentSlot::Torso);

    assert(torso.textureName == "tshirtwhite");
    assert(torso.modelName == "tshirt");
}

static void TestApplyResetDelta()
{
    client::ClientPlayerStateManager manager;

    character::PlayerCJState snapshot;
    snapshot.revision = 10;
    snapshot.body.fat = 300;
    snapshot.body.muscle = 700;
    snapshot.appearance.Get(character::ComponentSlot::Torso).Set("tshirtwhite", "tshirt");

    assert(manager.ApplySnapshot(1, snapshot) == client::StateApplyResult::Accepted);

    character::PlayerCJDelta delta;
    delta.Clear();
    delta.revision = 11;
    delta.flags = protocol::kDeltaBodyFlag | protocol::kDeltaAppearanceFlag;
    delta.body.Reset();
    delta.changedComponents[0] = true;
    delta.components[0].Clear();

    assert(manager.ApplyDelta(1, delta) == client::StateApplyResult::Accepted);
    assert(manager.Find(1)->revision == 11);
    assert(manager.Find(1)->body.fat == 0);
    assert(!manager.Find(1)->appearance.Get(character::ComponentSlot::Torso).IsEquipped());
}

static void TestDeltaBeforeSnapshot()
{
    client::ClientPlayerStateManager manager;

    character::PlayerCJDelta delta;
    delta.revision = 1;
    delta.flags = protocol::kDeltaBodyFlag;

    assert(manager.ApplyDelta(1, delta) ==
        client::StateApplyResult::NoSnapshot);
}

static void TestRejectDuplicateAndOlderDelta()
{
    client::ClientPlayerStateManager manager;

    character::PlayerCJState snapshot;
    snapshot.revision = 10;

    assert(manager.ApplySnapshot(1, snapshot) ==
        client::StateApplyResult::Accepted);

    character::PlayerCJDelta delta;
    delta.revision = 11;
    delta.flags = protocol::kDeltaBodyFlag;
    delta.body.fat = 400;

    assert(manager.ApplyDelta(1, delta) ==
        client::StateApplyResult::Accepted);

    assert(manager.ApplyDelta(1, delta) ==
        client::StateApplyResult::NotNewer);

    delta.revision = 9;

    assert(manager.ApplyDelta(1, delta) ==
        client::StateApplyResult::NotNewer);

    assert(manager.Find(1)->revision == 11);
    assert(manager.Find(1)->body.fat == 400);
}

static void TestRevisionWraparound()
{
    client::ClientPlayerStateManager manager;

    character::PlayerCJState snapshot;
    snapshot.revision = UINT32_MAX;

    assert(manager.ApplySnapshot(1, snapshot) ==
        client::StateApplyResult::Accepted);

    character::PlayerCJDelta delta;
    delta.revision = 0;
    delta.flags = protocol::kDeltaBodyFlag;
    delta.body.fat = 600;

    assert(manager.ApplyDelta(1, delta) ==
        client::StateApplyResult::Accepted);

    assert(manager.Find(1)->revision == 0);
    assert(manager.Find(1)->body.fat == 600);
}

static void TestRemovePlayer()
{
    client::ClientPlayerStateManager manager;

    character::PlayerCJState snapshot;
    snapshot.revision = 1;

    assert(manager.ApplySnapshot(1, snapshot) ==
        client::StateApplyResult::Accepted);

    assert(manager.GetPlayerCount() == 1);
    assert(manager.RemovePlayer(1));
    assert(!manager.Has(1));
    assert(manager.GetPlayerCount() == 0);
}

static void TestMultiplePlayers()
{
    client::ClientPlayerStateManager manager;

    character::PlayerCJState first;
    first.revision = 5;
    first.body.fat = 100;

    character::PlayerCJState second;
    second.revision = 20;
    second.body.fat = 900;

    assert(manager.ApplySnapshot(1, first) ==
        client::StateApplyResult::Accepted);

    assert(manager.ApplySnapshot(2, second) ==
        client::StateApplyResult::Accepted);

    assert(manager.GetPlayerCount() == 2);
    assert(manager.Find(1)->body.fat == 100);
    assert(manager.Find(2)->body.fat == 900);
}

static void TestClear()
{
    client::ClientPlayerStateManager manager;

    character::PlayerCJState snapshot;
    snapshot.revision = 1;

    assert(manager.ApplySnapshot(1, snapshot) ==
        client::StateApplyResult::Accepted);

    manager.Clear();

    assert(manager.GetPlayerCount() == 0);
    assert(!manager.Has(1));
}

int main()
{
    TestApplySnapshot();
    TestRejectOlderSnapshot();
    TestApplyBodyDelta();
    TestApplyAppearanceDelta();
    TestApplyResetDelta();
    TestDeltaBeforeSnapshot();
    TestRejectDuplicateAndOlderDelta();
    TestRevisionWraparound();
    TestRemovePlayer();
    TestMultiplePlayers();
    TestClear();

    std::cout << "All ClientPlayerStateManager tests passed.\n";
    return 0;
}