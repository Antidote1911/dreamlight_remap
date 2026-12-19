#include "window.hpp"
#include "win32/input.h"

#include <windowsx.h>
#include <cstring>

namespace {

std::wstring wide(const std::string &text)
{
    int size = MultiByteToWideChar(CP_UTF8, 0, text.data(), text.size(), nullptr, 0);
    std::wstring result(size, L'\0');
    MultiByteToWideChar(CP_UTF8, 0, text.data(), text.size(), result.data(), size);
    return result;
}

unsigned modifiers()
{
    return (GetKeyState(VK_SHIFT) < 0 ? 1 : 0) | (GetKeyState(VK_CAPITAL) & 1 ? 2 : 0) |
           (GetKeyState(VK_CONTROL) < 0 ? 4 : 0) | (GetKeyState(VK_MENU) < 0 ? 8 : 0) |
           (GetKeyState(VK_RMENU) < 0 ? 0x80 : 0);
}

} // namespace

struct Window::Impl {
    HWND hwnd = nullptr;
    RECT drag{};
    BITMAPINFO bitmap{};
    std::vector<WinEvent> pending;
    bool tracking = false;

    static LRESULT CALLBACK procedure(HWND hwnd, UINT msg, WPARAM w, LPARAM l)
    {
        if (msg == WM_NCCREATE) {
            auto *create = reinterpret_cast<CREATESTRUCTW *>(l);
            SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(create->lpCreateParams));
        }
        auto *self = reinterpret_cast<Impl *>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
        if (!self) return DefWindowProcW(hwnd, msg, w, l);
        const int x = GET_X_LPARAM(l), y = GET_Y_LPARAM(l);
        auto &events = self->pending;
        switch (msg) {
        case WM_CLOSE: events.push_back({WinEvent::Close}); return 0;
        case WM_KILLFOCUS: events.push_back({WinEvent::FocusOut}); return 0;
        case WM_NCHITTEST: {
            POINT point{x, y};
            ScreenToClient(hwnd, &point);
            return PtInRect(&self->drag, point) ? HTCAPTION : HTCLIENT;
        }
        case WM_MOUSEMOVE:
            if (!self->tracking) {
                TRACKMOUSEEVENT request{sizeof(request), TME_LEAVE, hwnd, 0};
                self->tracking = TrackMouseEvent(&request);
            }
            events.push_back({WinEvent::MouseMove, x, y});
            return 0;
        case WM_MOUSELEAVE:
            self->tracking = false;
            events.push_back({WinEvent::MouseLeave});
            return 0;
        case WM_MOUSEWHEEL:
            events.push_back({WinEvent::Wheel, x, y, GET_WHEEL_DELTA_WPARAM(w) > 0 ? 1 : -1});
            return 0;
        case WM_LBUTTONDOWN: case WM_RBUTTONDOWN: case WM_MBUTTONDOWN: case WM_XBUTTONDOWN: {
            const int code = win32::mouseCode(msg, GET_XBUTTON_WPARAM(w));
            if (code >= 0) events.push_back({WinEvent::MouseDown, x, y, code});
            return msg == WM_XBUTTONDOWN;
        }
        case WM_XBUTTONUP: return TRUE;
        case WM_SYSKEYDOWN: case WM_KEYDOWN: {
            if (msg == WM_SYSKEYDOWN && w == VK_F4 && (l & (1 << 29))) break;
            const int code = win32::keyCode((l >> 16) & 0xff, l & (1 << 24), w);
            if (code >= 0) events.push_back({WinEvent::Key, 0, 0, code, modifiers()});
            return 0;
        }
        }
        return DefWindowProcW(hwnd, msg, w, l);
    }
};

Window::Window() = default;
Window::~Window() { close(); }

bool Window::open(int width, int height, const std::string &title)
{
    close();
    WNDCLASSW cls{};
    cls.hInstance = GetModuleHandleW(nullptr);
    cls.lpfnWndProc = Impl::procedure;
    cls.lpszClassName = L"dreamlight-remap";
    cls.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    if (!RegisterClassW(&cls) && GetLastError() != ERROR_CLASS_ALREADY_EXISTS) return false;

    d_ = new Impl;
    auto &info = d_->bitmap.bmiHeader;
    info.biSize = sizeof(info);
    info.biWidth = width;
    info.biHeight = -height; // première ligne en haut, comme la surface Cairo
    info.biPlanes = 1;
    info.biBitCount = 32;
    info.biCompression = BI_RGB;

    RECT area{};
    SystemParametersInfoW(SPI_GETWORKAREA, 0, &area, 0);
    d_->hwnd = CreateWindowExW(0, cls.lpszClassName, wide(title).c_str(), WS_POPUP | WS_MINIMIZEBOX | WS_SYSMENU,
                              (area.left + area.right - width) / 2, (area.top + area.bottom - height) / 2,
                              width, height, nullptr, nullptr, cls.hInstance, d_);
    if (!d_->hwnd) {
        close();
        return false;
    }
    ShowWindow(d_->hwnd, SW_SHOW);
    return true;
}

void Window::setDragArea(int x0, int y0, int x1, int y1) { d_->drag = {x0, y0, x1, y1}; }
void Window::minimize() { ShowWindow(d_->hwnd, SW_MINIMIZE); }

void Window::close()
{
    if (!d_) return;
    if (d_->hwnd) DestroyWindow(d_->hwnd);
    delete d_;
    d_ = nullptr;
}

bool Window::poll(std::vector<WinEvent> &events)
{
    if (!d_) return false;
    MSG msg;
    while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE)) {
        if (msg.message == WM_QUIT) return false;
        DispatchMessageW(&msg);
    }
    events.swap(d_->pending);
    d_->pending.clear();
    return true;
}

void Window::present(const uint32_t *pixels)
{
    if (!d_ || IsIconic(d_->hwnd)) return;
    HDC dc = GetDC(d_->hwnd);
    const auto &info = d_->bitmap.bmiHeader;
    SetDIBitsToDevice(dc, 0, 0, info.biWidth, -info.biHeight, 0, 0, 0, -info.biHeight, pixels, &d_->bitmap, DIB_RGB_COLORS);
    ReleaseDC(d_->hwnd, dc);
}

uint32_t Window::keyChar(int code, unsigned state) const
{
    const unsigned scan = win32::scanCode(code);
    const UINT vk = MapVirtualKeyW(scan, MAPVK_VSC_TO_VK_EX);
    if (!vk) return 0;
    BYTE keys[256]{};
    if (state & 1) keys[VK_SHIFT] = 0x80;
    if (state & 2) keys[VK_CAPITAL] = 1;
    if (state & 0x80) keys[VK_CONTROL] = keys[VK_MENU] = 0x80;
    keys[VK_NUMLOCK] = GetKeyState(VK_NUMLOCK) & 1;
    wchar_t result[4]{};
    // Ne pas modifier l'état des touches mortes en recherchant un libellé.
    const int count = ToUnicode(vk, scan & 0xff, keys, result, 4, 4);
    return count == 0 ? 0 : result[0];
}

bool Window::setClipboard(const std::string &text)
{
    const auto value = wide(text);
    const size_t bytes = (value.size() + 1) * sizeof(wchar_t);
    if (!d_ || !OpenClipboard(d_->hwnd)) return false;
    bool copied = false;
    HGLOBAL data = GlobalAlloc(GMEM_MOVEABLE, bytes);
    if (void *dest = GlobalLock(data)) {
        std::memcpy(dest, value.c_str(), bytes);
        GlobalUnlock(data);
        copied = EmptyClipboard() && SetClipboardData(CF_UNICODETEXT, data);
    }
    if (!copied && data) GlobalFree(data);
    CloseClipboard();
    return copied;
}
