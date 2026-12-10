#pragma once

#include "AppState.h"
#include "ui/Toast.h"
#include "raylib.h"

class App
{
public:
    AppState state;
    Toast toast;
    void Init();
    void Shutdown();
    void Update(float dt);
    void Draw();
    void Go(ScreenId id);
    ScreenId Current() const
    {
        return m_current;
    }
    Rectangle Content() const;
    bool Check(ApiStatus status);
    bool LoadCircuit(int index);
    // Generates and loads the random circuit for `seed`.
    bool LoadRandomCircuit(unsigned long long seed);
    // Reloads the selected circuit (a random one by its seed); falls back
    // to the first circuit for a Lab-generated file.
    bool ReloadSelectedCircuit();
    bool StartRace();
    // Abandons the championship and any unfinished race, then reloads the
    // current circuit so Quick race and Race configuration unlock again.
    void EndSession();
    void CaptureResults();
    bool SessionLocked() const;
    bool Available(ScreenId id) const;
private:
    Screen* m_screens[static_cast<int>(ScreenId::Count)] = {};
    ScreenId m_current = ScreenId::Menu;
};
