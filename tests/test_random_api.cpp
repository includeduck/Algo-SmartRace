#include "TestFramework.h"

#include "../src/api/SmartRaceApi.h"

#include <cstring>

// API-level tests for random circuits (ApiLoadRandomCircuit) and random
// events (Settings.randomEvents), API v1.2.

namespace
{
    bool HasText(const char* text, const char* needle)
    {
        for (int i = 0; text[i] != '\0'; ++i)
        {
            int k = 0;
            while (needle[k] != '\0' && text[i + k] == needle[k]) ++k;
            if (needle[k] == '\0') return true;
        }
        return false;
    }

    // Runs the loaded circuit to the end; returns how many racers finished.
    int RaceToEnd(bool* sawRandomLog)
    {
        if (ApiRaceStart() != ApiStatus::Ok) return -1;
        int steps = 0;
        while (!ApiRaceOver() && steps < 20000)
        {
            ApiRaceStep(50);
            ++steps;
        }
        if (sawRandomLog != nullptr)
        {
            LogView log = ApiRaceLogSince(-1);
            for (int i = 0; i < log.lines.count; ++i)
            {
                if (HasText(log.lines[i].text, "Random events:")) *sawRandomLog = true;
            }
        }
        if (!ApiRaceOver()) return -1;
        ResultsView results = ApiRaceResults();
        int finished = 0;
        for (int i = 0; i < results.rows.count; ++i)
        {
            if (results.rows[i].status == 0) ++finished;
        }
        return finished;
    }
}

TEST(Api_RandomCircuit_SameSeedSameCircuit_AndValid)
{
    CHECK(ApiInit("data") == ApiStatus::Ok);
    CHECK(ApiLoadRandomCircuit(2024) == ApiStatus::Ok);
    CHECK(ApiCurrentCircuitIsRandom());
    CHECK(HasText(ApiGetTrackInfo().name, "Random circuit #2024"));
    CHECK(ApiValidateTrack().passed);

    GraphView first = ApiGetGraph();
    int vertices = first.vertices.count;
    int edges = first.edges.count;
    double x5 = vertices > 5 ? first.vertices[5].x : 0.0;
    CHECK(vertices > 0);

    CHECK(ApiLoadCircuit(0) == ApiStatus::Ok);
    CHECK(!ApiCurrentCircuitIsRandom());

    CHECK(ApiLoadRandomCircuit(2024) == ApiStatus::Ok);
    GraphView again = ApiGetGraph();
    CHECK_EQ(again.vertices.count, vertices);
    CHECK_EQ(again.edges.count, edges);
    if (again.vertices.count > 5) CHECK(again.vertices[5].x == x5);

    CHECK(ApiLoadRandomCircuit(2025) == ApiStatus::Ok);
    GraphView other = ApiGetGraph();
    bool differs = other.vertices.count != vertices || other.edges.count != edges
        || (other.vertices.count > 5 && other.vertices[5].x != x5);
    CHECK(differs);
    ApiShutdown();
}

TEST(Api_RandomCircuit_RacesToTheFinish)
{
    // Several seeds: each generated circuit loads, passes validation and
    // a full race on it ends with at least one racer finishing.
    CHECK(ApiInit("data") == ApiStatus::Ok);
    for (unsigned long long seed = 1; seed <= 5; ++seed)
    {
        CHECK(ApiLoadRandomCircuit(seed * 1000 + 7) == ApiStatus::Ok);
        CHECK(ApiValidateTrack().passed);
        CHECK(RaceToEnd(nullptr) > 0);
    }
    ApiShutdown();
}

TEST(Api_RandomCircuit_NeedsInit)
{
    ApiShutdown();
    CHECK(ApiLoadRandomCircuit(1) == ApiStatus::NotInitialized);
    CHECK(!ApiCurrentCircuitIsRandom());
}

TEST(Api_RandomEvents_RacesFinishOnEveryCircuit)
{
    CHECK(ApiInit("data") == ApiStatus::Ok);
    Settings settings = ApiGetSettings();
    settings.randomEvents = true;
    settings.eventSeed = 777;
    CHECK(ApiSetSettings(settings) == ApiStatus::Ok);
    CHECK(ApiGetSettings().randomEvents);

    for (int c = 0; c < ApiCircuitCount(); ++c)
    {
        CHECK(ApiLoadCircuit(c) == ApiStatus::Ok);
        bool sawRandom = false;
        CHECK(RaceToEnd(&sawRandom) > 0);
        CHECK(sawRandom);
    }
    settings.randomEvents = false;   // settings survive ApiInit: leave the default for later tests
    settings.eventSeed = 42;
    CHECK(ApiSetSettings(settings) == ApiStatus::Ok);
    ApiShutdown();
}

TEST(Api_RandomEvents_LabEventModuleUsesTheSameStream)
{
    CHECK(ApiInit("data") == ApiStatus::Ok);
    CHECK(ApiLoadCircuit(0) == ApiStatus::Ok);
    Settings settings = ApiGetSettings();
    settings.randomEvents = false;   // settings survive ApiInit; start from the authored script
    CHECK(ApiSetSettings(settings) == ApiStatus::Ok);

    LabInput input = {};
    CHECK(ApiLabRun(LabAlgo::EventQueue, input) == ApiStatus::Ok);
    CHECK(HasText(ApiLabRunInfo().description, "scripted"));

    settings.randomEvents = true;
    CHECK(ApiSetSettings(settings) == ApiStatus::Ok);
    CHECK(ApiLabRun(LabAlgo::EventQueue, input) == ApiStatus::Ok);
    CHECK(HasText(ApiLabRunInfo().description, "random"));
    settings.randomEvents = false;
    CHECK(ApiSetSettings(settings) == ApiStatus::Ok);
    ApiShutdown();
}
