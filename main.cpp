
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <mmsystem.h>
#include <cstdint>
#include <cmath>
#include <atomic>
#include <thread>
#include <vector>
#include <string>
#include <algorithm>

#pragma comment(lib, "winmm.lib")

// --------------------------------------------------
// CONFIGURAZIONE
// --------------------------------------------------

static constexpr DWORD PHASE_DURATION = 15000;
static constexpr int BUFFER_COUNT = 4;
static constexpr int BUFFER_MS = 20;

std::atomic<bool> running(true);
std::atomic<DWORD> startTime(0);

HBITMAP desktopBitmap = nullptr;
HDC desktopDC = nullptr;
int screenW = 0;
int screenH = 0;

// --------------------------------------------------
// BYTEBEAT 1
// --------------------------------------------------

BYTE Bytebeat1(uint32_t t)
{
    uint32_t v =
        ((t >> 9) ^
        ((t >> 9) - 1) ^
        1) % 13 * t;

    return static_cast<BYTE>(v & 255);
}

// --------------------------------------------------
// BYTEBEAT 2
// --------------------------------------------------

BYTE Bytebeat2(uint32_t t)
{
    static const char melody[] =
        "B*918/916-918/91B*918/916-918/91>*;2:1;26/;2:1;2>*;2:1;26/;2:1;2A*;291;28/;291;2A*;291;28/;291;2B*=-;,=-91=-;,=-B*=-;,=-91=-;,=-E*>6=4>692>6=4>6E*>6=4>692>6=4>6D*<3:1<380<3:1<3D*<3:1<380<3:1<3D(=4<3=481=4<3=4D(=4<3=481=4<3=4B(:18/:16.:18/:1B(:18/:16.:18/:1B&;2:1;26/;2:1;2B&;2:1;26/;2:1;2@&;,9*;,8/;,9*;,@&;,9*;,8/;,9*;,@%=-;,=-91=-;,=-@%=-;,=-91=-;,=->*=-;,=-92=-;,=->*=-;,=-92=-;,=->,8/6-8/428/6-8/>,8/6-8/428/6-8/=-412/4192412141=-412/4192412141;-6341613/634163;-6341613/634163;,8/6-8/528/6-8/;,8/6-8/528/6";

    uint32_t index = t >> 12;

    unsigned char ch = 0;

    if (index < sizeof(melody) - 1)
        ch = static_cast<unsigned char>(melody[index]);

    double a =
        30.0 * t *
        std::pow(2.0, ((double)ch / 12.0) - 7.0) / 4.0;

    double result =
        (
            std::fmod(a, 255.0) +
            std::fmod(a, 128.0) +
            std::fmod(a, 64.0) +
            std::fmod(a, 32.0) +
            std::fmod(a, 16.0) +
            std::fmod(a, 127.8) +
            std::fmod(a, 64.8) +
            std::fmod(a, 32.8) +
            std::fmod(a, 16.8)
        ) / 3.0;

    return static_cast<BYTE>(
        static_cast<int>(result) & 255
    );
}

// --------------------------------------------------
// AUDIO
// --------------------------------------------------

struct AudioBuffer
{
    WAVEHDR header{};
    std::vector<BYTE> data;
};

bool PlayPhase(int phase, int rate, DWORD duration)
{
    HWAVEOUT wave = nullptr;

    WAVEFORMATEX format{};
    format.wFormatTag = WAVE_FORMAT_PCM;
    format.nChannels = 1;
    format.nSamplesPerSec = rate;
    format.wBitsPerSample = 8;
    format.nBlockAlign = 1;
    format.nAvgBytesPerSec = rate;
    format.cbSize = 0;

    if (waveOutOpen(
        &wave,
        WAVE_MAPPER,
        &format,
        0,
        0,
        CALLBACK_NULL
    ) != MMSYSERR_NOERROR)
    {
        return false;
    }

    const int samples = rate * BUFFER_MS / 1000;

    AudioBuffer buffers[BUFFER_COUNT];

    for (int i = 0; i < BUFFER_COUNT; ++i)
    {
        buffers[i].data.resize(samples);

        buffers[i].header.lpData =
            reinterpret_cast<LPSTR>(buffers[i].data.data());

        buffers[i].header.dwBufferLength = samples;

        if (waveOutPrepareHeader(
            wave,
            &buffers[i].header,
            sizeof(WAVEHDR)
        ) != MMSYSERR_NOERROR)
        {
            waveOutReset(wave);

            for (int j = 0; j < i; ++j)
                waveOutUnprepareHeader(
                    wave,
                    &buffers[j].header,
                    sizeof(WAVEHDR)
                );

            waveOutClose(wave);
            return false;
        }
    }

    DWORD phaseStart = GetTickCount();
    uint32_t samplePosition = 0;

    // Il timer grafico parte insieme al primo audio.
    if (phase == 0)
        startTime.store(phaseStart);

    while (running.load())
    {
        DWORD elapsed = GetTickCount() - phaseStart;

        if (elapsed >= duration)
            break;

        for (int i = 0; i < BUFFER_COUNT; ++i)
        {
            WAVEHDR* h = &buffers[i].header;

            if (h->dwFlags & WHDR_INQUEUE)
                continue;

            if (h->dwFlags & WHDR_DONE)
                waveOutUnprepareHeader(
                    wave,
                    h,
                    sizeof(WAVEHDR)
                );

            if (!(h->dwFlags & WHDR_PREPARED))
            {
                if (waveOutPrepareHeader(
                    wave,
                    h,
                    sizeof(WAVEHDR)
                ) != MMSYSERR_NOERROR)
                    continue;
            }

            for (int s = 0; s < samples; ++s)
            {
                uint32_t t = samplePosition++;

                buffers[i].data[s] =
                    phase == 0
                    ? Bytebeat1(t)
                    : Bytebeat2(t);
            }

            if (waveOutWrite(
                wave,
                h,
                sizeof(WAVEHDR)
            ) != MMSYSERR_NOERROR)
            {
                running.store(false);
                break;
            }
        }

        Sleep(1);
    }

    waveOutReset(wave);

    for (int i = 0; i < BUFFER_COUNT; ++i)
    {
        waveOutUnprepareHeader(
            wave,
            &buffers[i].header,
            sizeof(WAVEHDR)
        );
    }

    waveOutClose(wave);

    return true;
}

void AudioThread()
{
    if (!PlayPhase(0, 16000, PHASE_DURATION))
    {
        running.store(false);
        return;
    }

    if (!running.load())
        return;

    PlayPhase(1, 32000, PHASE_DURATION);
}

// --------------------------------------------------
// CATTURA DESKTOP
// --------------------------------------------------

void CaptureDesktop()
{
    screenW = GetSystemMetrics(SM_CXSCREEN);
    screenH = GetSystemMetrics(SM_CYSCREEN);

    HDC screen = GetDC(nullptr);

    desktopDC = CreateCompatibleDC(screen);
    desktopBitmap = CreateCompatibleBitmap(
        screen,
        screenW,
        screenH
    );

    SelectObject(desktopDC, desktopBitmap);

    BitBlt(
        desktopDC,
        0,
        0,
        screenW,
        screenH,
        screen,
        0,
        0,
        SRCCOPY
    );

    ReleaseDC(nullptr, screen);
}

// --------------------------------------------------
// EFFETTO HALPME
// --------------------------------------------------

void DrawHALPME(HDC dc)
{
    RECT r;
    GetClientRect(WindowFromDC(dc), &r);

    SetBkMode(dc, TRANSPARENT);
    SetTextColor(dc, RGB(255, 0, 0));

    HFONT font = CreateFontW(
        65,
        0,
        0,
        0,
        FW_BOLD,
        FALSE,
        FALSE,
        FALSE,
        DEFAULT_CHARSET,
        OUT_DEFAULT_PRECIS,
        CLIP_DEFAULT_PRECIS,
        ANTIALIASED_QUALITY,
        DEFAULT_PITCH,
        L"Arial"
    );

    HFONT oldFont = (HFONT)SelectObject(dc, font);

    DrawTextW(
        dc,
        L"HALPME!",
        -1,
        &r,
        DT_CENTER | DT_VCENTER | DT_SINGLELINE
    );

    SelectObject(dc, oldFont);
    DeleteObject(font);
}

// --------------------------------------------------
// EFFETTO SCREENMELT
// --------------------------------------------------

void DrawScreenMelt(HDC dc, DWORD elapsed)
{
    if (!desktopDC)
        return;

    int bandHeight = 8;

    for (int y = 0; y < screenH; y += bandHeight)
    {
        int band = y / bandHeight;

        int offset =
            static_cast<int>(
                std::sin((elapsed * 0.003) + band * 0.18)
                * (elapsed * 0.0007)
            );

        offset = std::clamp(offset, -100, 100);

        BitBlt(
            dc,
            offset,
            y,
            screenW - abs(offset),
            bandHeight,
            desktopDC,
            0,
            y,
            SRCCOPY
        );

        if (offset > 0)
        {
            BitBlt(
                dc,
                0,
                y,
                offset,
                bandHeight,
                desktopDC,
                screenW - offset,
                y,
                SRCCOPY
            );
        }
        else if (offset < 0)
        {
            BitBlt(
                dc,
                screenW + offset,
                y,
                -offset,
                bandHeight,
                desktopDC,
                0,
                y,
                SRCCOPY
            );
        }
    }
}

// --------------------------------------------------
// FINESTRA GDI FULLSCREEN
// --------------------------------------------------

LRESULT CALLBACK WindowProc(
    HWND hwnd,
    UINT msg,
    WPARAM wParam,
    LPARAM lParam
)
{
    switch (msg)
    {
        case WM_ERASEBKGND:
            return 1;

        case WM_KEYDOWN:
            if (wParam == VK_ESCAPE)
            {
                running.store(false);
                DestroyWindow(hwnd);
            }
            return 0;

        case WM_PAINT:
        {
            PAINTSTRUCT ps;
            HDC dc = BeginPaint(hwnd, &ps);

            DWORD started = startTime.load();
            DWORD elapsed = started
                ? GetTickCount() - started
                : 0;

            if (started && elapsed < PHASE_DURATION)
            {
                DrawHALPME(dc);
            }
            else if (started && elapsed < PHASE_DURATION * 2)
            {
                DrawScreenMelt(
                    dc,
                    elapsed - PHASE_DURATION
                );
            }
            else if (started)
            {
                running.store(false);
                PostMessage(hwnd, WM_CLOSE, 0, 0);
            }

            EndPaint(hwnd, &ps);
            return 0;
        }

        case WM_CLOSE:
            running.store(false);
            DestroyWindow(hwnd);
            return 0;

        case WM_DESTROY:
            running.store(false);
            PostQuitMessage(0);
            return 0;
    }

    return DefWindowProc(hwnd, msg, wParam, lParam);
}

// --------------------------------------------------
// MAIN
// --------------------------------------------------

int WINAPI WinMain(
    HINSTANCE instance,
    HINSTANCE,
    LPSTR,
    int
)
{
    CaptureDesktop();

    const wchar_t CLASS_NAME[] = L"NorteSafeGDI";

    WNDCLASSW wc{};
    wc.lpfnWndProc = WindowProc;
    wc.hInstance = instance;
    wc.lpszClassName = CLASS_NAME;
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);

    RegisterClassW(&wc);

    HWND hwnd = CreateWindowExW(
        WS_EX_TOPMOST | WS_EX_TOOLWINDOW,
        CLASS_NAME,
        L"",
        WS_POPUP,
        0,
        0,
        screenW,
        screenH,
        nullptr,
        nullptr,
        instance,
        nullptr
    );

    if (!hwnd)
        return 1;

    ShowWindow(hwnd, SW_SHOW);
    UpdateWindow(hwnd);

    std::thread audio(AudioThread);

    SetTimer(hwnd, 1, 33, nullptr);

    MSG msg{};

    while (GetMessage(&msg, nullptr, 0, 0) > 0)
    {
        if (msg.message == WM_TIMER)
        {
            InvalidateRect(hwnd, nullptr, FALSE);

            DWORD started = startTime.load();

            if (started &&
                GetTickCount() - started >= PHASE_DURATION * 2)
            {
                running.store(false);
                PostMessage(hwnd, WM_CLOSE, 0, 0);
            }
        }

        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }

    running.store(false);

    if (audio.joinable())
        audio.join();

    KillTimer(hwnd, 1);

    if (desktopDC)
        DeleteDC(desktopDC);

    if (desktopBitmap)
        DeleteObject(desktopBitmap);

    return 0;
}
