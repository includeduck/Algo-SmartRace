#pragma once

#include "../io/TrackLoader.h"
#include "../model/Graph.h"
#include "../core/ds/DynArray.h"

#include <cstdint>

namespace sim
{
    struct RandomEventParams
    {
        RandomEventParams()
            : seed(1), windowStartMs(10000), windowEndMs(130000), minEvents(6), maxEvents(9)
        {
        }

        uint64_t seed;
        int windowStartMs;   // no event before this race time
        int windowEndMs;     // every event starts before this race time
        int minEvents;
        int maxEvents;
    };

    // Random event streams (Project.pdf section 4.5, "events may be scripted
    // or seeded"). Produces a fair, fully deterministic script for `graph`
    // from `params.seed`, in the same form as a .trk file's EVENT lines, so
    // the race engine and the Lab schedule it exactly like an authored one.
    //
    // Fairness rules, so a seed can never make a race unwinnable:
    //  - a road block is only placed on a road whose closure still leaves
    //    every ordered leg reachable (Start -> CP1 -> ... -> CP10 -> Finish,
    //    and Finish -> CP1 for the next lap), checked with BFS on a clone of
    //    the graph with that road blocked; every block is cleared later;
    //  - at most one road block and one fuel-station outage are active at a
    //    time, so two closures can never combine to cut the track;
    //  - timed effects use the rulebook durations (Rules.h).
    // Event times are spread over [windowStartMs, windowEndMs) in increasing
    // order. Event kinds the track cannot host (no stations, no pickups) are
    // replaced by oil spills or speed restrictions.
    void GenerateRandomEvents(const model::Graph& graph, const RandomEventParams& params,
        DynArray<io::ScriptedEvent>* out);

    // Mixes the player's event seed with the circuit's name so a seeded
    // championship gets a different stream on each circuit (FNV-1a).
    uint64_t RandomEventSeedFor(uint64_t eventSeed, const char* circuitName);

    // The event script a race on `track` uses: the authored EVENT lines, or
    // a random stream when `random` is set. Shared by the race engine and
    // the Algorithm Lab so both show the same events.
    void BuildRaceEventScript(const io::TrackData& track, bool random, uint64_t eventSeed,
        DynArray<io::ScriptedEvent>* out);
}
