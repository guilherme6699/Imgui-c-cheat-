#include <windows.h>

#include "app/Application.h"

// -----------------------------------------------------------------------------
// Entry point.
//
// The overlay is a pure Win32 application: no console, no OS title bar and no
// taskbar entry. Closing is intentionally only possible from the explicit
// Settings action (see Interface::DrawSettings).
// -----------------------------------------------------------------------------
int APIENTRY wWinMain(HINSTANCE instance, HINSTANCE, LPWSTR, int) {
    nexys::Application app;

    if (!app.Initialize(instance)) {
        MessageBoxW(nullptr,
                    L"Não foi possível inicializar o Nexys External.\n"
                    L"Verifique se o DirectX 11 e o DirectComposition estão disponíveis.",
                    L"Nexys External",
                    MB_OK | MB_ICONERROR);
        return 1;
    }

    return app.Run();
}
