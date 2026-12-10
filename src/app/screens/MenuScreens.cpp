#include "MenuScreens.h"
#include "App.h"
#include "ui/Theme.h"
#include "ui/Format.h"
#include "raygui.h"
#include <cstdio>
#include <cstdlib>
#include <cerrno>
#include <ctime>

namespace
{
    // Parses an unsigned decimal 64-bit seed; false for empty, non-digit or
    // out-of-range text.
    bool ParseSeed(const char* text, unsigned long long* out)
    {
        if (text[0] == '\0') return false;
        for (int i = 0; text[i]; ++i)
        {
            if (text[i] < '0' || text[i] > '9') return false;
        }
        char* end = nullptr;
        errno = 0;
        unsigned long long seed = strtoull(text, &end, 10);
        if (errno == ERANGE || end == nullptr || *end) return false;
        *out = seed;
        return true;
    }
}

void MainMenuScreen::Enter(App&)
{
    m_confirmEnd = false;
}

void MainMenuScreen::Update(App& app, float)
{
    int action = Ui::TakeAction();
    if (action == 10)
    {
        if (m_confirmEnd)
        {
            m_confirmEnd = false;
            app.EndSession();
        }
        else m_confirmEnd = true;
        return;
    }
    if (action != 0) m_confirmEnd = false;
    if (action == 1)
    {
        if (app.SessionLocked())
        {
            app.Go(app.state.raceStarted ? ScreenId::Race : ScreenId::Explorer);
        }
        else if (app.Check(ApiChampionshipStart()))
        {
            app.state.championship = true;
            app.state.selectedCircuit = 0;
            app.state.dataReady = true;
            app.state.raceStarted = false;
            app.Go(ScreenId::Explorer);
        }
        else app.state.dataReady = ApiGetGraph().vertices.count > 0;
    }
    if (action == 2)
    {
        app.state.championship = false;
        app.Go(ScreenId::Circuits);
    }
    if (action == 3)
    {
        app.state.labReturn = ScreenId::Menu;
        app.Go(ScreenId::Lab);
    }
    if (action == 4) app.Go(ScreenId::Instructions);
    if (action == 5) app.Go(ScreenId::Settings);
    if (action == 6) app.state.quit = true;
    if (action == 7) app.Go(ScreenId::Explorer);
    if (action == 8) app.LoadCircuit(0);
    if (action == 9) app.Go(ScreenId::Championship);
}

void MainMenuScreen::Draw(App& app)
{
    Rectangle c = app.Content();
    bool wide = c.width > 1050;
    float menuWidth = wide ? 430.0f : c.width;
    bool tall = c.height >= 560;
    // The headline wraps inside the menu column so it never runs under the card.
    float y = Ui::Wrap({ c.x, c.y + 4, menuWidth, 120 }, "EVERY TURN IS A DECISION.", tall ? 38 : 30, Ui::Text);
    y = Ui::Wrap({ c.x, y + 2, menuWidth, 70 }, "Read the network. Plan your resources. Race a changing track.", tall ? 20 : 18);
    y += 6;
    if (!app.state.dataReady)
    {
        Ui::Button(8, { c.x, y, menuWidth, 32 }, "Retry data load");
        y += 42;
    }
    const char* names[] = { app.SessionLocked() ? "Continue session" : "Start championship", "Quick race", "Algorithm lab", "Driver handbook", "Race configuration", "Exit" };
    bool standings = ApiChampionshipGetStatus().active;
    int rows = 6 + (standings ? 1 : 0) + (app.Available(ScreenId::Race) ? 0 : 1);
    float gap = (c.y + c.height - y) / rows;
    if (gap > 53) gap = 53;
    float height = gap - 10 < 40 ? gap - 10 : 40;
    if (height < 26) height = 26;
    bool locked = app.SessionLocked();
    for (int i = 0; i < 6; ++i)
    {
        if (i == 1 && locked)
        {
            // While a session runs, Quick race's slot ends it instead.
            const char* label = m_confirmEnd ? "Click again to end (progress is lost)" : (app.state.championship ? "End championship" : "Abandon race");
            Ui::Button(10, { c.x, y, menuWidth, height }, label);
            y += gap;
            continue;
        }
        bool enabled = i != 1 || !locked;
        if (i == 0 || i == 1) enabled = enabled && app.Available(ScreenId::Race) && app.state.dataReady;
        if (i == 2) enabled = app.Available(ScreenId::Lab) && app.state.dataReady;
        if (i == 4) enabled = !app.SessionLocked();
        Ui::Button(i + 1, { c.x, y, menuWidth, height }, names[i], enabled, i == 0);
        y += gap;
    }
    if (standings)
    {
        Ui::Button(9, { c.x, y, menuWidth, height }, "View championship standings");
        y += gap;
    }
    if (!app.Available(ScreenId::Race)) Ui::Button(7, { c.x, y, menuWidth, height }, "Explore loaded circuit", app.state.dataReady);
    if (wide)
    {
        Rectangle r = { c.x + 475, c.y, c.width - 475, c.height };
        Ui::Card(r);
        Ui::Label(r.x + 30, r.y + 26, "THE CHAMPIONSHIP", 26, Ui::Accent);
        int size = r.height < 520 ? 18 : 20;
        float end = Ui::Wrap({ r.x + 30, r.y + 76, r.width - 60, r.height - 130 },
            "01  PLAN\nExplore junctions, compare weighted routes and review fuel stops.\n\n"
            "02  RACE\nReact to closures, use nitro and choose your next road.\n\n"
            "03  UNDERSTAND\nReplay the same algorithms used in gameplay.\n\n"
            "04  REVIEW\nCompare rankings and retrieve the top racers with a heap.", size);
        char stats[96];
        snprintf(stats, sizeof(stats), "%d CIRCUITS   /   12 ALGORITHM FAMILIES", ApiCircuitCount());
        float statsY = r.y + r.height - 44;
        if (end < statsY) Ui::Label(r.x + 30, statsY, stats, 18, Ui::Gold);
    }
}

void InstructionsScreen::Update(App& app, float)
{
    if (Ui::TakeAction() == 1) app.Go(ScreenId::Menu);
    m_scroll -= GetMouseWheelMove() * 40;
    if (IsKeyPressed(KEY_PAGE_DOWN)) m_scroll += 180;
    if (IsKeyPressed(KEY_PAGE_UP)) m_scroll -= 180;
    if (m_scroll < 0) m_scroll = 0;
    if (m_scroll > 500) m_scroll = 500;
}

void InstructionsScreen::Draw(App& app)
{
    Rectangle c = app.Content();
    Ui::Button(1, { c.x, c.y, 140, 38 }, "Back");
    Ui::Label(c.x, c.y + 64, "Plan. Race. Review.", 30, Ui::Accent);
    Ui::BeginClip({ c.x, c.y + 110, c.width, c.height - 110 });
    Ui::Wrap({ c.x, c.y + 116 - m_scroll, c.width, 1100 },
        "Visit every mandatory checkpoint in order on each lap. Cars follow graph roads; blocked roads are excluded. Restrictions change the effective cost.\n\n"
        "Fuel: start with 100 units. An active station sells up to 40 units per stop; a positive purchase takes 3 seconds. Nitro: configured start (0-3), maximum 3. Each boost gives 1.5x speed for 4 seconds with 2x fuel consumption.\n\n"
        "Race: pause or open the Lab to freeze simulation time. Use manual mode to select outgoing roads, or keep autopilot. No valid route: wait up to 60 seconds, then DNF.\n\n"
        "Ranking: 25 / 18 / 15 / 12 / 10 / 8 / 6 / 4 / 2 / 1 points; fastest-lap bonus 1. Ties: wins, sum of positions, best lap, racer ID.\n\n"
        "BFS minimizes road count, not weighted distance. Dijkstra and A* optimize the displayed scalar cost. The Lab replays backend traces; counters are not benchmark studies.", 19);
    Ui::EndClip();
}

void SettingsScreen::Enter(App&)
{
    m_draft = ApiGetSettings();
    m_preset = static_cast<int>(m_draft.defaultPreset);
    snprintf(m_seed, sizeof(m_seed), "%llu", m_draft.eventSeed);
    m_seedEdit = false;
    m_settingsScroll = 0;
}

void SettingsScreen::Update(App& app, float)
{
    int action = Ui::TakeAction();
    if (action == 3) m_draft.showCostLabels = !m_draft.showCostLabels;
    if (action == 4) m_draft.randomEvents = !m_draft.randomEvents;
    m_settingsScroll -= GetMouseWheelMove() * 40;
    if (IsKeyPressed(KEY_PAGE_DOWN)) m_settingsScroll += 150;
    if (IsKeyPressed(KEY_PAGE_UP)) m_settingsScroll -= 150;
    float max = 520 - (app.Content().height - 130);
    if (max < 0) max = 0;
    if (m_settingsScroll < 0) m_settingsScroll = 0;
    if (m_settingsScroll > max) m_settingsScroll = max;
    if (action == 1) app.Go(ScreenId::Menu);
    if (action == 2 && !app.SessionLocked())
    {
        unsigned long long seed = 0;
        if (!ParseSeed(m_seed, &seed))
        {
            app.toast.Show("Enter a seed using unsigned decimal digits within the 64-bit range.");
            return;
        }
        m_draft.eventSeed = seed;
        m_draft.defaultPreset = static_cast<Preset>(m_preset);
        if (app.Check(ApiSetSettings(m_draft))) app.Go(ScreenId::Menu);
    }
}

void SettingsScreen::Draw(App& app)
{
    Rectangle c = app.Content();
    Ui::Label(c.x, c.y + 5, "Race configuration", 30);
    Ui::BeginClip({ c.x, c.y + 60, c.width, c.height - 130 });
    float x = c.x + 180;
    float y = c.y + 76 - m_settingsScroll;
    Ui::Number({ x, y, 220, 36 }, "Laps", &m_draft.laps, 2, 3);
    Ui::Number({ x, y + 56, 220, 36 }, "Opponents", &m_draft.opponentCount, 3, 9);
    Ui::Choice({ x, y + 112, 220, 36 }, "Driving preset", &m_preset, Format::kPresetNames, 4);
    Ui::Number({ x, y + 168, 220, 36 }, "Starting nitro", &m_draft.startNitroCharges, 0, 3);
    Ui::Label(c.x, y + 232, "Event seed", 18);
    Ui::TextBox({ x, y + 224, 260, 38 }, m_seed, sizeof(m_seed), &m_seedEdit);
    Ui::Button(4, { c.x, y + 286, 440, 36 }, m_draft.randomEvents ? "Random events: ON" : "Random events: OFF (circuit script)");
    Ui::Button(3, { c.x, y + 336, 440, 36 }, m_draft.showCostLabels ? "Map scalar-cost labels: ON" : "Map scalar-cost labels: OFF");
    Ui::Wrap({ c.x, y + 396, c.width, 120 }, m_draft.randomEvents
        ? "Random events: each race draws oil spills, speed limits, road blocks, shortcut toggles, station outages and nitro boosters from the event seed (mixed with the circuit name). A road is only blocked if every checkpoint stays reachable, and every block clears. The same seed always gives the same events. Settings apply to the next race and are locked during an active session."
        : "Events follow each circuit's authored script. Turn on random events to draw a fresh, fair event stream from the event seed. Settings apply to the next race and are locked during an active session.");
    Ui::EndClip();
    Ui::Button(1, { c.x, c.y + c.height - 48, 180, 42 }, "Cancel");
    Ui::Button(2, { c.x + 200, c.y + c.height - 48, 220, 42 }, "Save configuration", !app.SessionLocked());
}

void CircuitSelectScreen::Enter(App& app)
{
    snprintf(m_seed, sizeof(m_seed), "%llu", app.state.randomSeed);
    m_seedEdit = false;
}

void CircuitSelectScreen::Update(App& app, float)
{
    int action = Ui::TakeAction();
    if (action == 1) app.Go(ScreenId::Menu);
    if (action >= 10 && action < 10 + ApiCircuitCount() && !app.SessionLocked())
    {
        if (app.LoadCircuit(action - 10)) app.Go(ScreenId::Explorer);
    }
    if (action == 20 && !app.SessionLocked())
    {
        // A fresh six-digit seed from the clock; the seed is shown so the
        // same circuit can be generated again. A seed whose every attempt
        // fails validation is rare; try the next one.
        for (int tries = 0; tries < 5; ++tries)
        {
            unsigned long long mix = static_cast<unsigned long long>(time(nullptr)) * 2654435761ULL + (++m_counter) * 40503ULL;
            unsigned long long seed = 100000 + mix % 900000;
            if (app.LoadRandomCircuit(seed))
            {
                snprintf(m_seed, sizeof(m_seed), "%llu", seed);
                app.Go(ScreenId::Explorer);
                return;
            }
        }
    }
    if (action == 21 && !app.SessionLocked())
    {
        unsigned long long seed = 0;
        if (!ParseSeed(m_seed, &seed))
        {
            app.toast.Show("Enter a seed using unsigned decimal digits within the 64-bit range.");
            return;
        }
        if (app.LoadRandomCircuit(seed)) app.Go(ScreenId::Explorer);
    }
}

void CircuitSelectScreen::Draw(App& app)
{
    Rectangle c = app.Content();
    Ui::Button(1, { c.x, c.y, 140, 38 }, "Back");
    Ui::Label(c.x, c.y + 65, "Choose your circuit", 32);
    int count = ApiCircuitCount();
    // On narrow windows the seed controls move to a second row.
    bool narrow = c.width < 880;
    float randomBlock = narrow ? 190.0f : 140.0f;
    // Rows shrink on short windows so the random-circuit block stays visible.
    float step = 100;
    if (count > 0 && (c.height - 135 - randomBlock) / count < step) step = (c.height - 135 - randomBlock) / count;
    if (step < 56) step = 56;
    for (int i = 0; i < count; ++i)
    {
        char label[100];
        snprintf(label, sizeof(label), "%02d   /   %s", i + 1, ApiCircuitName(i));
        Ui::Button(10 + i, { c.x, c.y + 135 + i * step, c.width, step - 20 }, label, !app.SessionLocked());
    }

    float y = c.y + 135 + count * step + 4;
    Ui::Label(c.x, y, "Random circuit", 20, Ui::Accent);
    if (!narrow) Ui::Label(c.x + 190, y + 2, "Generated by the track generator: Kruskal, placement backtracking, full validation.", 16, Ui::Muted);
    Ui::Button(20, { c.x, y + 32, 300, 44 }, "New random circuit", !app.SessionLocked());
    float sx = narrow ? c.x : c.x + 330;
    float sy = narrow ? y + 84 : y + 32;
    Ui::Label(sx, sy + 12, "Seed", 18);
    Ui::TextBox({ sx + 55, sy + 3, 200, 38 }, m_seed, sizeof(m_seed), &m_seedEdit);
    Ui::Button(21, { sx + 270, sy, 240, 44 }, "Generate from seed", !app.SessionLocked());
}
