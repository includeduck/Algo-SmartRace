#include "App.h"
#include "ui/Theme.h"
#include "ui/WindowCanvas.h"

int main()
{
    SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_MSAA_4X_HINT | FLAG_WINDOW_HIGHDPI);
    InitWindow(1440, 900, "Smart Racing Championship");
    SetWindowMinSize(800, 600);
    // 1440x900 is the design size, but at 150% scaling it is larger than a
    // 1080p laptop screen and the title bar ends up above the top edge.
    WindowCanvas::FitToWorkArea(GetWindowHandle());
    SetExitKey(KEY_NULL);
    SetTargetFPS(60);
    Ui::Init();
    App app;
    app.Init();
    while (!WindowShouldClose() && !app.state.quit)
    {
        app.Update(GetFrameTime());
        BeginDrawing();
        ClearBackground(Ui::Background);
        app.Draw();
        EndDrawing();
    }
    app.Shutdown();
    CloseWindow();
    return 0;
}
