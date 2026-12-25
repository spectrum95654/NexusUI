#pragma once
#include "native_page.hpp"
#include <GDIGrid.hpp>
#include <GDIPopup.hpp>
#include <set>
namespace nexus::ui::devices {
template<class Provider> struct Panel {
    using Item=typename Provider::Item;using Category=typename Provider::Category;
    Provider &provider;
    HFONT font{};
    HWND grid{}, window{};
    std::wstring net_name = L"Sin conexión de red", net_ip = L"—", net_rx = L"—", net_tx = L"—";
    static constexpr UINT changed = WM_APP + 194;
    std::vector<Category> groups{{L"Puertos COM", {}},
                                 {L"USB", {}},
                                 {L"Bluetooth", {}},
                                 {L"Pantallas", {}},
                                 {L"Audio", {}},
                                 {L"Red", {}},
                                 {L"Almacenamiento", {}},
                                 {L"USB4 / Thunderbolt", {}}};
    std::set<std::wstring, std::less<>> expanded{L"Puertos COM"};

    struct Row {
        int group, item, detail;
    };

    std::vector<Row> rows;

    explicit Panel(Provider &p, HFONT f) : provider(p), font(f) {}

    void rebuild() {
        rows.clear();
        for (int i = 0; i < static_cast<int>(groups.size()); ++i) {
            auto &g = groups[i];
            if (g.items.empty())
                continue;
            rows.push_back({i, -1, -1});
            if (!expanded.count(g.title))
                continue;
            for (int j = 0; j < static_cast<int>(g.items.size()); ++j) {
                auto &a = g.items[j];
                rows.push_back({i, j, -1});
                if (expanded.count(a.key)) {
                    if (!a.manufacturer.empty())
                        rows.push_back({i, j, 0});
                    if (!a.driver.empty())
                        rows.push_back({i, j, 1});
                    if (!a.instance.empty())
                        rows.push_back({i, j, 2});
                }
            }
        }
    }

    void refresh() {
        provider.read(groups,net_name,net_ip,net_rx,net_tx);
        rebuild();
        if (grid) {
            gdi_engine::grid_set_rows(grid, static_cast<int>(rows.size()));
            InvalidateRect(window, nullptr, FALSE);
        }
    }

    template <gdi_engine::Glyph G> static void glyph(HDC dc, RECT r, COLORREF ink, COLORREF paper) noexcept {
        gdi_engine::draw(dc, (r.left + r.right) / 2, (r.top + r.bottom) / 2, r.right - r.left, G, ink, paper);
    }

    template <gdi_engine::PredatorGlyph G>
    static void pred_glyph(HDC dc, RECT r, COLORREF ink, COLORREF paper) noexcept {
        gdi_engine::draw_predator(dc, (r.left + r.right) / 2, (r.top + r.bottom) / 2, r.right - r.left, G,
                                  ink, paper);
    }

    static gdi_engine::GridCellVisual visual(void *p, int row, int col) noexcept {
        gdi_engine::GridCellVisual v{};
        auto &s = *static_cast<Panel *>(p);
        if (col || row < 0 || row >= static_cast<int>(s.rows.size()))
            return v;
        auto r = s.rows[row];
        if (r.detail >= 0)
            return v;
        switch (r.group) {
        case 0:
            v.painter = glyph<gdi_engine::Glyph::Terminal>;
            break;
        case 1:
            v.painter = glyph<gdi_engine::Glyph::Usb>;
            break;
        case 2:
            v.painter = glyph<gdi_engine::Glyph::Bluetooth>;
            break;
        case 3:
            v.painter = glyph<gdi_engine::Glyph::Monitor>;
            break;
        case 4:
            v.painter = glyph<gdi_engine::Glyph::Activity>;
            break;
        case 5:
            v.painter = glyph<gdi_engine::Glyph::Ethernet>;
            break;
        case 6:
            v.painter = glyph<gdi_engine::Glyph::Drive>;
            break;
        case 7:
            v.painter = glyph<gdi_engine::Glyph::Usb>;
            break;
        }
        if (r.item >= 0) {
            const auto &item = s.groups[r.group].items[r.item];
            if (r.group == 1) {
                if (item.title.find(L"Mouse") != std::wstring::npos ||
                    item.title.find(L"mouse") != std::wstring::npos)
                    v.painter = glyph<gdi_engine::Glyph::Mouse>;
                else if (item.title.find(L"Keyboard") != std::wstring::npos)
                    v.painter = pred_glyph<gdi_engine::PredatorGlyph::RgbDeviceKeyboard>;
            } else if (r.group == 4 && item.detail == L"Entrada de audio")
                v.painter = pred_glyph<gdi_engine::PredatorGlyph::OsdMicActive>;
            else if (r.group == 5 && (item.title.find(L"Wi-Fi") != std::wstring::npos ||
                                      item.title.find(L"Wireless") != std::wstring::npos))
                v.painter = glyph<gdi_engine::Glyph::Wifi>;
        }
        return v;
    }

    static void text(void *p, int row, int col, wchar_t *buf, int capacity) noexcept {
        auto &s = *static_cast<Panel *>(p);
        if (row < 0 || row >= static_cast<int>(s.rows.size()) || capacity <= 0)
            return;
        try {
            auto r = s.rows[row];
            auto &g = s.groups[r.group];
            std::wstring v;
            if (r.item < 0)
                v = col ? std::to_wstring(g.items.size()) : g.title;
            else {
                auto &a = g.items[r.item];
                if (r.detail < 0)
                    v = col ? a.detail : a.title;
                else if (r.detail == 0)
                    v = col ? a.manufacturer : L"Fabricante";
                else if (r.detail == 1)
                    v = col ? a.driver : L"Controlador";
                else
                    v = col ? a.instance : L"ID de instancia";
            }
            wcsncpy_s(buf, capacity, v.c_str(), _TRUNCATE);
        } catch (...) {
            buf[0] = 0;
        }
    }

    static gdi_engine::GridTreeNode tree(void *p, int row) noexcept {
        auto &s = *static_cast<Panel *>(p);
        if (row < 0 || row >= static_cast<int>(s.rows.size()))
            return {};
        auto r = s.rows[row];
        auto &g = s.groups[r.group];
        if (r.item < 0)
            return {0, true, s.expanded.count(g.title) != 0};
        auto &a = g.items[r.item];
        return r.detail >= 0 ? gdi_engine::GridTreeNode{2, false, false}
                             : gdi_engine::GridTreeNode{
                                   1, !a.manufacturer.empty() || !a.driver.empty() || !a.instance.empty(),
                                   s.expanded.count(a.key) != 0};
    }

    static int toggle(void *p, int row) noexcept {
        auto &s = *static_cast<Panel *>(p);
        try {
            if (row < 0 || row >= static_cast<int>(s.rows.size()))
                return -1;
            auto r = s.rows[row];
            auto &g = s.groups[r.group];
            if (r.detail >= 0)
                return -1;
            std::wstring key = r.item < 0 ? g.title : g.items[r.item].key;
            if (!s.expanded.erase(key))
                s.expanded.insert(key);
            s.rebuild();
            return static_cast<int>(s.rows.size());
        } catch (...) {
            return -1;
        }
    }

    const Item *selected() const {
        int n = gdi_engine::grid_selection(grid);
        if (n < 0 || n >= static_cast<int>(rows.size()))
            return nullptr;
        auto r = rows[n];
        return r.item < 0 ? nullptr : &groups[r.group].items[r.item];
    }

    static bool init(HWND h, RECT r, unsigned dpi, void *p) noexcept {
        auto &s = *static_cast<Panel *>(p);
        try {
            s.window = h;
            s.provider.start(h);
            auto px = [dpi](int n) { return gdi_engine::scale(n, dpi); };
            s.refresh();
            gdi_engine::GridColumn cols[] = {{L"Dispositivo", 270}, {L"Estado / detalle", 190}};
            s.grid = gdi_engine::create_grid(h, 1, cols, 2, static_cast<int>(s.rows.size()), text, &s);
            if (!s.grid)
                return false;
            gdi_engine::GridStyle style;
            style.row_height = 26;
            style.stretch_last = true;
            gdi_engine::grid_set_style(s.grid, style);
            gdi_engine::grid_set_tree(s.grid, tree, toggle);
            gdi_engine::grid_set_visual(s.grid, visual);
            gdi_engine::place(s.grid, r.left, r.top + px(24), r.right - r.left, r.bottom - r.top - px(78));
            SendMessageW(s.grid, WM_SETFONT, reinterpret_cast<WPARAM>(s.font), TRUE);
            return true;
        } catch (...) {
            return false;
        }
    }

    static void destroy(HWND, void *p) noexcept {
        auto &s = *static_cast<Panel *>(p);
        s.provider.stop();
    }

    static void paint(HDC dc, RECT r, unsigned dpi, const gdi_engine::Theme &t, void *p) noexcept {
        auto &s = *static_cast<Panel *>(p);
        auto px = [dpi](int n) { return gdi_engine::scale(n, dpi); };
        gdi_engine::DrawContext c(dc, dpi, t);
        c.text({r.left, r.top, r.right, r.top + px(22)}, L"Dispositivos conectados", s.font, t.text,
               DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        try {
            const int y = r.bottom - px(48), mid = (r.left + r.right) / 2;
            dark_ui::rounded(dc, {r.left, y, r.right, r.bottom}, px(6), t.surface, t.border);
            gdi_engine::draw(dc, r.left + px(15), y + px(12), px(16),
                             s.net_name == L"Wi-Fi" ? gdi_engine::Glyph::Wifi : gdi_engine::Glyph::Ethernet,
                             t.text, t.surface);
            c.text({r.left + px(28), y, mid, y + px(24)}, s.net_name.c_str(), s.font, t.text,
                   DT_LEFT | DT_VCENTER | DT_SINGLELINE);
            auto ip = L"IP: " + s.net_ip;
            c.text({mid, y, r.right - px(8), y + px(24)}, ip.c_str(), s.font, t.text,
                   DT_RIGHT | DT_VCENTER | DT_SINGLELINE);
            auto rx = L"↓ Recepción: " + s.net_rx, tx = L"↑ Transmisión: " + s.net_tx;
            c.text({r.left + px(8), y + px(24), mid, y + px(48)}, rx.c_str(), s.font, t.text,
                   DT_LEFT | DT_VCENTER | DT_SINGLELINE);
            c.text({mid, y + px(24), r.right - px(8), y + px(48)}, tx.c_str(), s.font, t.text,
                   DT_RIGHT | DT_VCENTER | DT_SINGLELINE);
        } catch (...) {}
    }

    static bool message(HWND, UINT m, WPARAM, LPARAM, LRESULT &out, void *p) noexcept {
        auto &s = *static_cast<Panel *>(p);
        try {
            if (m == changed || m == WM_DEVICECHANGE || m == WM_DISPLAYCHANGE) {
                s.refresh();
                out = 0;
                return true;
            }
        } catch (...) {
            return false;
        }
        return false;
    }
};

template<class Provider> inline void show(HWND anchor, Provider &provider, HFONT font) {
    Panel<Provider> p(provider, font);
    gdi_engine::PopupPanelConfig cfg;
    cfg.title = L"Dispositivos conectados";
    cfg.width = 480;
    cfg.height = 350;
    cfg.prefer_above = true;
    cfg.context = &p;
    cfg.initialize = Panel<Provider>::init;
    cfg.destroy = Panel<Provider>::destroy;
    cfg.paint = Panel<Provider>::paint;
    cfg.message = Panel<Provider>::message;
    gdi_engine::show_popup_panel(anchor, cfg);
}
}
