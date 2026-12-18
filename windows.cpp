#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <windowsx.h>
#include <objidl.h>
#include <shlwapi.h>
#include "desktop.hpp"
// Some Windows SDKs refer to unqualified min/max inside GDI+ headers.
using std::min;
using std::max;
#include <gdiplus.h>

namespace {
using namespace Gdiplus;
struct ImageResource {
    IStream* stream=nullptr;
    std::unique_ptr<Bitmap> bitmap;
    ImageResource(int id) {
        HRSRC info=FindResourceW(nullptr,MAKEINTRESOURCEW(id),RT_RCDATA);
        if(!info) return;
        auto bytes=static_cast<const BYTE*>(LockResource(LoadResource(nullptr,info)));
        if(bytes) stream=SHCreateMemStream(bytes,SizeofResource(nullptr,info));
        if(stream) bitmap.reset(Bitmap::FromStream(stream));
    }
    ~ImageResource() {
        bitmap.reset();
        if(stream) stream->Release();
    }
};
struct Painter {
    Graphics& graphics;
    ImageResource* images;
    static RectF rect(fro::Rect r) {
        return RectF(REAL(r.x),REAL(r.y),REAL(r.w),REAL(r.h));
    }
    static Color color(unsigned rgb) { return Color(0xff000000u|rgb); }
    void panel(fro::Rect r,double radius,unsigned fill,unsigned stroke) {
        GraphicsPath path;
        const REAL d=REAL(2*radius);
        const auto box=rect(r);
        const REAL x=box.X,y=box.Y,right=box.GetRight()-d,bottom=box.GetBottom()-d;
        path.AddArc(x,y,d,d,180.f,90.f);
        path.AddArc(right,y,d,d,270.f,90.f);
        path.AddArc(right,bottom,d,d,0.f,90.f);
        path.AddArc(x,bottom,d,d,90.f,90.f);
        path.CloseFigure();
        SolidBrush background(color(fill));
        Pen outline(color(stroke),1.3f);
        graphics.FillPath(&background,&path);
        graphics.DrawPath(&outline,&path);
    }
    void text(fro::Rect r,const char* label,double size,unsigned ink,bool serif) {
        wchar_t wide[64]{};
        MultiByteToWideChar(CP_UTF8,0,label,-1,wide,64);
        Font font(serif?L"Georgia":L"Segoe UI Symbol",REAL(size),FontStyleRegular,UnitPixel);
        StringFormat style;
        style.SetAlignment(StringAlignmentCenter);
        style.SetLineAlignment(StringAlignmentCenter);
        SolidBrush brush(color(ink));
        graphics.DrawString(wide,-1,&font,rect(r),&style,&brush);
    }
    void flower(fro::Rect r,int index) {
        auto* picture=images[index].bitmap.get();
        if(picture) graphics.DrawImage(picture,rect(r));
    }
    void arrow(fro::Rect r) { text(r,u8"←",23,0xffe8ed,false); }
};
struct Player : fro::Desktop {
    ImageResource images[2]={{102},{103}};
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
            if(playing()) {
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
                StretchDIBits(dc,x,y,w,h,0,0,fro::width,fro::height,
                              frame(),&bitmap,DIB_RGB_COLORS,SRCCOPY);
            }
            Graphics graphics(dc);
            graphics.SetSmoothingMode(SmoothingModeAntiAlias);
            graphics.SetTextRenderingHint(TextRenderingHintAntiAliasGridFit);
            graphics.SetInterpolationMode(InterpolationModeHighQualityBilinear);
            if(!playing()) graphics.Clear(Color(255,6,5,10));
            Painter painter{graphics,images};
            controls(painter,{double(area.right),double(area.bottom)});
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
            if (player && player->playing() && !IsIconic(hwnd)) InvalidateRect(hwnd,nullptr,FALSE);
            return 0;
        case WM_PAINT:
            if(player) { player->paint(hwnd); return 0; }
            break;
        case WM_KEYDOWN:
            if(key==VK_ESCAPE) { DestroyWindow(hwnd); return 0; }
            if(!player || (param & (1L<<30))) break;
            if(key==VK_BACK) player->back();
            else if(key==VK_SPACE || key==VK_RETURN) player->activate();
            else if(!player->playing() && (key==VK_LEFT || key==VK_RIGHT || key==VK_TAB))
                player->selected=1-player->selected;
            else break;
            InvalidateRect(hwnd,nullptr,FALSE);
            return 0;
        case WM_LBUTTONDOWN: {
            if(!player) break;
            RECT area{};
            GetClientRect(hwnd,&area);
            player->click({double(area.right),double(area.bottom)},GET_X_LPARAM(param),GET_Y_LPARAM(param));
            InvalidateRect(hwnd,nullptr,FALSE);
            return 0;
        }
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
    struct Session {
        ULONG_PTR token=0;
        ~Session() { if(token) Gdiplus::GdiplusShutdown(token); }
    } session;
    Gdiplus::GdiplusStartupInput input;
    if(Gdiplus::GdiplusStartup(&session.token,&input,nullptr)!=Gdiplus::Ok) return 1;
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
