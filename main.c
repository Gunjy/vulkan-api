#include "main.h"
#include "main_vk.h"

int __stdcall
wWinMain(HINSTANCE mHdl, HINSTANCE dummy, wchar_t *args, int flags)
{
    int res;
    MSG msg;
    HWND mWndHdl;
    WNDCLASS mWnd = 
    {
        .lpszClassName = L"VulkanAPI_04",
        .hInstance = mHdl,
        .lpfnWndProc = mWndCallback,
        .style = CS_HREDRAW | CS_VREDRAW,
        .hbrBackground = (HBRUSH)(COLOR_WINDOW)
    };

    RegisterClassW(&mWnd);

    mWndHdl = CreateWindowExW(0, L"VulkanAPI_04", L"VulkanAPI_03_window", WS_OVERLAPPEDWINDOW, \
                             CW_USEDEFAULT, CW_USEDEFAULT, 800, 600, NULL, NULL, mHdl, NULL);

    if (mWndHdl == NULL)
    {
        UnregisterClassW(L"WinAPI_04", mHdl);
        PostQuitMessage(-1);
        return -1;
    }

    if (run_vk(&mHdl, &mWndHdl))
    {
        DestroyWindow(mWndHdl);
        UnregisterClassW(L"WinAPI_04", mHdl);
        PostQuitMessage(-1);
        return -1;
    }

    ShowWindow(mWndHdl, SW_SHOWNORMAL);

    while (1)
    {
        if (PeekMessageW(&msg, NULL, 0, 0, PM_REMOVE))
        {
            if (msg.message == (WM_USER + 1))
                break;

            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }

        res = render_view();

        // VK_ERROR_OUT_OF_DATE_KHR
        if (res == -1000001004)
        {
            if (review_vk())
                break;
        }
        else if (res)
            break;

        Sleep(10);
    }

    stop_vk();

    DestroyWindow(mWndHdl);
    UnregisterClassW(L"WinAPI_04", mHdl);

    PostQuitMessage(0);

    return 0;
}

LRESULT __stdcall
mWndCallback(HWND mWndHdl, UINT msg, WPARAM w, LPARAM l)
{
    if (msg == WM_CLOSE)
    {
        PostMessageW(mWndHdl, (WM_USER + 1), w, l);
        return 0;
    }

    return DefWindowProcW(mWndHdl, msg, w, l);
}
