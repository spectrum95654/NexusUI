#pragma once
#include "dark_ui.hpp"
namespace nexus::ui {
struct ControlsView {
    static constexpr int gap = 6;
    static constexpr int card_top = 100 + gap, slider_y = card_top + 10 + 32 + gap + 3,
                         combo_y = slider_y + 29 + gap, combo2_y = combo_y + 30 + gap,
                         card_bottom = combo2_y + 30 + gap, perf_top = card_bottom + gap, perf_y = perf_top,
                         metrics_y = perf_y + 30 + gap, metrics2_y = metrics_y + 42 + gap,
                         temps_y = metrics2_y + 52 + gap;


    static void paint(HWND h,HDC dc,int dpi,HFONT font,bool expanded,int height,bool full=true,bool temperatures=true) {
                    auto p = [&](int n) { return MulDiv(n,dpi,96); };
                    auto theme = gdi_engine::theme_for_window(h);
                    auto rect = [&](int a, int b, int c, int d) { return RECT{p(a), p(b), p(c), p(d)}; };
                    for (RECT r : {rect(16, 0, 602, 100), rect(16, card_top, 305, card_bottom),
                                   rect(313, card_top, 602, card_bottom)})
                        gdi_engine::DrawContext(dc, dpi, theme).panel(r, 8);
                    auto glyph = [&](int x, int y, gdi_engine::Glyph g, COLORREF color = CLR_INVALID) {
                        gdi_engine::draw(dc, p(x), p(y), p(16), g, color == CLR_INVALID ? theme.text : color,
                                         theme.surface);
                    };
                    auto pred = [&](int x, int y, dark_ui::PG g, COLORREF color = CLR_INVALID) {
                        gdi_engine::draw_predator(dc, p(x), p(y), p(16), g,
                                                  color == CLR_INVALID ? theme.text : color, theme.surface);
                    };
                    const auto green = gdi_engine::battery_status_ink(dark_ui::dark_mode);
                    pred(48, 31, dark_ui::PG::ExtraBatteryLevel, green);
                    pred(34, 82, dark_ui::PG::ActionBattery, theme.muted);
                    pred(37, card_top + 18, dark_ui::PG::ModuleLighting);
                    pred(37, slider_y + 13, dark_ui::PG::ModuleLighting, theme.muted);
                    pred(282, slider_y + 13, dark_ui::PG::ModuleLighting);
                    gdi_engine::draw_ui_glyph(dc, p(335), p(card_top + 18), p(16), gdi_engine::Glyph::Volume,
                                              theme.text, theme.surface);
                    glyph(37, combo_y + 15, gdi_engine::Glyph::System);
                    if(full) glyph(335, combo_y + 15, gdi_engine::Glyph::System);
                    if(full) pred(335, combo2_y + 15, dark_ui::PG::OsdMicActive);
                    if (expanded) {
                        const int row_metrics_y=ControlsView::metrics_y-30;
                        const int row_metrics2_y=ControlsView::metrics2_y-30;
                        const int row_temps_y=ControlsView::temps_y-30;
                        gdi_engine::DrawContext(dc, dpi, theme)
                            .panel(rect(16, row_metrics_y - gap, 602, height - 48), 8);
                        pred(38, row_metrics_y + 10, dark_ui::PG::PowerCpu);
                        pred(324, row_metrics_y + 10, dark_ui::PG::PowerGpu);
                        glyph(38, row_metrics2_y + 10, gdi_engine::Glyph::Memory);
                        glyph(324, row_metrics2_y + 10, gdi_engine::Glyph::Memory);
                        auto text = [&](const wchar_t *str, RECT r) {
                            gdi_engine::DrawContext(dc, dpi, theme)
                                .text(r, str, font, theme.text,
                                      DT_LEFT | DT_SINGLELINE | DT_VCENTER | DT_NOPREFIX);
                        };
                        text(L"CPU", rect(53, row_metrics_y, 150, row_metrics_y + 22));
                        text(L"GPU", rect(339, row_metrics_y, 438, row_metrics_y + 22));
                        text(L"RAM", rect(53, row_metrics2_y, 150, row_metrics2_y + 22));
                        text(L"VRAM", rect(339, row_metrics2_y, 438, row_metrics2_y + 22));
                        if(temperatures) {
                        gdi_engine::fill(dc, rect(29, row_temps_y - gap - 1, 588, row_temps_y - gap), theme.border);
                        glyph(39, row_temps_y + 12, gdi_engine::Glyph::Temperature,
                              gdi_engine::thermal_icon_palette.cpu);
                        glyph(230, row_temps_y + 12, gdi_engine::Glyph::Temperature,
                              gdi_engine::thermal_icon_palette.gpu);
                        glyph(419, row_temps_y + 12, gdi_engine::Glyph::Temperature,
                              gdi_engine::thermal_icon_palette.system);
                        }
                    }

    }
};
}
