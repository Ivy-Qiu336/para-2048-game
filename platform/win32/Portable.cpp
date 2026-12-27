// Lightweight Windows runner for PCs without a Cocos SDK.
// All rules, layouts, button hit tests, gestures and sounds use the same GameView.
#define NOMINMAX
#include <windows.h>
#include <windowsx.h>
#include <mmsystem.h>
#include <shlobj.h>

#include <algorithm>
#include <cmath>
#include <memory>
#include <string>

#include "ui/GameView.hpp"

namespace {
using namespace puzzle2048;

std::wstring wide(const std::string& utf8) {
    const int count = MultiByteToWideChar(CP_UTF8,0,utf8.c_str(),-1,nullptr,0);
    std::wstring result(count,L'\0');
    MultiByteToWideChar(CP_UTF8,0,utf8.c_str(),-1,&result[0],count);
    result.resize(count-1);
    return result;
}

std::string saveDirectory() {
    wchar_t base[MAX_PATH]{};
    if (FAILED(SHGetFolderPathW(nullptr,CSIDL_LOCAL_APPDATA,nullptr,0,base))) {
        return "";
    }
    const std::wstring dir = std::wstring(base) + L"\\Merge2048";
    if (!CreateDirectoryW(dir.c_str(),nullptr) && GetLastError() != ERROR_ALREADY_EXISTS) {
        return "";
    }
    const int size = WideCharToMultiByte(CP_UTF8,0,dir.c_str(),-1,nullptr,0,nullptr,nullptr);
    std::string result(size,'\0');
    WideCharToMultiByte(CP_UTF8,0,dir.c_str(),-1,&result[0],size,nullptr,nullptr);
    result.resize(size-1);
    return result;
}

COLORREF rgb(int color) {
    return RGB((color>>16)&255,(color>>8)&255,color&255);
}

struct Frame {
    double scale;
    int left, top;

    Frame(int w, int h) : scale(std::min(w/1280.0,h/800.0)),
        left((w-static_cast<int>(1280*scale))/2), top((h-static_cast<int>(800*scale))/2) {}
    int x(int value) const { return left+static_cast<int>(std::round(value*scale)); }
    int y(int value) const { return top+static_cast<int>(std::round(value*scale)); }
    POINT local(LPARAM param) const {
        return {static_cast<LONG>((GET_X_LPARAM(param)-left)/scale),
                static_cast<LONG>((GET_Y_LPARAM(param)-top)/scale)};
    }
};

void draw(HDC dc, int w, int h, const GameView& view) {
    const Frame frame(w,h);
    auto brush = static_cast<HBRUSH>(GetStockObject(DC_BRUSH));
    RECT client{0,0,w,h};
    SetDCBrushColor(dc,rgb(0x212344));
    FillRect(dc,&client,brush);
    for (const auto& block : view.blocks()) {
        const auto& b = block.area;
        RECT box{frame.x(b.x),frame.y(b.y),frame.x(b.x+b.width),frame.y(b.y+b.height)};
        SetDCBrushColor(dc,rgb(block.rgb));
        FillRect(dc,&box,brush);
    }
    SetBkMode(dc,TRANSPARENT);
    for (const auto& label : view.labels()) {
        const int size = static_cast<int>(std::round(frame.scale * label.size));
        HFONT font = CreateFontW(-size,0,0,0,FW_BOLD,FALSE,FALSE,FALSE,DEFAULT_CHARSET,
                                 OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,ANTIALIASED_QUALITY,
                                 DEFAULT_PITCH,L"Microsoft YaHei");
        auto previous = SelectObject(dc,font);
        SetTextColor(dc,rgb(label.rgb));
        RECT r{frame.x(label.x)-w,frame.y(label.y)-size,frame.x(label.x)+w,frame.y(label.y)+size};
        DrawTextW(dc,wide(label.value).c_str(),-1,&r,DT_SINGLELINE|DT_CENTER|DT_VCENTER|DT_NOPREFIX);
        SelectObject(dc,previous);
        DeleteObject(font);
    }
}

bool command(const std::wstring& request) {
    return mciSendStringW(request.c_str(),nullptr,0,nullptr) == 0;
}

bool play(const std::wstring& name, const std::wstring& channel, bool loop) {
    wchar_t path[MAX_PATH]{};
    GetModuleFileNameW(nullptr,path,MAX_PATH);
    const std::wstring exe(path);
    const auto file = exe.substr(0,exe.find_last_of(L"\\/")+1)+L"Resources\\audio\\"+name+L".mp3";
    if (!command(L"open \""+file+L"\" type mpegvideo alias "+channel)) {
        return false;
    }
    command(L"setaudio "+channel+L" volume to "+(loop ? L"450" : L"950"));
    return command(L"play "+channel+(loop ? L" repeat" : L""));
}

void sound(GameView& view) {
    static std::string track;
    const Cue cue = view.takeCue();
    if (!view.soundEnabled() || track != view.music() || cue != Cue::None) {
        command(L"close effect");
    }
    if (track != view.music()) {
        command(L"close music");
        track = view.music();
        if (!track.empty() && !play(wide(track),L"music",true)) {
            track.clear();
        }
    }
    if (cue != Cue::None) {
        const auto effect = cue == Cue::Over ? L"over" : (cue == Cue::Clear ? L"clear" : L"redeem");
        play(effect,L"effect",false);
    }
}

void key(GameView& view, WPARAM code) {
    switch (code) {
        case VK_LEFT: case 'A': view.move(Direction::Left); break;
        case VK_RIGHT: case 'D': view.move(Direction::Right); break;
        case VK_UP: case 'W': view.move(Direction::Up); break;
        case VK_DOWN: case 'S': view.move(Direction::Down); break;
        case VK_ESCAPE: view.act(Action::Menu); break;
        case VK_RETURN: view.confirm(); break;
        case 'H': view.act(Action::Hint); break;
        case 'Z': view.act(Action::Undo); break;
    }
}

LRESULT CALLBACK windowProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    static std::unique_ptr<GameView> view;
    static POINT down{};
    RECT client{};
    GetClientRect(hwnd,&client);
    const int w = std::max(1L,client.right);
    const int h = std::max(1L,client.bottom);
    const Frame frame(w,h);
    switch (msg) {
        case WM_CREATE:
            view.reset(new GameView(saveDirectory()));
            sound(*view);
            return 0;
        case WM_KEYDOWN:
            if ((lp & (1L<<30)) == 0) {
                key(*view,wp);
                sound(*view);
                InvalidateRect(hwnd,nullptr,FALSE);
            }
            return 0;
        case WM_LBUTTONDOWN:
            down = frame.local(lp);
            SetCapture(hwnd);
            return 0;
        case WM_LBUTTONUP:
            if (GetCapture() == hwnd) {
                ReleaseCapture();
                const auto up = frame.local(lp);
                view->gesture(down.x,down.y,up.x,up.y);
                sound(*view);
                InvalidateRect(hwnd,nullptr,FALSE);
            }
            return 0;
        case WM_MOUSEMOVE: {
            const auto cursor = frame.local(lp);
            const bool hand = view->hit(cursor.x,cursor.y) != Action::None;
            SetCursor(LoadCursor(nullptr,hand ? IDC_HAND : IDC_ARROW));
            return 0;
        }
        case WM_ERASEBKGND: return 1;
        case WM_PAINT: {
            PAINTSTRUCT paint{};
            auto dc = BeginPaint(hwnd,&paint);
            auto back = CreateCompatibleDC(dc);
            auto image = CreateCompatibleBitmap(dc,w,h);
            auto previous = SelectObject(back,image);
            draw(back,w,h,*view);
            BitBlt(dc,0,0,w,h,back,0,0,SRCCOPY);
            SelectObject(back,previous);
            DeleteObject(image);
            DeleteDC(back);
            EndPaint(hwnd,&paint);
            return 0;
        }
        case WM_DESTROY:
            command(L"close music");
            command(L"close effect");
            PostQuitMessage(0);
            return 0;
    }
    return DefWindowProcW(hwnd,msg,wp,lp);
}
}  // namespace

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, PWSTR, int show) {
    SetProcessDPIAware();
    WNDCLASSW wc{};
    wc.style = CS_HREDRAW|CS_VREDRAW;
    wc.hInstance = instance;
    wc.lpfnWndProc = windowProc;
    wc.lpszClassName = L"PixelPark2048";
    wc.hCursor = LoadCursor(nullptr,IDC_ARROW);
    if (!RegisterClassW(&wc)) return 1;
    RECT area{};
    SystemParametersInfoW(SPI_GETWORKAREA,0,&area,0);
    const int w = area.right-area.left;
    const int h = area.bottom-area.top;
    const double scale = std::min(1.0,std::min((w-40)/1280.0,(h-70)/800.0));
    RECT rect{0,0,static_cast<LONG>(1280*scale),static_cast<LONG>(800*scale)};
    AdjustWindowRect(&rect,WS_OVERLAPPEDWINDOW,FALSE);
    const int ow = rect.right-rect.left;
    const int oh = rect.bottom-rect.top;
    auto hwnd = CreateWindowW(wc.lpszClassName,L"2048  像素公园",WS_OVERLAPPEDWINDOW,
        area.left+(w-ow)/2,area.top+(h-oh)/2,ow,oh,nullptr,nullptr,instance,nullptr);
    if (!hwnd) return 2;
    ShowWindow(hwnd,show);
    MSG msg{};
    while (GetMessageW(&msg,nullptr,0,0)>0) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    return 0;
}
