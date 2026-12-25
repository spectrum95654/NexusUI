#pragma once
#include "dark_ui.hpp"
#include "ui_status.hpp"
#include <functional>
#include <optional>
#include <stdexcept>
#include <string_view>
namespace nexus::ui::energy {
class Panel {
    using Values = std::array<unsigned,26>;
public:
    struct Settings { unsigned selected{}; std::array<Values,2> custom{}; };
    struct Source {
        std::function<Settings()> load;
        std::function<Values(bool)> read;
        std::function<Values()> live;
        std::function<void(const Values&,const Settings&)> apply;
        std::array<Values,7> presets{};
        std::array<const wchar_t*,9> names{};
        bool primary_only=false;
        unsigned mask=(1u<<26)-1;
    } source;
    bool included(unsigned i) const {
        return !source.primary_only || (i<20 && i%2==0) || i==20 || i==21;
    }
private:
    bool dynamic(unsigned i) const {
        if(source.primary_only)return false;
        return (i>=8 && i<12) || i==12 || i==14;
    }
    bool supported(unsigned i) const {return dynamic(i)||(source.mask&(1u<<i));}
    bool matches(const Values &a,const Values &b) const {
        for (unsigned i=0;i<a.size();++i)
            if (included(i) && supported(i) && !dynamic(i) && a[i]!=b[i]) return false;
        return true;
    }
    static std::optional<unsigned> percent_text(std::wstring_view s) {
        if (s.empty() || s.size()>3) return {};
        unsigned n=0;
        for (auto c:s) {
            if (c<L'0'||c>L'9') return {};
            n=n*10+unsigned(c-L'0');
        }
        if(n>100) return {};
        return n;
    }
    bool valid(const Values &v) const {
        for(unsigned i=0;i<26;++i) if(v[i]>(i<20?100u:i<22?6u:5u)) return false;
        for(unsigned i=0;i<4;++i)
            if(!v[4+i] || v[i]>v[4+i] || (included(12+i) && !dynamic(12+i) && v[12+i]>v[16+i])) return false;
        return true;
    }
    HWND combo{}, reset{}, apply_button{};
    std::array<HWND, 26> fields{};
    std::array<HWND, 20> spins{};
    std::array<RECT, 26> field_bounds{};
    HFONT font{};
    int dpi = 96;
    Settings config{};
    Values defaults{},active_values{};
    bool ready = false, defaults_valid = false;
    unsigned selected = 0,loaded_selection=0;
    static constexpr UINT_PTR live_timer = 760;

    int px(int n) const {
        return MulDiv(n, dpi, 96);
    }

    HWND add(const wchar_t *cls, const wchar_t *txt, DWORD style, int x, int y, int w, int h, int code = 0) {
        if (lstrcmpiW(cls, L"STATIC") == 0)
            style |= SS_CENTERIMAGE;
        auto c = dark_ui::create_control(
            0, cls, txt, WS_CHILD | WS_VISIBLE | WS_CLIPSIBLINGS | style, px(x), px(y), px(w), px(h), panel,
            reinterpret_cast<HMENU>(static_cast<INT_PTR>(code)), GetModuleHandleW(nullptr), nullptr);
        if (!c)
            throw std::runtime_error("CPU control");
        SendMessageW(c, WM_SETFONT, reinterpret_cast<WPARAM>(font), TRUE);
        gdi_engine::attach_native_control(c, cls, style);
        if (gdi_engine::is_rounded_dropdown(c))
            gdi_engine::place(c, px(x), px(y), px(w), px(code == 1 ? 30 : 23));
        return c;
    }

    void refresh_live() {
        if (source.primary_only || !panel || !IsWindowVisible(panel))
            return;
        try {
            const auto values = source.live();
            for (unsigned i = 0; i < 20; ++i)
                if (dynamic(i)) {
                    const unsigned n = values[i];
                    auto text = n <= 100 ? std::to_wstring(n) : L"—";
                    wchar_t old[16]{};
                    GetWindowTextW(fields[i], old, 16);
                    if (text != old) {
                        SetWindowTextW(fields[i], text.c_str());
                        InvalidateRect(panel, &field_bounds[i], FALSE);
                    }
                }
        } catch (...) {
            for (unsigned i = 0; i < 20; ++i)
                if (dynamic(i)) {
                    SetWindowTextW(fields[i], L"—");
                    InvalidateRect(panel, &field_bounds[i], FALSE);
                }
        }
    }

    Values displayed() const {
        return selected == 0  ? (defaults_valid?defaults:active_values)
               : selected < 7 ? source.presets[selected]
                              : config.custom[selected - 7];
    }

    bool editable(unsigned i) const noexcept {
        return ready && selected >= 7 && supported(i) && !dynamic(i);
    }

    // The values remain in the original HWNDs for reads and writes. In locked mode
    // the panel presents a read-only value cell using the engine's shared paint primitives.
    void paint_locked(HDC dc) {
        auto t = gdi_engine::theme_for_window(panel);
        auto dark = gdi_engine::inherited_dark(panel).value_or(false);
        gdi_engine::DrawContext c(dc, dpi, t);
        for (unsigned i = 0; i < 26; ++i) {
            if (!fields[i] || editable(i))
                continue;
            auto r = field_bounds[i];
            if (!RectVisible(dc, &r))
                continue;
            const auto kind = dynamic(i) ? gdi_engine::ReadonlyValueKind::Dynamic
                                                      : gdi_engine::ReadonlyValueKind::Preset;
            wchar_t value[128]{};
            if(!supported(i))value[0]=L'—';
            else if (i < 20)
                GetWindowTextW(fields[i], value, 128);
            else {
                auto index = SendMessageW(fields[i], CB_GETCURSEL, 0, 0);
                if (index >= 0 && SendMessageW(fields[i], CB_GETLBTEXTLEN, index, 0) < 128)
                    SendMessageW(fields[i], CB_GETLBTEXT, index, reinterpret_cast<LPARAM>(value));
            }
            gdi_engine::paint_readonly_value(dc, r, dpi, t, font, value, kind, dark);
        }
        const auto live_ink =
            gdi_engine::readonly_value_colors(t, dark, gdi_engine::ReadonlyValueKind::Dynamic).ink;
        const auto preset_ink =
            gdi_engine::readonly_value_colors(t, dark, gdi_engine::ReadonlyValueKind::Preset).ink;
        if(!source.primary_only) c.text({px(190), px(button_top()), px(310), px(button_top() + 26)}, L"Dinámico", font, live_ink,
               DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
        c.text({px(310), px(button_top()), px(428), px(button_top() + 26)}, L"Predefinido", font, preset_ink,
               DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
    }

    void populate() {
        auto v = displayed();
        bool edit = ready && selected >= 7;
        for (unsigned i = 0; i < 26; ++i) {
            if(!included(i)) continue;
            const bool enabled = editable(i);
            if (!dynamic(i)) {
                if (i < 20)
                    SetWindowTextW(fields[i],
                                   !ready ? L"" : std::to_wstring(v[i]).c_str());
                else
                    SendMessageW(fields[i], CB_SETCURSEL,
                                 !ready ? static_cast<WPARAM>(-1) : v[i], 0);
            }
            gdi_engine::set_native_enabled(fields[i], enabled);
            gdi_engine::set_native_visible(fields[i], enabled);
            if (i < 20) {
                gdi_engine::set_native_enabled(spins[i], enabled);
                gdi_engine::set_native_visible(spins[i], enabled);
            }
            InvalidateRect(panel, &field_bounds[i], TRUE);
        }
        gdi_engine::set_native_enabled(reset, edit && defaults_valid);
        gdi_engine::set_native_enabled(apply_button, ready && (selected != 0 || defaults_valid));
    }

    Values collect() {
        auto v = displayed();
        if (selected < 7)
            return v;
        for (unsigned i = 0; i < 26; ++i) {
            if (!included(i) || !supported(i) || dynamic(i))
                continue;
            if (i < 20) {
                wchar_t b[16]{};
                GetWindowTextW(fields[i], b, 16);
                auto p = percent_text(b);
                if (!p)
                    throw std::runtime_error("CPU percentage");
                v[i] = *p;
            } else {
                auto n = SendMessageW(fields[i], CB_GETCURSEL, 0, 0);
                if (n < 0)
                    throw std::runtime_error("CPU selection");
                v[i] = static_cast<unsigned>(n);
            }
        }
        if (!valid(v))
            throw std::runtime_error("CPU limits");
        return v;
    }

    void command(int code, int notification) {
        if (code == 1 && notification == CBN_SELCHANGE) {
            if (selected >= 7) {
                try {
                    config.custom[selected - 7] = collect();
                } catch (...) {}
            }
            auto n = SendMessageW(combo, CB_GETCURSEL, 0, 0);
            if (n >= 0 && n < 9)
                selected = static_cast<unsigned>(n);
            populate();
        } else if (code == 2 && notification == BN_CLICKED && selected >= 7 && defaults_valid) {
            config.custom[selected - 7] = defaults;
            populate();
        } else if (code == 3 && notification == BN_CLICKED && ready && (selected!=0||defaults_valid)) {
            auto v = collect();
            auto next = config;
            next.selected = selected;
            if (selected >= 7)
                next.custom[selected - 7] = v;
            source.apply(v,next);
            config = next;
            active_values=v;loaded_selection=selected;
            ui_status::show(panel, L"Perfil energético aplicado");
        }
    }

    static LRESULT CALLBACK proc(HWND h, UINT m, WPARAM w, LPARAM l) {
        auto p = reinterpret_cast<Panel *>(GetWindowLongPtrW(h, GWLP_USERDATA));
        if (m == WM_NCCREATE) {
            p = static_cast<Panel *>(reinterpret_cast<CREATESTRUCTW *>(l)->lpCreateParams);
            SetWindowLongPtrW(h, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(p));
        }
        if (p)
            try {
                if (m == WM_ERASEBKGND)
                    return dark_ui::erase(h, w);
                if (m == WM_PAINT) {
                    gdi_engine::PaintScope ps(h);
                    gdi_engine::paint_frame(h, ps.dc(), [&](HDC dc) { p->paint_locked(dc); });
                    return 0;
                }
                if (m == gdi_engine::gdi_engine_theme_changed() || m == WM_THEMECHANGED ||
                    m == WM_SYSCOLORCHANGE) {
                    InvalidateRect(h, nullptr, TRUE);
                    return 0;
                }
                if (m == WM_TIMER && w == live_timer) {
                    p->refresh_live();
                    return 0;
                }
                if (m == WM_DESTROY)
                    KillTimer(h, live_timer);
                if (m == WM_COMMAND) {
                    p->command(LOWORD(w), HIWORD(w));
                    return 0;
                }
                if (m == WM_CTLCOLORSTATIC || m == WM_CTLCOLOREDIT || m == WM_CTLCOLORLISTBOX ||
                    m == WM_CTLCOLORBTN)
                    return dark_ui::colors(m, w, l);
            } catch (...) {
                ui_status::show(h, L"No se pudo aplicar la configuración energética. Revisa los valores.");
                return 0;
            }
        return DefWindowProcW(h, m, w, l);
    }

public:
    HWND panel{};
    static constexpr int gap = 6,
                         first_row = 30 + gap + 18 + gap + 18 + gap, row_step = 23 + gap,
                         buttons_y = first_row + 8 * row_step;
    static constexpr int height = buttons_y + 26 + gap;

    int panel_height()const{return source.primary_only?height-24-2*row_step:height;}
    int button_top()const{return panel_height()-26-gap;}
    void create(HWND parent, HFONT f, int d, int top) {
        if (!source.load || !source.live || !source.read || !source.apply) throw std::logic_error("Energy bindings");
        defaults=source.presets[0];
        font = f;
        dpi = d;
        WNDCLASSW wc{};
        wc.hInstance = GetModuleHandleW(nullptr);
        wc.lpfnWndProc = proc;
        wc.hbrBackground = nullptr;
        wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
        wc.lpszClassName = L"NexusUI.CpuEnergy";
        if (!RegisterClassW(&wc) && GetLastError() != ERROR_CLASS_ALREADY_EXISTS)
            throw std::runtime_error("CPU panel class");
        panel = CreateWindowExW(WS_EX_CONTROLPARENT, wc.lpszClassName, L"", WS_CHILD | WS_CLIPCHILDREN, 0,
                                px(top), px(618), px(panel_height()), parent, nullptr,
                                wc.hInstance, this);
        if (!panel)
            throw std::runtime_error("CPU panel");
        const wchar_t *names[] = {L"Estado Min [%]",  L"Estado Max [%]", L"EPP [%]",       L"Núcleos Min [%]",
                                  L"Núcleos Max [%]", L"Turbo Boost",    L"Tareas cortas", L"Tareas largas"};
        int label_width = 0;
        HDC dc = GetDC(panel);
        if (dc) {
            auto old = SelectObject(dc, font);
            auto measure = [&](const wchar_t *t) {
                SIZE z{};
                GetTextExtentPoint32W(dc, t, lstrlenW(t), &z);
                label_width = (std::max)(label_width, MulDiv(z.cx, 96, dpi) + 2);
            };
            measure(L"Perfil energético");
            for (auto t : names)
                measure(t);
            SelectObject(dc, old);
            ReleaseDC(panel, dc);
        } else
            label_width = 112;
        const int start = 16 + label_width + 6, cell = (602 - start - 18) / 4, step = cell + 6;
        add(L"STATIC", L"Perfil energético", SS_RIGHT, 16, 0, label_width, 30);
        combo = add(L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_TABSTOP, start, 0, 602 - start, 240, 1);
        for (auto n : source.names)
            SendMessageW(combo, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(n));
        add(L"STATIC", L"CA", SS_CENTER, start, 36, cell * 2 + 6, 18);
        add(L"STATIC", L"Batería", SS_CENTER, start + step * 2, 36, cell * 2 + 6, 18);
        if (!source.primary_only) for (int j = 0; j < 4; ++j)
            add(L"STATIC", j % 2 ? L"P-Core" : L"E-Core", SS_CENTER, start + step * j, 60, cell, 18);
        const wchar_t *boost[] = {L"Deshabilitado",        L"Habilitado",         L"Agresivo",
                                  L"Eficiente habilitado", L"Eficiente agresivo", L"Agresivo garantizado",
                                  L"Eficiente garantizado"};
        const wchar_t *sched[] = {L"Todos",  L"Solo P",     L"Preferir P",
                                  L"Solo E", L"Preferir E", L"Automático"};
        for (int r = 0; r < 8; ++r) {
            if(source.primary_only && r>=6) continue;
            int y = first_row - (source.primary_only?24:0) + r * row_step;
            add(L"STATIC", names[r], SS_RIGHT, 16, y, label_width, 23);
            if (r < 5)
                for (int j = 0; j < 4; ++j) {
                    int i = r * 4 + j;
                    if(!included(i)) continue;
                    const int span=source.primary_only ? cell*2+6 : cell;
                    field_bounds[i] = {px(start + step * j), px(y), px(start + step * j + span), px(y + 23)};
                    auto c = fields[i] = add(L"EDIT", L"", ES_NUMBER | ES_CENTER | WS_TABSTOP,
                                             start + step * j, y, span - 20, 23);
                    SendMessageW(c, EM_SETLIMITTEXT, 3, 0);
                    spins[i] = gdi_engine::attach_numeric_stepper(c, 31000 + i, 0, 100);
                    if (!spins[i])
                        throw std::runtime_error("CPU stepper");
                    gdi_engine::place_numeric_stepper(
                        c, {px(start + step * j), px(y), px(start + step * j + span), px(y + 23)});
                }
            else
                for (int j = 0; j < 2; ++j) {
                    int i = 20 + (r - 5) * 2 + j;
                    field_bounds[i] = {px(start + step * 2 * j), px(y),
                                       px(start + step * 2 * j + cell * 2 + 6), px(y + 23)};
                    auto c = fields[i] = add(L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_TABSTOP,
                                             start + step * 2 * j, y, cell * 2 + 6, 180);
                    for (int k = 0; k < (r == 5 ? 7 : 6); ++k)
                        SendMessageW(c, CB_ADDSTRING, 0,
                                     reinterpret_cast<LPARAM>(r == 5 ? boost[k] : sched[k]));
                }
        }
        reset = add(L"BUTTON", L"Restablecer", WS_TABSTOP, 16, button_top(), 170, 26, 2);
        apply_button = add(L"BUTTON", L"Aplicar cambios", WS_TABSTOP, 432, button_top(), 170, 26, 3);
        gdi_engine::set_action_presentation(reset, dark_ui::action_presentation<dark_ui::PG::ActionReset>());
        gdi_engine::set_action_presentation(apply_button,
                                            dark_ui::action_presentation<dark_ui::PG::ActionCheck>());
    }

    void sync_external(){
        if(!ready || !panel || !IsWindowVisible(panel) || SendMessageW(combo,CB_GETDROPPEDSTATE,0,0))return;
        auto latest=source.read(false);
        if(matches(latest,active_values))return;
        if(selected>=7 || selected!=loaded_selection){
            ui_status::show(panel,L"El plan cambió. Se conserva la edición actual.");
            active_values=latest;
            return;
        }
        show(true);
    }
    void show(bool visible) {
        if (!panel)
            return;
        if (visible) {
            ready = false;
            defaults_valid = false;
            try {
                config = source.load();
                if (config.selected >= 9) config.selected=0;
                auto current = source.read(false);
                active_values=current;
                try {
                    defaults = source.read(true);
                    defaults_valid = true;
                } catch (...) {}
                selected = config.selected;
                bool matched = false;
                for (unsigned i = 0; i < 9; ++i) {
                    if (i == 0 && !defaults_valid)
                        continue;
                    auto v = i == 0 ? defaults : i < 7 ? source.presets[i] : config.custom[i - 7];
                    if (matches(v, current)) {
                        selected = i;
                        matched = true;
                        break;
                    }
                }
                if (!matched)
                    ui_status::show(panel, L"El plan activo no coincide con un perfil guardado");
                loaded_selection=selected;
                ready = true;
            } catch (...) {
                ui_status::show(panel, L"Parámetros de energía no disponibles");
            }
            SendMessageW(combo, CB_SETCURSEL, selected, 0);
            populate();
        }
        ShowWindow(panel, visible ? SW_SHOW : SW_HIDE);
        if (visible) {
            refresh_live();
            if(!source.primary_only)SetTimer(panel, live_timer, 2000, nullptr);
        } else
            KillTimer(panel, live_timer);
    }
};
}
