/*
 * FHotKey - F13-F24 Keyboard Simulator
 *
 * Copyright (C) 2026  WBlackTL
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU Affero General Public License as published
 * by the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU Affero General Public License for more details.
 *
 * You should have received a copy of the GNU Affero General Public License
 * along with this program.  If not, see <https://www.gnu.org/licenses/>.
 *
 * Description:
 * A C++ based utility to simulate F13-F24 key presses, which are absent on standard keyboards.
 * Supports direct GUI triggering and keyboard shortcuts (Shift+F1~F12 maps to F13~F24).
 * Features a configurable delay timer and visual progress bar to prevent accidental repeated triggers.
 */

#define _WIN32_WINNT 0x0601
#include <Windows.h>
#include <CommCtrl.h>
#include <string>
#include <cstdio>
#include <cstdlib>

#pragma comment(lib, "comctl32.lib")
#pragma comment(lib, "user32.lib")
#pragma comment(lib, "gdi32.lib")

// Custom virtual key constant definitions
const int vKeyboard_f1  = VK_F1;
const int vKeyboard_f2  = VK_F2;
const int vKeyboard_f3  = VK_F3;
const int vKeyboard_f4  = VK_F4;
const int vKeyboard_f5  = VK_F5;
const int vKeyboard_f6  = VK_F6;
const int vKeyboard_f7  = VK_F7;
const int vKeyboard_f8  = VK_F8;
const int vKeyboard_f9  = VK_F9;
const int vKeyboard_f10 = VK_F10;
const int vKeyboard_f11 = VK_F11;
const int vKeyboard_f12 = VK_F12;

const int vKeyboard_f13 = 0x7C;
const int vKeyboard_f14 = 0x7D;
const int vKeyboard_f15 = 0x7E;
const int vKeyboard_f16 = 0x7F;
const int vKeyboard_f17 = 0x80;
const int vKeyboard_f18 = 0x81;
const int vKeyboard_f19 = 0x82;
const int vKeyboard_f20 = 0x83;
const int vKeyboard_f21 = 0x84;
const int vKeyboard_f22 = 0x85;
const int vKeyboard_f23 = 0x86;
const int vKeyboard_f24 = 0x87;

// Global GUI Controls
HWND hEditDelay = NULL;
HWND hProgressBar = NULL;
HWND hButtonList[12] = { 0 };

// Runtime state
volatile bool g_isRunning = false;

// Key code array for F13 ~ F24
const int F_KEYS[12] =
{
    vKeyboard_f13, vKeyboard_f14, vKeyboard_f15, vKeyboard_f16,
    vKeyboard_f17, vKeyboard_f18, vKeyboard_f19, vKeyboard_f20,
    vKeyboard_f21, vKeyboard_f22, vKeyboard_f23, vKeyboard_f24
};

/**
 * Simulate key press and release event
 * @param keyCode target virtual key code
 */
void simulateKeyPress(int keyCode)
{
    keybd_event(BYTE(keyCode), 0, 0, 0);
    Sleep(10);
    keybd_event(BYTE(keyCode), 0, KEYEVENTF_KEYUP, 0);
}

/**
 * Get validated delay value from input field
 * @return clamped delay milliseconds
 */
int getDelayValue()
{
    char buffer[16] = { 0 };
    GetWindowTextA(hEditDelay, buffer, _countof(buffer));
    int value = atoi(buffer);
    if (value < 100) value = 100;
    return value;
}

/**
 * Cooldown progress update thread
 */
DWORD WINAPI cooldownThread(LPVOID param)
{
    int delay = getDelayValue();
    int step = delay / 100;
    if (step <= 0) step = 1;

    for (int i = 1; i <= 100; ++i)
    {
        SendMessage(hProgressBar, PBM_SETPOS, i, 0);
        Sleep(step);
    }

    SendMessage(hProgressBar, PBM_SETPOS, 0, 0);
    g_isRunning = false;
    return 0;
}

/**
 * Trigger specified function key with cooldown lock
 * @param index array index of F_KEYS
 */
void triggerKey(int index)
{
    if (g_isRunning) return;

    g_isRunning = true;
    simulateKeyPress(F_KEYS[index]);
    CreateThread(NULL, 0, cooldownThread, NULL, 0, NULL);
}

/**
 * Global hotkey detection: Shift + F1 ~ F12
 */
void checkGlobalHotkey()
{
    if (!(GetKeyState(VK_SHIFT) & 0x8000))
        return;

    for (int i = 0; i < 12; ++i)
    {
        int hotkey = vKeyboard_f1 + i;
        if (GetAsyncKeyState(hotkey) & 0x8000)
        {
            triggerKey(i);
            Sleep(120);
        }
    }
}

/**
 * Main window procedure
 */
LRESULT CALLBACK WindowProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    switch (msg)
    {
    case WM_COMMAND:
    {
        for (int i = 0; i < 12; ++i)
        {
            if ((HWND)lParam == hButtonList[i])
            {
                triggerKey(i);
                break;
            }
        }
        break;
    }
    case WM_TIMER:
        checkGlobalHotkey();
        break;

    case WM_DESTROY:
        KillTimer(hWnd, 1);
        PostQuitMessage(0);
        break;
    }

    return DefWindowProc(hWnd, msg, wParam, lParam);
}

/**
 * Program entry point
 */
int WINAPI WinMain(HINSTANCE hInst, HINSTANCE hPrev, LPSTR lpCmd, int nShow)
{
    InitCommonControls();

    const wchar_t CLASS_NAME[] = L"FHotKeyWindowClass";

    WNDCLASSEXW wc = { 0 };
    wc.cbSize        = sizeof(WNDCLASSEXW);
    wc.lpfnWndProc   = WindowProc;
    wc.hInstance     = hInst;
    wc.lpszClassName = CLASS_NAME;
    wc.hCursor       = LoadCursor(NULL, IDC_ARROW);
    RegisterClassExW(&wc);

    HWND hWnd = CreateWindowExW(
        0,
        CLASS_NAME,
        L"FHotKey - F13-F24 Simulator",
        WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX,
        CW_USEDEFAULT, CW_USEDEFAULT,
        520, 320,
        NULL, NULL, hInst, NULL
    );

    SetWindowPos(hWnd, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE);

    // Top layout: delay label + edit + progress bar
    CreateWindowW(L"STATIC", L"Delay (ms):",
        WS_CHILD | WS_VISIBLE,
        18, 14, 75, 24,
        hWnd, NULL, hInst, NULL);

    hEditDelay = CreateWindowW(L"EDIT", L"500",
        WS_CHILD | WS_VISIBLE | WS_BORDER,
        95, 14, 88, 24,
        hWnd, NULL, hInst, NULL);

    hProgressBar = CreateWindowW(PROGRESS_CLASSW, L"",
        WS_CHILD | WS_VISIBLE,
        195, 14, 180, 24,
        hWnd, NULL, hInst, NULL);
    SendMessage(hProgressBar, PBM_SETRANGE, 0, MAKELPARAM(0, 100));

    // Create F13 ~ F24 buttons
    int posX = 18;
    int posY = 55;
    for (int i = 0; i < 12; ++i)
    {
        wchar_t btnText[8];
        swprintf(btnText, _countof(btnText), L"F%d", 13 + i);

        hButtonList[i] = CreateWindowW(L"BUTTON", btnText,
            WS_CHILD | WS_VISIBLE,
            posX, posY, 70, 36,
            hWnd, NULL, hInst, NULL);

        posX += 78;
        if (posX > 460)
        {
            posX = 18;
            posY += 48;
        }
    }

    // Bottom hint label
    CreateWindowW(L"STATIC", L"Shift + F1~F12 = F13~F24",
        WS_CHILD | WS_VISIBLE | SS_CENTER,
        0, 262, 520, 20,
        hWnd, NULL, hInst, NULL);

    SetTimer(hWnd, 1, 20, NULL);
    ShowWindow(hWnd, nShow);
    UpdateWindow(hWnd);

    MSG m = { 0 };
    while (GetMessage(&m, NULL, 0, 0))
    {
        TranslateMessage(&m);
        DispatchMessage(&m);
    }

    UnregisterClassW(CLASS_NAME, hInst);
    return 0;
}