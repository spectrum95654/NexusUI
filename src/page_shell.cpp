#include "nexus/ui/page_shell.hpp"
#include "nexus/ui/module_tile.hpp"
#include "nexus/ui/ui_status.hpp"
#include <GDIControls.hpp>
#include "nexus/ui/controls_view.hpp"
#include <GDITheme.hpp>
#include <dwmapi.h>
#include <algorithm>

namespace nexus::ui {
namespace {
constexpr int nav_id = 1; // los ids de la aplicación deben ser >= 100
constexpr wchar_t class_name[] = L"NexusUI.PageShell";
}

PageShell::~PageShell() {
    close();
    if (font_) DeleteObject(font_);
    if (surface_)
        DeleteObject(surface_);
}

void PageShell::apply_theme() noexcept {
    if (!window_)
        return;
    const bool dark = gdi_engine::system_prefers_dark();
    dark_ui::set_theme(dark);
    gdi_engine::set_window_theme(window_, dark);
    const auto theme = gdi_engine::theme_for_window(window_);
    gdi_engine::set_container_background(window_, theme.surface);
    if (surface_)
        DeleteObject(surface_);
    surface_ = CreateSolidBrush(theme.surface);
    const BOOL title_dark = dark;
    DwmSetWindowAttribute(window_, 20 /* DWMWA_USE_IMMERSIVE_DARK_MODE */, &title_dark, sizeof(title_dark));
    RedrawWindow(window_, nullptr, nullptr, RDW_INVALIDATE | RDW_ERASE | RDW_ALLCHILDREN);
}

// Dos tarjetas: navegación y contenido.
void PageShell::paint_background(HDC dc) noexcept {
    const auto theme = gdi_engine::theme_for_window(window_);
    RECT r{};
    GetClientRect(window_, &r);
    const UINT dpi = GetDpiForWindow(window_);
    auto px = [dpi](int v) { return MulDiv(v, static_cast<int>(dpi), 96); };
    const HBRUSH background = CreateSolidBrush(theme.background);
    FillRect(dc, &r, background);
    DeleteObject(background);
    const HPEN border = CreatePen(PS_SOLID, 1, theme.border);
    const HGDIOBJ old_pen = SelectObject(dc, border);
    const HGDIOBJ old_brush = SelectObject(dc, surface_ ? surface_ : GetStockObject(NULL_BRUSH));
    
    RoundRect(dc, px(5), px(90), r.right - px(5), r.bottom - px(5), px(16), px(16));
    SelectObject(dc, old_brush);
    SelectObject(dc, old_pen);
    DeleteObject(border);
    if(page_==dashboard.page && font_) {
        const int state=SaveDC(dc);
        SetViewportOrgEx(dc,px(6),px(98),nullptr);
        ControlsView::paint(window_,dc,dpi,font_,false,0,false);
        gdi_engine::DrawContext canvas(dc,dpi,theme);
        auto label=[&](int x,int y,int width,const wchar_t* value) {
            canvas.text({px(x),px(y),px(x+width),px(y+24)},value,font_,theme.text,
                DT_LEFT|DT_SINGLELINE|DT_VCENTER|DT_NOPREFIX|DT_END_ELLIPSIS);
        };
        label(53,113,210,L"Pantalla");
        label(350,113,210,L"Audio");
        label(53,228,235,L"Modo de proyección");
        label(59,70,492,L"Fuente de alimentación");
        try {
            auto status=battery ? battery():std::wstring(L"Batería");
            label(75,20,440,status.c_str());
        } catch (...) {}
        if(state) RestoreDC(dc,state);
    }
}

bool PageShell::open(HINSTANCE instance, const wchar_t *title, const std::vector<std::wstring> &pages) {
    close();
    if (pages.empty() || pages.size()>6 || (!icons.empty() && icons.size()!=pages.size()))
        return false;
    WNDCLASSW wc{};
    wc.lpfnWndProc = procedure;
    wc.hInstance = instance;
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.lpszClassName = class_name;
    if (!RegisterClassW(&wc) && GetLastError() != ERROR_CLASS_ALREADY_EXISTS)
        return false;
    if (!CreateWindowExW(0, class_name, title, (WS_OVERLAPPEDWINDOW & ~(WS_THICKFRAME|WS_MAXIMIZEBOX)) | WS_CLIPCHILDREN, CW_USEDEFAULT,
                         CW_USEDEFAULT, 700, 460, nullptr, nullptr, instance, this))
        return false;
    apply_theme(); // antes de crear los controles, para que lo hereden
    const UINT dpi=GetDpiForWindow(window_);
    RECT bounds{0,0,MulDiv(630,dpi,96),MulDiv(485,dpi,96)};
    AdjustWindowRectExForDpi(&bounds,GetWindowLongW(window_,GWL_STYLE),FALSE,0,dpi);
    SetWindowPos(window_,nullptr,0,0,bounds.right-bounds.left,bounds.bottom-bounds.top,SWP_NOMOVE|SWP_NOZORDER);
    if(font_) DeleteObject(font_);
    font_=gdi_engine::create_font(dpi,dark_ui::text_px);
    if(!font_) { close(); return false; }
    for (unsigned i=0;i<pages.size();++i) {
        HWND tile=CreateWindowW(L"BUTTON",pages[i].c_str(),WS_CHILD|WS_VISIBLE|BS_OWNERDRAW|WS_TABSTOP,
            0,0,0,0,window_,reinterpret_cast<HMENU>(static_cast<INT_PTR>(nav_id+i)),instance,nullptr);
        if(!tile){close();return false;}
        SendMessageW(tile,WM_SETFONT,reinterpret_cast<WPARAM>(font_),FALSE);
        tiles_.push_back(tile);
    }
    label_ = CreateWindowExW(0, L"STATIC", L"", WS_CHILD | WS_VISIBLE, 0, 0, 0, 0, window_, nullptr, instance,
                             nullptr);
    if (!label_) {
        close();
        return false;
    }
    SendMessageW(label_, WM_SETFONT, reinterpret_cast<WPARAM>(font_), TRUE);
    page_ = 0;
    return true;
}

void PageShell::show() noexcept {
    if (!window_)
        return;
    if (IsWindowVisible(window_)) {
        ShowWindow(window_, SW_RESTORE);
    } else {
        try {
            select(page_);
        } catch (...) {}
        SetTimer(window_, 1, 1000, nullptr);
        ShowWindow(window_, SW_SHOW);
    }
    SetForegroundWindow(window_);
}

void PageShell::close() noexcept {
    if (window_)
        DestroyWindow(window_);
}

bool PageShell::translate(MSG &message) noexcept {
    return window_ && IsDialogMessageW(window_, &message);
}

bool PageShell::keep(HWND control, int id, int page, Kind kind) {
    if (!control)
        return false;
    items_.push_back({control, id, page, kind});
    ShowWindow(control, page == page_ ? SW_SHOW : SW_HIDE);
    layout();
    return true;
}

const PageShell::Item *PageShell::find(int id) const noexcept {
    for (const auto &item : items_)
        if (item.id == id)
            return &item;
    return nullptr;
}

bool PageShell::add_slider(int page, int id, int low, int high, int value) {
    if (!window_)
        return false;
    if (const Item *old = find(id)) {
        DestroyWindow(old->window);
        items_.erase(items_.begin() + (old - items_.data()));
    }
    return keep(gdi_engine::create_slider(window_, id, low, high, value), id, page, Kind::Slider);
}

bool PageShell::add_dropdown(int page, int id, const std::vector<std::wstring> &options, int selected) {
    if (!window_ || options.empty())
        return false;
    if (const Item *old = find(id)) {
        DestroyWindow(old->window);
        items_.erase(items_.begin() + (old - items_.data()));
    }
    std::vector<const wchar_t *> names;
    for (const auto &option : options)
        names.push_back(option.c_str());
    return keep(gdi_engine::create_dropdown(window_, id, names.data(), static_cast<int>(names.size()), selected), id,
                page, Kind::Dropdown);
}

bool PageShell::add_toggle(int page, int id, const wchar_t *label, bool checked) {
    if (!window_)
        return false;
    if (const Item *old = find(id)) {
        DestroyWindow(old->window);
        items_.erase(items_.begin() + (old - items_.data()));
    }
    return keep(gdi_engine::create_toggle(window_, id, label, checked), id, page, Kind::Toggle);
}

void PageShell::set(int id, int value) noexcept {
    const Item *item = find(id);
    if (!item)
        return;
    if (item->kind == Kind::Slider)
        gdi_engine::set_slider(item->window, value);
    else if (item->kind == Kind::Dropdown)
        gdi_engine::set_dropdown(item->window, value);
    else
        gdi_engine::set_toggle(item->window, value != 0);
}

void PageShell::enable(int id, bool enabled) noexcept {
    if (const Item *item = find(id))
        EnableWindow(item->window, enabled);
}

void PageShell::refresh() noexcept {
    try {
        for(const auto &item:items_) if(item.kind==Kind::Custom && item.page==page_)
            InvalidateRect(item.window,nullptr,FALSE);
        if(page_==dashboard.page) InvalidateRect(window_,nullptr,TRUE);
        if (label_ && text && page_!=embedded_)
            SetWindowTextW(label_, text(page_).c_str());
    } catch (...) {}
}

void PageShell::redraw(int id) noexcept {
    if(const auto *item=find(id)) InvalidateRect(item->window,nullptr,FALSE);
}
bool PageShell::attach(int page,int id,HWND child) {
    return keep(child,id,page,Kind::Custom);
}
bool PageShell::card(int page,int id,const wchar_t *title,int x,int y,int width,int height) {
    const UINT dpi=GetDpiForWindow(window_);
    auto px=[dpi](int v){return MulDiv(v,dpi,96);};
    auto b=CreateWindowW(L"BUTTON",title,WS_CHILD|BS_OWNERDRAW|WS_TABSTOP,px(x),px(y),px(width),px(height),
        window_,reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)),GetModuleHandleW(nullptr),nullptr);
    if(!b) return false;
    SendMessageW(b,WM_SETFONT,reinterpret_cast<WPARAM>(font_),TRUE);
    return attach(page,id,b);
}
void PageShell::embed(int page, HWND pane) {
    pane_=pane;
    embedded_=page;
    layout();
}
void PageShell::select(int page) {
    for (auto tile:tiles_) InvalidateRect(tile,nullptr,TRUE);
    SetWindowTextW(label_,L"");
    page_ = page;
    InvalidateRect(window_,nullptr,TRUE);
    if (entered)
        entered(page);
    for (const auto &item : items_)
        ShowWindow(item.window, item.page == page_ ? SW_SHOW : SW_HIDE);
    layout();
    refresh();
}

void PageShell::layout() noexcept {
    if (!window_ || tiles_.empty() || !label_)
        return;
    RECT r{};
    GetClientRect(window_, &r);
    const UINT dpi = GetDpiForWindow(window_);
    auto px = [dpi](int v) { return MulDiv(v, static_cast<int>(dpi), 96); };
    const int x=px(22),width=px(586);
    const int left=(630-98*static_cast<int>(tiles_.size()))/2;
    for (int i=0;i<static_cast<int>(tiles_.size());++i)
        MoveWindow(tiles_[i],px(left+i*98),px(12),px(96),px(66),TRUE);
    if(pane_) SetWindowPos(pane_,nullptr,px(6),px(100),0,0,SWP_NOSIZE|SWP_NOZORDER);
    MoveWindow(label_,x,px(page_==embedded_?449:page_==dashboard.page?383:110),width,
               px(page_==embedded_?28:page_==dashboard.page?84:120),TRUE);
    int y=px(controls_top ? controls_top(page_) : 265);
    for (const auto &item : items_)
        if (item.page == page_ && item.kind!=Kind::Custom) {
            if(page_==dashboard.page) {
                if(item.id==dashboard.brightness || item.id==dashboard.volume) {
                    MoveWindow(item.window,px(item.id==dashboard.brightness ? 63:376),px(98+ControlsView::slider_y),px(220),px(26),TRUE);
                    continue;
                }
                if(item.id==dashboard.projection || item.id==dashboard.toggle) {
                    MoveWindow(item.window,px(item.id==dashboard.projection?59:350),px(98+ControlsView::combo_y),px(240),px(30),TRUE);
                    continue;
                }
            }
            MoveWindow(item.window, x, y, width, px(36), TRUE);
            y += px(50);
        }
}

LRESULT PageShell::message(UINT m, WPARAM w, LPARAM l) {
    if(m==WM_DESTROY && closing) closing();
    if (m == WM_SIZE) {
        layout();
        return 0;
    }
    if (m == WM_ERASEBKGND) {
        paint_background(reinterpret_cast<HDC>(w));
        return 1;
    }
    if (m == WM_CTLCOLORSTATIC && label_ && reinterpret_cast<HWND>(l) == label_ && surface_) {
        const auto theme = gdi_engine::theme_for_window(window_);
        SetTextColor(reinterpret_cast<HDC>(w), theme.text);
        SetBkColor(reinterpret_cast<HDC>(w), theme.surface);
        return reinterpret_cast<LRESULT>(surface_);
    }
    if (m == WM_SETTINGCHANGE && l && lstrcmpW(reinterpret_cast<const wchar_t *>(l), L"ImmersiveColorSet") == 0) {
        apply_theme();
        return 0;
    }
    if (m == WM_SIZE)
        InvalidateRect(window_, nullptr, TRUE);
    if (m == WM_TIMER) {
        refresh();
        return 0;
    }
    if(m==ui_status::message) {
        SetWindowTextW(label_,reinterpret_cast<const wchar_t*>(l));
        return 0;
    }
    if(m==WM_DRAWITEM && l) {
        const auto &d=*reinterpret_cast<const DRAWITEMSTRUCT*>(l);
        if(paint && d.CtlID>=100) {
            paint(static_cast<int>(d.CtlID),d);
            return TRUE;
        }
        const unsigned index=d.CtlID-nav_id;
        if(index<tiles_.size()){
            nexus::ui::draw_module_tile(d,icons.empty()?static_cast<int>(index):icons[index],static_cast<int>(index)==page_);
            return TRUE;
        }
    }
    if(m==WM_COMMAND && LOWORD(w)>=nav_id && LOWORD(w)-nav_id<tiles_.size() && HIWORD(w)==BN_CLICKED) {
        const int selected=LOWORD(w)-nav_id;
        if(selected!=page_) select(selected);
        return 0;
    }
    if (m == WM_COMMAND || m == WM_HSCROLL) {
        for (const auto &item : items_) {
            const bool slider = item.kind == Kind::Slider;
            const bool match = m == WM_HSCROLL ? slider && item.window == reinterpret_cast<HWND>(l)
                                               : !slider && item.id == LOWORD(w);
            if (!match)
                continue;
            if(item.kind==Kind::Custom) {
                if(changed) changed(item.id,HIWORD(w));
                refresh();
                break;
            }
            const int value = slider                        ? gdi_engine::slider_value(item.window)
                              : item.kind == Kind::Dropdown ? gdi_engine::dropdown_value(item.window)
                                                            : gdi_engine::toggle_value(item.window) ? 1 : 0;
            const int id = item.id; // changed() puede sustituir controles
            if (value >= 0 && changed)
                changed(id, value);
            refresh();
            break;
        }
        return 0;
    }
    return DefWindowProcW(window_, m, w, l);
}

LRESULT CALLBACK PageShell::procedure(HWND h, UINT m, WPARAM w, LPARAM l) {
    if (m == WM_NCCREATE) {
        auto *self = static_cast<PageShell *>(reinterpret_cast<CREATESTRUCTW *>(l)->lpCreateParams);
        SetWindowLongPtrW(h, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(self));
        self->window_ = h;
    }
    auto *self = reinterpret_cast<PageShell *>(GetWindowLongPtrW(h, GWLP_USERDATA));
    if (!self)
        return DefWindowProcW(h, m, w, l);
    if (m == WM_NCDESTROY) {
        self->window_ = self->pane_ = self->label_ = nullptr;
        self->tiles_.clear();
        self->embedded_=-1;
        self->items_.clear();
        return DefWindowProcW(h, m, w, l);
    }
    try {
        return self->message(m, w, l);
    } catch (...) {
        return 0;
    }
}
}
