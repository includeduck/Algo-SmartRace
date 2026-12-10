#include "RandomEvents.h"
#include "../algo/Bfs.h"
#include "../model/Rules.h"
#include "../core/util/Rng.h"

namespace sim
{
    namespace
    {
        enum Kind
        {
            kOil,
            kRestriction,
            kBlock,
            kShortcut,
            kStation,
            kBooster,
            kKindCount
        };

        // Relative weights: common hazards first, closures rarer.
        const int kWeights[kKindCount] = { 3, 2, 2, 1, 1, 2 };

        void Add(DynArray<io::ScriptedEvent>* out, int timeMs, const char* type, int target, int durationMs)
        {
            io::ScriptedEvent ev;
            ev.triggerTimeMs = timeMs;
            ev.type.Set(type);
            ev.target = target;
            ev.durationMs = durationMs;
            out->Push(ev);
        }

        // The ordered legs a racer must be able to drive:
        // Start -> CP1 -> ... -> CPk -> Finish, and Finish -> CP1 for the
        // next lap. `legs` gets (from, to) pairs.
        void CollectLegs(const model::Graph& g, DynArray<int>* legs)
        {
            int start = -1;
            int finish = -1;
            int maxOrder = -1;
            for (int i = 0; i < g.VertexCount(); ++i)
            {
                const model::Vertex& v = g.GetVertex(i);
                if (v.type == model::VertexType::Start) start = i;
                if (v.type == model::VertexType::Finish) finish = i;
                if (v.checkpointOrder > maxOrder) maxOrder = v.checkpointOrder;
            }

            // Checkpoints in order (orders are small integers; an O(k * V)
            // scan avoids sorting).
            DynArray<int> order;
            for (int k = 0; k <= maxOrder; ++k)
            {
                for (int i = 0; i < g.VertexCount(); ++i)
                {
                    if (g.GetVertex(i).checkpointOrder == k) order.Push(i);
                }
            }

            int prev = start;
            for (int i = 0; i < order.Size(); ++i)
            {
                if (prev >= 0)
                {
                    legs->Push(prev);
                    legs->Push(order[i]);
                }
                prev = order[i];
            }
            if (prev >= 0 && finish >= 0)
            {
                legs->Push(prev);
                legs->Push(finish);
            }
            if (finish >= 0 && order.Size() > 0)
            {
                legs->Push(finish);
                legs->Push(order[0]);
            }
        }

        bool LegsReachable(const model::Graph& g, const DynArray<int>& legs)
        {
            for (int i = 0; i + 1 < legs.Size(); i += 2)
            {
                algo::BfsResult r = algo::Bfs(g, legs[i], legs[i + 1]);
                if (!r.found) return false;
            }
            return true;
        }

        // Roads whose closure (alone) keeps every leg drivable: BFS on a
        // clone with that one road blocked. O(E * L * (V + E)) once per
        // race; tracks have about 30 vertices, so this is instant.
        void SafeClosures(const model::Graph& graph, const DynArray<int>& legs, bool shortcutsOnly, DynArray<int>* out)
        {
            model::Graph* probe = graph.Clone();
            for (int e = 0; e < probe->EdgeCount(); ++e)
            {
                if (!probe->IsTraversable(e)) continue;
                if (shortcutsOnly != probe->GetEdge(e).isShortcut) continue;

                model::EdgeStatus saved = probe->GetEdge(e).status;
                probe->SetEdgeStatus(e, model::EdgeStatus::Blocked);
                if (LegsReachable(*probe, legs)) out->Push(e);
                probe->SetEdgeStatus(e, saved);
            }
            delete probe;
        }

        int Pick(Rng* rng, const DynArray<int>& from)
        {
            return from[rng->NextInt(0, from.Size() - 1)];
        }

        // Stable insertion sort by trigger time (a few dozen events).
        void SortByTime(DynArray<io::ScriptedEvent>* events)
        {
            for (int i = 1; i < events->Size(); ++i)
            {
                io::ScriptedEvent key = (*events)[i];
                int j = i - 1;
                while (j >= 0 && (*events)[j].triggerTimeMs > key.triggerTimeMs)
                {
                    (*events)[j + 1] = (*events)[j];
                    --j;
                }
                (*events)[j + 1] = key;
            }
        }
    }

    void GenerateRandomEvents(const model::Graph& graph, const RandomEventParams& params,
        DynArray<io::ScriptedEvent>* out)
    {
        out->Clear();
        if (graph.EdgeCount() == 0 || params.windowEndMs <= params.windowStartMs) return;

        Rng rng(params.seed);

        DynArray<int> legs;
        CollectLegs(graph, &legs);

        DynArray<int> blockable;
        DynArray<int> closableShortcuts;
        DynArray<int> closedShortcuts;
        SafeClosures(graph, legs, false, &blockable);
        SafeClosures(graph, legs, true, &closableShortcuts);
        for (int e = 0; e < graph.EdgeCount(); ++e)
        {
            if (graph.GetEdge(e).isShortcut && !graph.IsTraversable(e)) closedShortcuts.Push(e);
        }

        DynArray<int> stations;
        DynArray<int> pickups;
        for (int i = 0; i < graph.VertexCount(); ++i)
        {
            model::VertexType t = graph.GetVertex(i).type;
            if (t == model::VertexType::FuelStation) stations.Push(i);
            if (t == model::VertexType::NitroPickup) pickups.Push(i);
        }

        bool available[kKindCount];
        available[kOil] = true;
        available[kRestriction] = true;
        available[kBlock] = blockable.Size() > 0;
        available[kShortcut] = closableShortcuts.Size() + closedShortcuts.Size() > 0;
        available[kStation] = stations.Size() > 0;
        available[kBooster] = pickups.Size() > 0;

        int count = rng.NextInt(params.minEvents, params.maxEvents);
        if (count < 1) return;

        int slot = (params.windowEndMs - params.windowStartMs) / count;
        int closureUntil = -1;   // one road/shortcut closure at a time
        int outageUntil = -1;    // one station outage at a time

        for (int n = 0; n < count; ++n)
        {
            // Rounded to whole seconds so the event log reads cleanly.
            int t = params.windowStartMs + n * slot + rng.NextInt(0, slot * 6 / 10);
            t = (t / 1000) * 1000;

            bool allowed[kKindCount];
            int total = 0;
            for (int k = 0; k < kKindCount; ++k)
            {
                allowed[k] = available[k];
                if ((k == kBlock || k == kShortcut) && t < closureUntil) allowed[k] = false;
                if (k == kStation && t < outageUntil) allowed[k] = false;
                if (allowed[k]) total += kWeights[k];
            }

            int roll = rng.NextInt(0, total - 1);
            int kind = kOil;
            for (int k = 0; k < kKindCount; ++k)
            {
                if (!allowed[k]) continue;
                if (roll < kWeights[k])
                {
                    kind = k;
                    break;
                }
                roll -= kWeights[k];
            }

            switch (kind)
            {
                case kOil:
                    Add(out, t, "OilSpill", rng.NextInt(0, graph.EdgeCount() - 1), Rules::kOilSpillDurationMs);
                    break;

                case kRestriction:
                    Add(out, t, "SpeedRestriction", rng.NextInt(0, graph.EdgeCount() - 1),
                        Rules::kSpeedRestrictionDurationMs);
                    break;

                case kBlock:
                {
                    int edge = Pick(&rng, blockable);
                    int clearAt = t + rng.NextInt(12, 25) * 1000;
                    Add(out, t, "RoadBlock", edge, 0);
                    Add(out, clearAt, "RoadClear", edge, 0);
                    closureUntil = clearAt + 1;
                    break;
                }

                case kShortcut:
                {
                    // Toggle once, then back: a closed shortcut reopens for a
                    // while, an open one closes for a while.
                    int open = closableShortcuts.Size();
                    int pickIndex = rng.NextInt(0, open + closedShortcuts.Size() - 1);
                    int edge = pickIndex < open ? closableShortcuts[pickIndex] : closedShortcuts[pickIndex - open];
                    int backAt = t + rng.NextInt(15, 30) * 1000;
                    Add(out, t, "ShortcutToggle", edge, 0);
                    Add(out, backAt, "ShortcutToggle", edge, 0);
                    closureUntil = backAt + 1;
                    break;
                }

                case kStation:
                    Add(out, t, "FuelStationToggle", Pick(&rng, stations), Rules::kFuelStationOutageDurationMs);
                    outageUntil = t + Rules::kFuelStationOutageDurationMs + 1;
                    break;

                case kBooster:
                    Add(out, t, "NitroBooster", Pick(&rng, pickups), Rules::kNitroBoosterDurationMs);
                    break;
            }
        }

        SortByTime(out);
    }

    uint64_t RandomEventSeedFor(uint64_t eventSeed, const char* circuitName)
    {
        uint64_t h = 0xcbf29ce484222325ULL;
        for (const char* p = circuitName; p != nullptr && *p != '\0'; ++p)
        {
            h ^= static_cast<unsigned char>(*p);
            h *= 0x100000001b3ULL;
        }
        return h ^ (eventSeed * 0x9E3779B97F4A7C15ULL);
    }

    void BuildRaceEventScript(const io::TrackData& track, bool random, uint64_t eventSeed,
        DynArray<io::ScriptedEvent>* out)
    {
        out->Clear();
        if (!random || track.graph == nullptr)
        {
            for (int i = 0; i < track.events.Size(); ++i) out->Push(track.events[i]);
            return;
        }

        RandomEventParams params;
        params.seed = RandomEventSeedFor(eventSeed, track.name.CStr());
        GenerateRandomEvents(*track.graph, params, out);
    }
}
