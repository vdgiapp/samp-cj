
#include <array>
#include <cassert>
#include <cstdint>
#include <iostream>

#include "samp_cj/client/ClientPedApplier.h"

using namespace samp_cj;

class FakePedBackend final : public client::IPedAppearanceBackend
{
public:
    bool pedValid = true;
    std::uint16_t skinId = 0;

    bool bodySuccess = true;
    bool componentSuccess = true;
    bool rebuildSuccess = true;

    int bodyApplyCount = 0;
    int componentApplyCount = 0;
    int rebuildCount = 0;

    character::BodyState appliedBody{};

    std::array<bool, character::kComponentCount> appliedSlots{};

    bool IsPedValid(client::PedHandle handle) const override
    {
        return pedValid;
    }

    std::uint16_t GetPedSkin(client::PedHandle handle) const override
    {
        return skinId;
    }

    bool ApplyBody(
        client::PedHandle handle,
        const character::BodyState& body) override
    {
        ++bodyApplyCount;
        appliedBody = body;
        return bodySuccess;
    }

    bool ApplyComponent(
        client::PedHandle handle,
        character::ComponentSlot slot,
        const character::ComponentItem& component) override
    {
        ++componentApplyCount;

        appliedSlots[static_cast<std::size_t>(slot)] = true;

        return componentSuccess;
    }

    bool RebuildPed(client::PedHandle handle) override
    {
        ++rebuildCount;
        return rebuildSuccess;
    }
};

static void TestApplyCompleteState()
{
    FakePedBackend backend;
    client::ClientPedApplier applier(backend);

    character::PlayerCJState state;
    state.body.fat = 300;
    state.body.muscle = 700;

    state.appearance.Get(character::ComponentSlot::Torso)
        .Set("tshirtwhite", "tshirt");

    const auto result = applier.Apply(
        client::PedHandle::Remote(1),
        state);

    assert(result == client::PedApplyResult::Applied);

    assert(backend.bodyApplyCount == 1);
    assert(backend.appliedBody.fat == 300);
    assert(backend.appliedBody.muscle == 700);

    assert(backend.componentApplyCount ==
        static_cast<int>(character::kComponentCount));

    assert(backend.rebuildCount == 1);

    for (bool applied : backend.appliedSlots)
        assert(applied);
}

static void TestInvalidPed()
{
    FakePedBackend backend;
    backend.pedValid = false;

    client::ClientPedApplier applier(backend);
    character::PlayerCJState state;

    assert(applier.Apply(client::PedHandle::Remote(1), state) ==
        client::PedApplyResult::InvalidPed);

    assert(backend.bodyApplyCount == 0);
    assert(backend.componentApplyCount == 0);
    assert(backend.rebuildCount == 0);
}

static void TestRejectNonCJ()
{
    FakePedBackend backend;
    backend.skinId = 7;

    client::ClientPedApplier applier(backend);
    character::PlayerCJState state;

    assert(applier.Apply(client::PedHandle::Remote(1), state) ==
        client::PedApplyResult::NotCJ);

    assert(backend.bodyApplyCount == 0);
    assert(backend.componentApplyCount == 0);
    assert(backend.rebuildCount == 0);
}

static void TestInvalidState()
{
    FakePedBackend backend;
    client::ClientPedApplier applier(backend);

    character::PlayerCJState state;
    state.body.fat = 1001;

    assert(applier.Apply(client::PedHandle::Remote(1), state) ==
        client::PedApplyResult::InvalidState);

    assert(backend.bodyApplyCount == 0);
    assert(backend.componentApplyCount == 0);
    assert(backend.rebuildCount == 0);
}

static void TestBodyFailure()
{
    FakePedBackend backend;
    backend.bodySuccess = false;

    client::ClientPedApplier applier(backend);
    character::PlayerCJState state;

    assert(applier.Apply(client::PedHandle::Remote(1), state) ==
        client::PedApplyResult::BackendFailure);

    assert(backend.bodyApplyCount == 1);
    assert(backend.componentApplyCount == 0);
    assert(backend.rebuildCount == 0);
}

static void TestComponentFailure()
{
    FakePedBackend backend;
    backend.componentSuccess = false;

    client::ClientPedApplier applier(backend);
    character::PlayerCJState state;

    assert(applier.Apply(client::PedHandle::Remote(1), state) ==
        client::PedApplyResult::BackendFailure);

    assert(backend.bodyApplyCount == 1);
    assert(backend.componentApplyCount == 1);
    assert(backend.rebuildCount == 0);
}

static void TestRebuildFailure()
{
    FakePedBackend backend;
    backend.rebuildSuccess = false;

    client::ClientPedApplier applier(backend);
    character::PlayerCJState state;

    assert(applier.Apply(client::PedHandle::Remote(1), state) ==
        client::PedApplyResult::BackendFailure);

    assert(backend.bodyApplyCount == 1);
    assert(backend.componentApplyCount ==
        static_cast<int>(character::kComponentCount));
    assert(backend.rebuildCount == 1);
}

static void TestApplyLocalPed()
{
    FakePedBackend backend;
    client::ClientPedApplier applier(backend);

    character::PlayerCJState state{};

    const auto result = applier.Apply(
        client::PedHandle::Local(),
        state);

    assert(result == client::PedApplyResult::Applied);
}

int main()
{
    TestApplyCompleteState();
    TestInvalidPed();
    TestRejectNonCJ();
    TestInvalidState();
    TestBodyFailure();
    TestComponentFailure();
    TestRebuildFailure();
    TestApplyLocalPed();

    std::cout << "All ClientPedApplier tests passed.\n";
    return 0;
}
