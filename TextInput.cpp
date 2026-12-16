#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>

#include "TextInput.h"

namespace {
    WNDPROC previousWindowProc = nullptr;
    std::u32string typedCharacters;

    LRESULT CALLBACK TextInputWindowProc(HWND window, UINT message, WPARAM wParam, LPARAM lParam) {
        if (message == WM_CHAR) typedCharacters.push_back(static_cast<char32_t>(wParam));
        if (previousWindowProc) return CallWindowProcW(previousWindowProc, window, message, wParam, lParam);
        return DefWindowProcW(window, message, wParam, lParam);
    }
}

void InstallTextInput(void* windowHandle) {
    if (!windowHandle) return;
    HWND window = static_cast<HWND>(windowHandle);
    SetLastError(0);
    const LONG_PTR previous = SetWindowLongPtrW(window, GWLP_WNDPROC,
        reinterpret_cast<LONG_PTR>(TextInputWindowProc));
    if (previous != 0 || GetLastError() == 0) previousWindowProc = reinterpret_cast<WNDPROC>(previous);
}

std::u32string TakeTypedText() {
    std::u32string result;
    result.swap(typedCharacters);
    return result;
}
