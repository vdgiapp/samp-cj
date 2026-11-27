
#include <cstdint>
#include <iostream>

#include "samp_cj/client/RevisionTracker.h"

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

static void TestIsNewer()
{
    using client::RevisionTracker;

    Check(
        RevisionTracker::IsNewer(2, 1),
        "Newer revision");

    Check(
        !RevisionTracker::IsNewer(1, 1),
        "Equal revision is not newer");

    Check(
        !RevisionTracker::IsNewer(1, 2),
        "Older revision is not newer");

    Check(
        RevisionTracker::IsNewer(0, UINT32_MAX),
        "Revision wraparound");

    Check(
        !RevisionTracker::IsNewer(UINT32_MAX, 0),
        "Reject previous revision after wraparound");

    Check(
        !RevisionTracker::IsNewer(0x80000000u, 0),
        "Reject ambiguous half-range difference");
}

static void TestSnapshot()
{
    client::RevisionTracker tracker;

    Check(
        !tracker.HasSnapshot(10),
        "No snapshot initially");

    Check(
        tracker.AcceptSnapshot(10, 0),
        "Accept initial snapshot at revision zero");

    Check(
        tracker.HasSnapshot(10),
        "Snapshot registered");

    std::uint32_t revision = 999;

    Check(
        tracker.GetRevision(10, revision) && revision == 0,
        "Read initial revision");

    Check(
        tracker.AcceptSnapshot(10, 0),
        "Accept equal revision snapshot refresh");

    Check(
        tracker.AcceptSnapshot(10, 5),
        "Accept newer snapshot");

    Check(
        !tracker.AcceptSnapshot(10, 4),
        "Reject older snapshot");

    Check(
        tracker.GetRevision(10, revision) && revision == 5,
        "Rejected snapshot does not change revision");
}

static void TestDelta()
{
    client::RevisionTracker tracker;

    Check(
        tracker.AcceptDelta(10, 1) ==
            client::RevisionCheckResult::NoSnapshot,
        "Reject delta before snapshot");

    tracker.AcceptSnapshot(10, 5);

    Check(
        tracker.AcceptDelta(10, 6) ==
            client::RevisionCheckResult::Accepted,
        "Accept newer delta");

    Check(
        tracker.AcceptDelta(10, 6) ==
            client::RevisionCheckResult::NotNewer,
        "Reject duplicate delta");

    Check(
        tracker.AcceptDelta(10, 4) ==
            client::RevisionCheckResult::NotNewer,
        "Reject older delta");

    Check(
        tracker.AcceptDelta(10, 9) ==
            client::RevisionCheckResult::Accepted,
        "Accept revision jump");

    std::uint32_t revision = 0;

    Check(
        tracker.GetRevision(10, revision) && revision == 9,
        "Delta updates tracked revision");
}

static void TestDeltaWraparound()
{
    client::RevisionTracker tracker;

    tracker.AcceptSnapshot(10, UINT32_MAX - 1);

    Check(
        tracker.AcceptDelta(10, UINT32_MAX) ==
            client::RevisionCheckResult::Accepted,
        "Accept maximum revision");

    Check(
        tracker.AcceptDelta(10, 0) ==
            client::RevisionCheckResult::Accepted,
        "Accept wrapped revision zero");

    Check(
        tracker.AcceptDelta(10, 1) ==
            client::RevisionCheckResult::Accepted,
        "Accept revision after wraparound");

    Check(
        tracker.AcceptDelta(10, UINT32_MAX) ==
            client::RevisionCheckResult::NotNewer,
        "Reject old revision after wraparound");
}

static void TestMultiplePlayers()
{
    client::RevisionTracker tracker;

    tracker.AcceptSnapshot(10, 5);
    tracker.AcceptSnapshot(20, 100);

    Check(
        tracker.AcceptDelta(10, 6) ==
            client::RevisionCheckResult::Accepted,
        "Player 10 revision updated");

    Check(
        tracker.AcceptDelta(20, 101) ==
            client::RevisionCheckResult::Accepted,
        "Player 20 revision updated independently");

    std::uint32_t revision10 = 0;
    std::uint32_t revision20 = 0;

    tracker.GetRevision(10, revision10);
    tracker.GetRevision(20, revision20);

    Check(revision10 == 6, "Player 10 keeps its own revision");
    Check(revision20 == 101, "Player 20 keeps its own revision");
}

static void TestRemovePlayer()
{
    client::RevisionTracker tracker;

    tracker.AcceptSnapshot(10, 5);

    Check(
        tracker.RemovePlayer(10),
        "Remove tracked player");

    Check(
        !tracker.HasSnapshot(10),
        "Removed player has no snapshot");

    Check(
        !tracker.RemovePlayer(10),
        "Reject duplicate removal");

    Check(
        tracker.AcceptDelta(10, 6) ==
            client::RevisionCheckResult::NoSnapshot,
        "Delta rejected after player removal");
}

static void TestClear()
{
    client::RevisionTracker tracker;

    tracker.AcceptSnapshot(10, 1);
    tracker.AcceptSnapshot(20, 2);

    tracker.Clear();

    Check(tracker.GetPlayerCount() == 0, "Clear all tracked players");
    Check(!tracker.HasSnapshot(10), "Player 10 removed by clear");
    Check(!tracker.HasSnapshot(20), "Player 20 removed by clear");
}

int main()
{
    std::cout << "=== RevisionTracker Tests ===\n\n";

    TestIsNewer();
    TestSnapshot();
    TestDelta();
    TestDeltaWraparound();
    TestMultiplePlayers();
    TestRemovePlayer();
    TestClear();

    std::cout << "\n=============================\n";

    if (g_failedTests > 0)
    {
        std::cout << g_failedTests << " test(s) failed.\n";
        return 1;
    }

    std::cout << "All tests passed.\n";
    return 0;
}
