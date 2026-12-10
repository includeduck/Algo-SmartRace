#include "App.h"
#include "ui/Theme.h"
#include "rlgl.h"
#include <cstdio>

namespace
{
    int g_failures = 0;
    int g_checks = 0;
    const char* g_outDir = "report/screenshots";

    // Parses a positive decimal window dimension; returns fallback otherwise.
    int ParseSize(const char* text, int fallback)
    {
        int value = 0;
        for (int i = 0; text[i]; ++i)
        {
            if (text[i] < '0' || text[i] > '9' || i >= 5)
            {
                return fallback;
            }
            value = value * 10 + (text[i] - '0');
        }
        return value >= 320 ? value : fallback;
    }

    void Check(bool pass, const char* name)
    {
        ++g_checks;
        printf("%s %s\n", pass ? "PASS" : "FAIL", name);
        if (!pass)
        {
            ++g_failures;
        }
    }

    void Frame(App& app)
    {
        app.Update(0);
        BeginDrawing();
        ClearBackground(Ui::Background);
        app.Draw();
        EndDrawing();
    }

    void Action(App& app, int id)
    {
        Ui::ClearAction();
        Ui::PostAction(id);
        app.Update(0);
    }

    void Capture(App& app, const char* name)
    {
        for (int i = 0; i < 3; ++i)
        {
            Frame(app);
        }
        char path[256];
        snprintf(path, sizeof(path), "%s/%s.png", g_outDir, name);
        // TakeScreenshot strips directory components in raylib 5.5.
        // Export the real framebuffer explicitly to the report directory.
        Image screenshot = { rlReadScreenPixels(Ui::CanvasWidth(), Ui::CanvasHeight()), Ui::CanvasWidth(), Ui::CanvasHeight(), 1, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8 };
        Color corner = GetImageColor(screenshot, screenshot.width - 5, 5);
        Check(corner.r == Ui::Panel.r && corner.g == Ui::Panel.g && corner.b == Ui::Panel.b, "Canvas fills the actual framebuffer after DPI resize");
        ExportImage(screenshot, path);
        UnloadImage(screenshot);
        Check(FileExists(path), name);
    }

    void SpeedUp(App& app)
    {
        for (int i = 0; i < 3; ++i)
        {
            Action(app, 6);
        }
    }

    void FinishRace(App& app)
    {
        for (int i = 0; i < 1200 && app.Current() == ScreenId::Race; ++i)
        {
            app.Update(0.25f);
            if (i % 100 == 0)
            {
                Frame(app);
            }
        }
        Check(app.Current() == ScreenId::Results && ApiRaceOver(), "Race reaches results through the screen update loop");
    }
}

// Usage: smartrace_gui_smoke [width height [outDir]]
// Defaults: 1600x900 into report/screenshots. A smaller size reproduces a
// laptop window (e.g. 1240 600 for a 1920x1080 screen at 150% scaling)
// without overwriting the report's captures when outDir is given.
int main(int argc, char** argv)
{
    int width = 1600;
    int height = 900;
    if (argc >= 3)
    {
        width = ParseSize(argv[1], width);
        height = ParseSize(argv[2], height);
    }
    if (argc >= 4)
    {
        g_outDir = argv[3];
    }
    SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_WINDOW_HIGHDPI);
    InitWindow(width, height, "SmartRace automated GUI smoke test");
    SetTargetFPS(60);
    Ui::Init();
    MakeDirectory(g_outDir);
    App app;
    app.Init();
    Check(app.state.dataReady, "Real circuit data loads");
    Capture(app, "01_main_menu");
    Action(app, 1);
    Check(app.Current() == ScreenId::Explorer, "Championship menu opens Explorer");
    Action(app, 13);
    Capture(app, "02_track_explorer");
    Action(app, 40);
    Action(app, 50);
    Check(app.Current() == ScreenId::Explorer, "Applying an ordered route preserves the screen/session");
    Action(app, 21);
    Check(app.Current() == ScreenId::Race, "Explorer starts the race");
    SpeedUp(app);
    for (int i = 0; i < 22 && app.Current() == ScreenId::Race; ++i)
    {
        app.Update(0.25f);
    }
    Action(app, 2);
    int frozen = ApiRaceSnapshot().timeMs;
    Check(frozen >= 40000, "Race advanced through the authored Harbor closure");
    Capture(app, "03_racing");
    Action(app, 14);
    Check(app.Current() == ScreenId::Explorer, "Live route planner opens without restarting");
    Check(ApiRaceSnapshot().timeMs == frozen, "Explorer freezes race time");
    Action(app, 40);
    Action(app, 50);
    Action(app, 24);
    Check(app.Current() == ScreenId::Race && ApiRaceSnapshot().timeMs == frozen, "Live plan selection resumes the same race");
    Action(app, 5);
    Check(app.Current() == ScreenId::Lab, "Race opens Lab");
    for (int module = 0; module < 13; ++module)
    {
        if (module == 6)
        {
            Action(app, 12);
        }
        Action(app, 2);
        Check(ApiLabStepCount() > 0, "Lab module exposes real trace frames");
        Action(app, 7);
        if (module == 2)
        {
            Capture(app, "04_lab_graph");
        }
        if (module == 5)
        {
            GeneratorReportView report = ApiLabGeneratorReport();
            Check(report.attempts.count >= 2 && !report.attempts[0].accepted && report.attempts[1].accepted && report.acceptedAttempt == 1, "Seed 2 rejects the first generated circuit and accepts the next attempt");
            Capture(app, "05_lab_generator");
        }
        if (module == 6)
        {
            Capture(app, "06_lab_table");
        }
        if (module == 8)
        {
            Capture(app, "13_live_resource_infeasible");
        }
        if (module == 9)
        {
            Capture(app, "07_lab_array");
        }
        if (module == 12)
        {
            Capture(app, "08_lab_events");
            Action(app, 3);
            Capture(app, "14_lab_events_initial");
            Action(app, 6);
            Capture(app, "15_lab_events_first_push");
            Action(app, 4);
            Capture(app, "16_lab_events_rewound");
        }
        Action(app, 3);
        Check(ApiLabFrame(-1).step == -1, "Lab initial seek remains valid");
        if (module == 6)
        {
            Action(app, 12);
        }
        if (module < 12)
        {
            Action(app, 11);
        }
    }
    Action(app, 1);
    Check(app.Current() == ScreenId::Race && ApiRaceSnapshot().timeMs == frozen, "Lab Back preserves the race clock");
    app.Update(0.25f);
    Check(ApiRaceSnapshot().timeMs == frozen, "Race pause survives the Lab round trip");
    Action(app, 2);
    FinishRace(app);
    Capture(app, "09_race_results");
    Action(app, 3);
    Check(ApiChampionshipGetStatus().racesCompleted == 1, "Results records one championship race");
    for (int race = 1; race < 3; ++race)
    {
        Action(app, 2);
        Action(app, 21);
        SpeedUp(app);
        FinishRace(app);
        Action(app, 3);
        Check(ApiChampionshipGetStatus().racesCompleted == race + 1, "Continue advances exactly once");
    }
    Check(ApiChampionshipGetStatus().complete, "Three races declare a champion");
    Capture(app, "10_championship");
    Action(app, 3);
    Check(ApiChampionshipGetStatus().racesCompleted == 3, "Repeated old Continue action cannot award another race");
    // Ending a session from the menu: a running championship race locks
    // Quick race and Race configuration until the player ends it.
    app.Go(ScreenId::Menu);
    Action(app, 1);
    Check(app.Current() == ScreenId::Explorer && ApiChampionshipGetStatus().racesCompleted == 0, "Start championship begins a fresh season");
    Action(app, 21);
    SpeedUp(app);
    for (int i = 0; i < 8; ++i)
    {
        app.Update(0.25f);
    }
    Check(app.Current() == ScreenId::Race && app.SessionLocked(), "A championship race locks the session");
    Action(app, 1);
    Check(app.Current() == ScreenId::Menu, "Paddock returns to the menu mid-race");
    Action(app, 10);
    Check(app.SessionLocked(), "End session asks for a second click");
    app.Go(ScreenId::Instructions);
    app.Go(ScreenId::Menu);
    Action(app, 10);
    Check(app.SessionLocked(), "Leaving the menu cancels the pending end");
    Action(app, 10);
    Action(app, 10);
    Check(!app.SessionLocked() && !ApiChampionshipGetStatus().active && !app.state.championship, "Second click ends the championship and its race");
    Check(app.state.dataReady && ApiGetGraph().vertices.count > 0, "The circuit is reloaded after ending the session");
    Action(app, 2);
    Check(app.Current() == ScreenId::Circuits, "Quick race is available again");
    app.Go(ScreenId::Menu);
    Action(app, 5);
    Check(app.Current() == ScreenId::Settings, "Race configuration is available again");
    // Ending from the Championship screen after one recorded race.
    app.Go(ScreenId::Menu);
    Action(app, 1);
    Action(app, 21);
    SpeedUp(app);
    FinishRace(app);
    Action(app, 3);
    Check(app.Current() == ScreenId::Championship && ApiChampionshipGetStatus().racesCompleted == 1, "One race recorded before ending");
    Action(app, 4);
    Action(app, 4);
    Check(app.Current() == ScreenId::Menu && !app.SessionLocked() && !ApiChampionshipGetStatus().active, "End championship on the standings screen frees the session");
    // Random circuits and random events (API v1.2).
    app.Go(ScreenId::Circuits);
    Frame(app);
    Capture(app, "17_circuit_select_random");
    Action(app, 20);
    Check(app.Current() == ScreenId::Explorer && ApiCurrentCircuitIsRandom() && app.state.selectedCircuit == kRandomCircuit, "New random circuit generates, loads and opens the Explorer");
    Check(ApiValidateTrack().passed, "The random circuit passes track validation");
    Frame(app);
    Capture(app, "18_random_circuit_explorer");
    unsigned long long randomSeed = app.state.randomSeed;
    int randomVertices = ApiGetGraph().vertices.count;
    app.Go(ScreenId::Settings);
    Action(app, 4);
    Action(app, 2);
    Check(app.Current() == ScreenId::Menu && ApiGetSettings().randomEvents, "Race configuration turns random events on");
    app.Go(ScreenId::Explorer);
    Action(app, 21);
    Check(app.Current() == ScreenId::Race && ApiCurrentCircuitIsRandom(), "A race starts on the random circuit");
    SpeedUp(app);
    FinishRace(app);
    Action(app, 2);
    Check(app.Current() == ScreenId::Race && ApiCurrentCircuitIsRandom() && app.state.randomSeed == randomSeed
        && ApiGetGraph().vertices.count == randomVertices, "Race again reloads the same random circuit");
    app.EndSession();
    Check(!app.SessionLocked() && ApiCurrentCircuitIsRandom(), "Abandoning a race keeps the random circuit");
    ApiLoadCircuit(0);
    app.state.selectedCircuit = 0;
    app.Go(ScreenId::Circuits);
    Action(app, 21);
    Check(app.Current() == ScreenId::Explorer && ApiCurrentCircuitIsRandom() && ApiGetGraph().vertices.count == randomVertices,
        "Generate from seed rebuilds the same circuit");
    app.Go(ScreenId::Settings);
    Action(app, 4);
    Action(app, 2);
    Check(!ApiGetSettings().randomEvents, "Random events switch back off");
    app.LoadCircuit(0);
    SetWindowSize(800, 600);
    for (int i = 0; i < 10; ++i)
    {
        Frame(app);
    }
    printf("Resize: screen %dx%d render %dx%d DPI %.2f %.2f\n", GetScreenWidth(), GetScreenHeight(), GetRenderWidth(), GetRenderHeight(), GetWindowScaleDPI().x, GetWindowScaleDPI().y);
    app.Go(ScreenId::Explorer);
    Capture(app, "11_explorer_800x600");
    app.Go(ScreenId::Settings);
    Capture(app, "12_settings_800x600");
    app.Go(ScreenId::Circuits);
    Capture(app, "19_circuit_select_800x600");
    app.Shutdown();
    CloseWindow();
    printf("GUI rendering smoke: %d checks, %d failures\n", g_checks, g_failures);
    return g_failures == 0 ? 0 : 1;
}
