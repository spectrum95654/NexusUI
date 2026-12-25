#pragma once
#include "dark_ui.hpp"
namespace nexus::ui {
namespace cooling_layout {inline constexpr int mode_id=710,cpu_id=720,gpu_id=721,cpu_edit_id=722,gpu_edit_id=723,auto_id=724,range_id=726;}
inline gdi_engine::ActionPresentation cooling_mode_presentation(int i,int selected) {
    gdi_engine::ActionPresentation p;
    const gdi_engine::ActionIconPainter painters[]={
        gdi_engine::predator_action_icon<dark_ui::PG::CoolingAuto>,gdi_engine::predator_action_icon<dark_ui::PG::RgbLabelSpeed>,
        gdi_engine::predator_action_icon<dark_ui::PG::CoolingManual>,gdi_engine::predator_action_icon<dark_ui::PG::CoolingThermal>};
    p.painter=painters[i];p.layout.icon_size=20;p.layout.gap=6;p.layout.padding=4;p.selected=i==selected;return p;
}
template<class View> void build_cooling(View&v,HFONT values) {
        const wchar_t *mode_names[] = {L"Automático", L"Máximo", L"Personalizado", L"Térmico"};
        for (int i = 0; i < 4; ++i) {
            auto c = v.mode_buttons[i] =
                gdi_engine::create_action_button(v.panel, cooling_layout::mode_id + i, mode_names[i], v.mode_presentation(i));
            if (!c)
                throw std::runtime_error("Cooling mode");
            gdi_engine::place(c, v.px(16 + 137 * i), v.px(0), v.px(131), v.px(30));
            SendMessageW(c, WM_SETFONT, reinterpret_cast<WPARAM>(v.font), TRUE);
        }
        v.modes = v.mode_buttons[0];
        for (int i = 0; i < 2; ++i) {
            int x = 26 + 296 * i;
            v.rpm_labels[i] = v.add(L"STATIC", i ? L"GPU" : L"CPU", 0, x, v.rpm_top + 2, 55, 30);
            v.rpms[i] = v.add(L"STATIC", L"— RPM", SS_RIGHT, x + 63, v.rpm_top + 2, 205, 30);
            SendMessageW(v.rpms[i], WM_SETFONT, reinterpret_cast<WPARAM>(values), TRUE);
            v.sliders[i] =
                v.add(TRACKBAR_CLASSW, L"", TBS_NOTICKS | WS_TABSTOP, x, v.manual_top, 117, 24, cooling_layout::cpu_id + i);
            SendMessageW(v.sliders[i], TBM_SETRANGEMIN, FALSE, 0);
            SendMessageW(v.sliders[i], TBM_SETRANGEMAX, TRUE, 100);
            SendMessageW(v.sliders[i], TBM_SETPAGESIZE, 0, 1);
            v.edits[i] = v.add(L"EDIT", L"100", ES_NUMBER | ES_CENTER | WS_TABSTOP, x + 120, v.manual_top, 42, 24,
                           cooling_layout::cpu_edit_id + i);
            SendMessageW(v.edits[i], EM_SETLIMITTEXT, 3, 0);
            v.labels[i] = v.add(L"STATIC", L"%", 0, x + 165, v.manual_top, 15, 24);
            v.auto_labels[i] = v.add(L"STATIC", L"AUTO", 0, x + 185, v.manual_top, 43, 24);
            v.autos[i] = v.add(L"BUTTON", i ? L"GPU automático" : L"CPU automático", BS_OWNERDRAW | WS_TABSTOP,
                           x + 228, v.manual_top + 2, 40, 20, cooling_layout::auto_id + i);
        }
        v.range = v.add(L"BUTTON", L"Intervalo del historial y cierre", BS_OWNERDRAW | WS_TABSTOP, 566, 0, 36, 30,
                    cooling_layout::range_id);

}
}
