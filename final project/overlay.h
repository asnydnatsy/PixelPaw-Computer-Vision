#pragma once

#include <windows.h>
#include "renderer.h"
#include "controller.h"

class DesktopOverlay
{
public:
    DesktopOverlay();

    bool create(HINSTANCE hInstance);
    int run();

    void setAction(PawAction action);
    void updateFrame();
    bool isRunning() const;

private:
    HWND hwnd;

    PixelPawRenderer renderer;
    PixelPawController controller;

    bool running;

    static LRESULT CALLBACK WindowProc(
        HWND hwnd,
        UINT msg,
        WPARAM wParam,
        LPARAM lParam
    );

    void render();
    void handleKeyboard();
};