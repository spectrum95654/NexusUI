#pragma once
#include "dark_ui.hpp"
#include <GDICurve.hpp>
namespace nexus::ui {
// Las cadenas prestadas se consumen de forma síncrona durante WM_DRAWITEM.
inline void hardware_card(const DRAWITEMSTRUCT &d, unsigned dpi, HFONT font,
                          const gdi_engine::HardwareSummaryData &data) {
    gdi_engine::paint_owner_item(d, [&](const DRAWITEMSTRUCT &item) {
        gdi_engine::paint_hardware_summary(item.hDC,item.rcItem,dpi,
            gdi_engine::control_theme_for_window(item.hwndItem),font,data);
    });
}
inline void profile_tile(const DRAWITEMSTRUCT& d,int index,bool active) {
    gdi_engine::paint_owner_item(d,[&](const DRAWITEMSTRUCT &item) {
        gdi_engine::draw_profile_tile(item,index,active);
    });
}
inline void keyboard_preview(const DRAWITEMSTRUCT &d,const std::array<COLORREF,4>& colors,int zone=-1) {
    gdi_engine::paint_owner_item(d,[&](const DRAWITEMSTRUCT &item) {
        gdi_engine::draw_rgb_preview(item.hDC,item.rcItem,colors,zone);
    });
}
inline HWND thermal_editor(HWND parent,int id,HFONT font,const gdi_engine::ThermalCurve &cpu,
                           const gdi_engine::ThermalCurve &gpu) {
    if(!cpu.valid() || !gpu.valid()) return nullptr;
    auto graph=gdi_engine::create_curve_editor(parent,id,cpu,gpu);
    if(graph) SendMessageW(graph,WM_SETFONT,reinterpret_cast<WPARAM>(font),TRUE);
    return graph;
}
}
