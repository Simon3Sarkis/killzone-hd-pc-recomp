// The game's window shows the icon of its program file: in its title, on the task bar and with Alt+Tab. The kit's window has none of its own.
#ifdef _WIN32                                                          // on Linux start.sh names the icon
#include "game.h"
#include "gpu.h"
#include "rt.h"
#include <shellapi.h>
#include <thread>
#include <windows.h>
#pragma comment(lib, "shell32.lib")
namespace tmx::rt { namespace {
void (*ready_was)(); void ready() {
    if (ready_was) ready_was(); std::thread([] {
        HWND w = nullptr; for (int i = 0; i < 600 && !(w = gpu::window()); i++) Sleep(100); wchar_t me[1024]; if (!w || !GetModuleFileNameW(nullptr, me, 1024)) return;
        for (auto [which, size] : { std::pair{ ICON_BIG, SM_CXICON }, { ICON_SMALL, SM_CXSMICON } }) { const int n = GetSystemMetricsForDpi(size, GetDpiForWindow(w)); HICON i = nullptr; UINT id; if (PrivateExtractIconsW(me, 0, n, n, &i, &id, 1, 0) == 1 && i) SendMessageTimeoutW(w, WM_SETICON, (WPARAM)which, (LPARAM)i, SMTO_ABORTIFHUNG, 2000, nullptr); }
        log("the window has its icon"); }).detach();
}
[[maybe_unused]] const bool on = [] { ready_was = game.code_ready; game.code_ready = ready; return true; }();      // this file's name comes after game.cpp in the alphabet, as it must: that one sets code_ready
} }
#endif
