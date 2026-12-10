#include "TestFramework.h"

#include "../src/sim/RandomEvents.h"
#include "../src/io/TrackLoader.h"
#include "../src/algo/Bfs.h"

#include <cstring>

// Random events (sim/RandomEvents) and the fairness rules they promise.
// The API-level random-circuit tests are in test_random_api.cpp (the API's
// global types clash with namespace model's).

namespace
{
    const char* kCircuitPaths[3] =
    {
        "data/circuits/c1_harbor.trk",
        "data/circuits/c2_twinpeaks.trk",
        "data/circuits/c3_downtown.trk",
    };

    bool Load(const char* path, io::TrackData* data)
    {
        int line = 0;
        char message[200];
        return io::LoadTrackFile(path, data, &line, message, sizeof(message)) == io::LoadResult::Ok;
    }

    bool SameStream(const DynArray<io::ScriptedEvent>& a, const DynArray<io::ScriptedEvent>& b)
    {
        if (a.Size() != b.Size()) return false;
        for (int i = 0; i < a.Size(); ++i)
        {
            if (a[i].triggerTimeMs != b[i].triggerTimeMs || a[i].target != b[i].target
                || a[i].durationMs != b[i].durationMs || strcmp(a[i].type.CStr(), b[i].type.CStr()) != 0)
            {
                return false;
            }
        }
        return true;
    }

    bool Is(const io::ScriptedEvent& e, const char* type)
    {
        return strcmp(e.type.CStr(), type) == 0;
    }

    // Start -> CP1 -> ... -> CPk -> Finish and Finish -> CP1 all reachable.
    bool TrackDrivable(const model::Graph& g)
    {
        int start = -1;
        int finish = -1;
        int maxOrder = -1;
        for (int i = 0; i < g.VertexCount(); ++i)
        {
            if (g.GetVertex(i).type == model::VertexType::Start) start = i;
            if (g.GetVertex(i).type == model::VertexType::Finish) finish = i;
            if (g.GetVertex(i).checkpointOrder > maxOrder) maxOrder = g.GetVertex(i).checkpointOrder;
        }
        int prev = start;
        int first = -1;
        for (int k = 0; k <= maxOrder; ++k)
        {
            for (int i = 0; i < g.VertexCount(); ++i)
            {
                if (g.GetVertex(i).checkpointOrder != k) continue;
                if (first < 0) first = i;
                if (!algo::Bfs(g, prev, i).found) return false;
                prev = i;
            }
        }
        if (!algo::Bfs(g, prev, finish).found) return false;
        return first < 0 || algo::Bfs(g, finish, first).found;
    }

    // Every fairness property for one stream on one track. Returns the
    // number of failed properties (0 = fair).
    int Violations(const model::Graph& g, const DynArray<io::ScriptedEvent>& events)
    {
        int bad = 0;
        int closureUntil = -1;
        int outageUntil = -1;
        for (int i = 0; i < events.Size(); ++i)
        {
            const io::ScriptedEvent& e = events[i];
            if (i > 0 && events[i - 1].triggerTimeMs > e.triggerTimeMs) ++bad;   // sorted
            if (e.triggerTimeMs < 10000) ++bad;

            if (Is(e, "OilSpill") || Is(e, "SpeedRestriction"))
            {
                if (e.target < 0 || e.target >= g.EdgeCount() || e.durationMs <= 0) ++bad;
            }
            else if (Is(e, "RoadBlock"))
            {
                if (e.target < 0 || e.target >= g.EdgeCount() || g.GetEdge(e.target).isShortcut) { ++bad; continue; }
                if (e.triggerTimeMs < closureUntil) ++bad;   // one closure at a time

                // A later RoadClear on the same road.
                int clearAt = -1;
                for (int j = i + 1; j < events.Size() && clearAt < 0; ++j)
                {
                    if (Is(events[j], "RoadClear") && events[j].target == e.target) clearAt = events[j].triggerTimeMs;
                }
                if (clearAt < 0) ++bad;
                closureUntil = clearAt;

                // The closure alone leaves every leg drivable.
                model::Graph* probe = g.Clone();
                probe->SetEdgeStatus(e.target, model::EdgeStatus::Blocked);
                if (!TrackDrivable(*probe)) ++bad;
                delete probe;
            }
            else if (Is(e, "ShortcutToggle"))
            {
                if (e.target < 0 || e.target >= g.EdgeCount() || !g.GetEdge(e.target).isShortcut) { ++bad; continue; }
                // Toggles come in pairs; the first of a pair starts a closure window.
                int seen = 0;
                for (int j = 0; j < i; ++j)
                {
                    if (Is(events[j], "ShortcutToggle") && events[j].target == e.target) ++seen;
                }
                if (seen % 2 == 0)
                {
                    if (e.triggerTimeMs < closureUntil) ++bad;
                    int backAt = -1;
                    for (int j = i + 1; j < events.Size() && backAt < 0; ++j)
                    {
                        if (Is(events[j], "ShortcutToggle") && events[j].target == e.target) backAt = events[j].triggerTimeMs;
                    }
                    if (backAt < 0) ++bad;
                    closureUntil = backAt;
                }
            }
            else if (Is(e, "FuelStationToggle"))
            {
                if (e.target < 0 || e.target >= g.VertexCount() || g.GetVertex(e.target).type != model::VertexType::FuelStation) ++bad;
                if (e.triggerTimeMs < outageUntil) ++bad;   // one outage at a time
                outageUntil = e.triggerTimeMs + e.durationMs;
            }
            else if (Is(e, "NitroBooster"))
            {
                if (e.target < 0 || e.target >= g.VertexCount() || g.GetVertex(e.target).type != model::VertexType::NitroPickup) ++bad;
            }
            else if (!Is(e, "RoadClear"))
            {
                ++bad;   // unknown type
            }
        }
        return bad;
    }
}

TEST(RandomEvents_SameSeedGivesSameStream_DifferentSeedDiffers)
{
    io::TrackData track;
    CHECK(Load(kCircuitPaths[0], &track));
    if (track.graph == nullptr) return;

    sim::RandomEventParams params;
    params.seed = 12345;
    DynArray<io::ScriptedEvent> a;
    DynArray<io::ScriptedEvent> b;
    sim::GenerateRandomEvents(*track.graph, params, &a);
    sim::GenerateRandomEvents(*track.graph, params, &b);
    CHECK(a.Size() >= params.minEvents);
    CHECK(SameStream(a, b));

    params.seed = 12346;
    sim::GenerateRandomEvents(*track.graph, params, &b);
    CHECK(!SameStream(a, b));
}

TEST(RandomEvents_FairOnEveryCircuitForManySeeds)
{
    // Property test: 300 seeds on each hand-made circuit. Every stream is
    // sorted, targets the right kind of element, never blocks a road whose
    // closure would cut an ordered leg, clears every block, and never
    // overlaps two closures or two station outages.
    int streams = 0;
    int kindsSeen[6] = {};
    for (int c = 0; c < 3; ++c)
    {
        io::TrackData track;
        CHECK(Load(kCircuitPaths[c], &track));
        if (track.graph == nullptr) continue;

        for (unsigned long long seed = 1; seed <= 300; ++seed)
        {
            sim::RandomEventParams params;
            params.seed = seed * 7919ULL;
            DynArray<io::ScriptedEvent> events;
            sim::GenerateRandomEvents(*track.graph, params, &events);
            CHECK_EQ(Violations(*track.graph, events), 0);
            ++streams;
            for (int i = 0; i < events.Size(); ++i)
            {
                if (Is(events[i], "OilSpill")) ++kindsSeen[0];
                if (Is(events[i], "SpeedRestriction")) ++kindsSeen[1];
                if (Is(events[i], "RoadBlock")) ++kindsSeen[2];
                if (Is(events[i], "ShortcutToggle")) ++kindsSeen[3];
                if (Is(events[i], "FuelStationToggle")) ++kindsSeen[4];
                if (Is(events[i], "NitroBooster")) ++kindsSeen[5];
            }
        }
    }
    CHECK_EQ(streams, 900);
    for (int k = 0; k < 6; ++k) CHECK(kindsSeen[k] > 0);   // every kind actually occurs
}

TEST(RandomEvents_SeedMixesCircuitName)
{
    CHECK(sim::RandomEventSeedFor(42, "Harbor") != sim::RandomEventSeedFor(42, "Downtown"));
    CHECK(sim::RandomEventSeedFor(42, "Harbor") != sim::RandomEventSeedFor(43, "Harbor"));
    CHECK_EQ(sim::RandomEventSeedFor(42, "Harbor"), sim::RandomEventSeedFor(42, "Harbor"));
}

TEST(RandomEvents_OffKeepsTheAuthoredScript)
{
    io::TrackData track;
    CHECK(Load(kCircuitPaths[0], &track));
    if (track.graph == nullptr) return;

    DynArray<io::ScriptedEvent> script;
    sim::BuildRaceEventScript(track, false, 42, &script);
    CHECK(SameStream(script, track.events));

    sim::BuildRaceEventScript(track, true, 42, &script);
    CHECK(!SameStream(script, track.events));
    CHECK_EQ(Violations(*track.graph, script), 0);
}

TEST(RandomEvents_TrackWithoutStationsOrPickupsUsesOtherKinds)
{
    // A tiny loop with no stations, pickups or shortcuts, and no road that
    // can be blocked without cutting the lap: only oil spills and speed
    // restrictions are possible.
    model::Graph g;
    int s = g.AddVertex(0, 0, model::VertexType::Start);
    int c = g.AddVertex(100, 0, model::VertexType::Checkpoint, 0);
    int f = g.AddVertex(200, 0, model::VertexType::Finish);
    g.AddEdge(s, c, 100, 2, 10, 1, false, false);
    g.AddEdge(c, f, 100, 2, 10, 1, false, false);

    sim::RandomEventParams params;
    params.seed = 99;
    DynArray<io::ScriptedEvent> events;
    sim::GenerateRandomEvents(g, params, &events);
    CHECK(events.Size() >= params.minEvents);
    for (int i = 0; i < events.Size(); ++i)
    {
        CHECK(Is(events[i], "OilSpill") || Is(events[i], "SpeedRestriction"));
    }
}
