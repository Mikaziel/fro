#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include "bouquet.hpp"
#include <algorithm>
#include <chrono>

namespace {
using Clock=std::chrono::steady_clock;
struct Player {
    fro::Bouquet bouquet;
    Clock::time_point start=Clock::now();
    BITMAPINFO bitmap{};
    Player() {
        auto& b=bitmap.bmiHeader;
        b.biSize=sizeof(b);
        b.biWidth=fro::width;
        b.biHeight=-fro::height; // Top-down BGRA.
        b.biPlanes=1;
        b.biBitCount=32;
        b.biCompression=BI_RGB;
    }

    void paint(HWND hwnd) {
        PAINTSTRUCT ps{};
        HDC dc=BeginPaint(hwnd,&ps);
        RECT area{};
        GetClientRect(hwnd,&area);
        if (area.right>0 && area.bottom>0) {
            double scale=std::min(double(area.right)/fro::width,double(area.bottom)/fro::height);
            int w=int(fro::width*scale+.5),h=int(fro::height*scale+.5);
            int x=(area.right-w)/2,y=(area.bottom-h)/2;
            int saved=SaveDC(dc);
            ExcludeClipRect(dc,x,y,x+w,y+h);
            SetDCBrushColor(dc,RGB(6,5,10));
            FillRect(dc,&area,static_cast<HBRUSH>(GetStockObject(DC_BRUSH)));
            RestoreDC(dc,saved);
            SetStretchBltMode(dc,HALFTONE);
            SetBrushOrgEx(dc,0,0,nullptr);
            auto seconds=std::chrono::duration<double>(Clock::now()-start).count();
            StretchDIBits(dc,x,y,w,h,0,0,fro::width,fro::height,
                          bouquet.draw(seconds),&bitmap,DIB_RGB_COLORS,SRCCOPY);
        }
        EndPaint(hwnd,&ps);
    }
};
LRESULT CALLBACK windowProc(HWND hwnd,UINT message,WPARAM key,LPARAM param) {
    auto player=reinterpret_cast<Player*>(GetWindowLongPtrW(hwnd,GWLP_USERDATA));
    switch(message) {
        case WM_CREATE: {
            auto create=reinterpret_cast<CREATESTRUCTW*>(param);
            SetWindowLongPtrW(hwnd,GWLP_USERDATA,reinterpret_cast<LONG_PTR>(create->lpCreateParams));
            return SetTimer(hwnd,1,16,nullptr)?0:-1;
        }
        case WM_TIMER:
            if (!IsIconic(hwnd)) InvalidateRect(hwnd,nullptr,FALSE);
            return 0;
        case WM_PAINT:
            if(player) { player->paint(hwnd); return 0; }
            break;
        case WM_KEYDOWN:
            if(key==VK_ESCAPE) { DestroyWindow(hwnd); return 0; }
            if(key!=VK_SPACE || (param & (1L<<30))) break;
            [[fallthrough]];
        case WM_LBUTTONDOWN:
            if(player) player->start=Clock::now();
            InvalidateRect(hwnd,nullptr,FALSE);
            return 0;
        case WM_DESTROY:
            KillTimer(hwnd,1);
            PostQuitMessage(0);
            return 0;
    }
    return DefWindowProcW(hwnd,message,key,param);
}
}

int WINAPI wWinMain(HINSTANCE instance,HINSTANCE,PWSTR,int show) {
    SetProcessDPIAware();
    WNDCLASSW wc{};
    wc.hInstance=instance;
    wc.lpfnWndProc=windowProc;
    wc.lpszClassName=L"Frozinha";
    wc.hCursor=LoadCursorW(nullptr,IDC_ARROW);
    wc.hIcon=LoadIconW(instance,MAKEINTRESOURCEW(101));
    wc.style=CS_HREDRAW|CS_VREDRAW;
    if(!RegisterClassW(&wc)) return 1;

    RECT screen{};
    SystemParametersInfoW(SPI_GETWORKAREA,0,&screen,0);
    int sw=screen.right-screen.left,sh=screen.bottom-screen.top;
    double scale=.86*std::min(double(sw)/fro::width,double(sh)/fro::height);
    RECT rect{0,0,LONG(fro::width*scale),LONG(fro::height*scale)};
    AdjustWindowRect(&rect,WS_OVERLAPPEDWINDOW,FALSE);
    int w=rect.right-rect.left,h=rect.bottom-rect.top;
    Player player;
    HWND hwnd=CreateWindowW(wc.lpszClassName,L"Frozinha",WS_OVERLAPPEDWINDOW,
                             screen.left+(sw-w)/2,screen.top+(sh-h)/2,w,h,
                             nullptr,nullptr,instance,&player);
    if(!hwnd) return 1;
    ShowWindow(hwnd,show);
    UpdateWindow(hwnd);
    MSG msg{};
    while(GetMessageW(&msg,nullptr,0,0)>0) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    return int(msg.wParam);
}
