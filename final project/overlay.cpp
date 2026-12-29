#include "overlay.h"
#include <opencv2/opencv.hpp>
#include <cmath>
#include <cstring>

#pragma comment(lib, "gdi32.lib")
#pragma comment(lib, "user32.lib")

using namespace cv;

DesktopOverlay::DesktopOverlay()
{
    hwnd = nullptr;
    running = true;
}

void DesktopOverlay::setAction(PawAction action)
{
    if (controller.getAction() != action)
    {
        controller.setAction(action);
    }
}

bool DesktopOverlay::isRunning() const
{
    return running;
}

void DesktopOverlay::updateFrame()
{
    MSG msg = {};

    while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE))
    {
        if (msg.message == WM_QUIT)
        {
            running = false;
            return;
        }

        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
}

bool DesktopOverlay::create(HINSTANCE hInstance)
{
    const wchar_t CLASS_NAME[] = L"PixelPawOverlay";

    WNDCLASSW wc = {};

    wc.lpfnWndProc = WindowProc;
    wc.hInstance = hInstance;
    wc.lpszClassName = CLASS_NAME;
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);

    if (!RegisterClassW(&wc) &&
        GetLastError() != ERROR_CLASS_ALREADY_EXISTS)
    {
        return false;
    }

    const int width = 180;
    const int height = 180;

    RECT workArea = {};

    SystemParametersInfoW(
        SPI_GETWORKAREA,
        0,
        &workArea,
        0
    );

    int x = workArea.right - width - 30;
    int y = workArea.bottom - height - 20;

    hwnd = CreateWindowExW(
        WS_EX_LAYERED | WS_EX_TOPMOST | WS_EX_TOOLWINDOW,
        CLASS_NAME,
        L"PixelPaw",
        WS_POPUP,
        x,
        y,
        width,
        height,
        nullptr,
        nullptr,
        hInstance,
        nullptr
    );

    if (!hwnd)
    {
        return false;
    }

    SetWindowLongPtrW(
        hwnd,
        GWLP_USERDATA,
        reinterpret_cast<LONG_PTR>(this)
    );

    SetLayeredWindowAttributes(
        hwnd,
        RGB(255, 0, 255),
        0,
        LWA_COLORKEY
    );

    ShowWindow(hwnd, SW_SHOW);
    UpdateWindow(hwnd);

    SetTimer(hwnd, 1, 30, nullptr);

    return true;
}

void DesktopOverlay::handleKeyboard()
{
    static bool previousEscape = false;

    bool escapePressed =
        (GetAsyncKeyState(VK_ESCAPE) & 0x8000) != 0;

    if (escapePressed && !previousEscape)
    {
        if (hwnd)
        {
            DestroyWindow(hwnd);
        }

        return;
    }

    previousEscape = escapePressed;
}

void DesktopOverlay::render()
{
    controller.update();

    const int width = 180;
    const int height = 180;

    Mat canvas(
        height,
        width,
        CV_8UC3,
        Scalar(255, 0, 255)
    );

    Mat robotLayer(
        height,
        width,
        CV_8UC3,
        Scalar(255, 0, 255)
    );

    PawEmotion emotion = controller.getEmotion();

    static int frameCount = 0;
    frameCount++;

    if (controller.getAction() == PawAction::IDLE)
    {
        int blinkCycle = frameCount % 120;

        if (blinkCycle >= 115)
        {
            emotion = PawEmotion::SLEEP;
        }
    }

    int offsetX = controller.getOffsetX();
    int offsetY = controller.getOffsetY();

    renderer.draw(
        robotLayer,
        42 + offsetX,
        42 + offsetY,
        emotion,
        4
    );

    double angle = controller.getRotation();

    if (std::abs(angle) > 0.01)
    {
        Point2f center(
            width / 2.0f,
            height / 2.0f
        );

        Mat rotationMatrix = getRotationMatrix2D(
            center,
            angle,
            1.0
        );

        warpAffine(
            robotLayer,
            canvas,
            rotationMatrix,
            canvas.size(),
            INTER_NEAREST,
            BORDER_CONSTANT,
            Scalar(255, 0, 255)
        );
    }
    else
    {
        canvas = robotLayer;
    }

    if (!hwnd)
    {
        return;
    }

    HDC hdc = GetDC(hwnd);

    if (!hdc)
    {
        return;
    }

    HDC memDC = CreateCompatibleDC(hdc);

    if (!memDC)
    {
        ReleaseDC(hwnd, hdc);
        return;
    }

    BITMAPINFO bmi = {};

    bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bmi.bmiHeader.biWidth = width;
    bmi.bmiHeader.biHeight = -height;
    bmi.bmiHeader.biPlanes = 1;
    bmi.bmiHeader.biBitCount = 24;
    bmi.bmiHeader.biCompression = BI_RGB;

    void* bits = nullptr;

    HBITMAP bitmap = CreateDIBSection(
        hdc,
        &bmi,
        DIB_RGB_COLORS,
        &bits,
        nullptr,
        0
    );

    if (bitmap && bits)
    {
        const int stride = (width * 3 + 3) & ~3;

        for (int y = 0; y < height; y++)
        {
            memcpy(
                static_cast<unsigned char*>(bits) + y * stride,
                canvas.ptr(y),
                width * 3
            );
        }

        HGDIOBJ oldBitmap = SelectObject(
            memDC,
            bitmap
        );

        BitBlt(
            hdc,
            0,
            0,
            width,
            height,
            memDC,
            0,
            0,
            SRCCOPY
        );

        SelectObject(memDC, oldBitmap);
    }

    if (bitmap)
    {
        DeleteObject(bitmap);
    }

    DeleteDC(memDC);
    ReleaseDC(hwnd, hdc);
}

LRESULT CALLBACK DesktopOverlay::WindowProc(
    HWND hwnd,
    UINT msg,
    WPARAM wParam,
    LPARAM lParam
)
{
    DesktopOverlay* app =
        reinterpret_cast<DesktopOverlay*>(
            GetWindowLongPtrW(
                hwnd,
                GWLP_USERDATA
            )
            );

    switch (msg)
    {
    case WM_TIMER:
    {
        if (app)
        {
            app->handleKeyboard();

            if (app->running && app->hwnd)
            {
                app->render();
            }
        }

        return 0;
    }

    case WM_DESTROY:
    {
        KillTimer(hwnd, 1);

        if (app)
        {
            app->running = false;
            app->hwnd = nullptr;
        }

        PostQuitMessage(0);

        return 0;
    }
    }

    return DefWindowProcW(
        hwnd,
        msg,
        wParam,
        lParam
    );
}

int DesktopOverlay::run()
{
    MSG msg = {};

    while (GetMessageW(&msg, nullptr, 0, 0) > 0)
    {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }

    return static_cast<int>(msg.wParam);
}