#pragma once
#include "dark_ui.hpp"
namespace nexus::ui {
inline constexpr int wifi_id=1101, bt_id=1102, touch_id=1103, mic_id=1104, brightness_id=1105,
 power_id=1106, project_id=1107, hz_id=1108, volume_id=1109, mute_id=1110,
 output_id=1111, input_id=1112, performance_id=1113, drr_id=1114, devices_id=1115,
 audio_advanced_id=1116, taskbar_id=1117, night_id=1118, energy_id=1119;
// Extracted from the stable PredatorNative Controls panel.
template<class View> void place_performance_buttons(View& v) {
    const int y=v.height()-42;
    gdi_engine::place(v.performance,v.px(16),v.px(y),v.px(290),v.px(30));
    gdi_engine::place(v.devices,v.px(312),v.px(y),v.px(290),v.px(30));
}
template<class View> void build_controls(View& v) {
        // Approved design: one battery surface with eight icon-only buttons,
        // two compact display/audio columns, expandable two-by-two performance.
        v.battery = v.label(L"—", 83, 9, 121, 30);
        SendMessageW(v.battery, WM_SETFONT, reinterpret_cast<WPARAM>(v.values), TRUE);
        v.battery_flow = v.label(L"—", 83, 39, 121, 20);
        v.bar = v.progress(1120, 28, 60, 562, 6, true);
        v.battery_detail = v.label(L"—", 44, 72, 290, 20);
        v.battery_rate = v.label(L"—", 347, 72, 85, 20, SS_RIGHT);
        v.battery_time = v.label(L"—", 440, 72, 150, 20, SS_RIGHT);
        v.wifi = v.button(L"Wi-Fi", wifi_id, 210, 10, 42, gdi_engine::Glyph::Wifi, nullptr, 42, true);
        v.bt = v.button(L"Bluetooth", bt_id, 258, 10, 42, gdi_engine::Glyph::Bluetooth, nullptr, 42, true);
        v.touchpad = v.button(L"Touchpad", touch_id, 306, 10, 42, gdi_engine::Glyph::Count,
                          gdi_engine::predator_action_icon<dark_ui::PG::OsdTouchpadEnabled>, 42, true);
        v.mic = v.button(L"Micrófono", mic_id, 354, 10, 42, gdi_engine::Glyph::Count,
                     gdi_engine::predator_action_icon<dark_ui::PG::OsdMicActive>, 42, true);
        v.taskbar = v.button(L"Ocultar automáticamente la barra de tareas", taskbar_id, 402, 10, 42,
                         gdi_engine::Glyph::Taskbar, nullptr, 42, true);
        EnableWindow(v.taskbar, FALSE);
        v.night =
            v.button(L"Luz nocturna", night_id, 450, 10, 42, gdi_engine::Glyph::NightLight, nullptr, 42, true);
        EnableWindow(v.night, FALSE);
        v.energy =
            v.button(L"Ahorro de energía", energy_id, 498, 10, 42, gdi_engine::Glyph::Leaf, nullptr, 42, true);
        EnableWindow(v.energy, FALSE);
        v.power = v.button(L"Alimentación", power_id, 546, 10, 42, gdi_engine::Glyph::Power, nullptr, 42, true);
        v.label(L"Pantalla", 53, v.card_top + 8, 155);
        v.bright_value = v.label(L"—", 244, v.card_top + 8, 49, 20, SS_RIGHT);
        v.bright = v.add(gdi_engine::NativeHostKind::Slider, L"", TBS_NOTICKS | WS_TABSTOP, 57, v.slider_y, 220, 26,
                     brightness_id);
        v.label(L"Audio", 349, v.card_top + 8, 155);
        v.volume_value = v.label(L"—", 506, v.card_top + 8, 49, 20, SS_RIGHT);
        v.audio_advanced =
            v.button(L"Audio avanzado", audio_advanced_id, 558, v.card_top + 10, 32, gdi_engine::Glyph::Count,
                   gdi_engine::predator_action_icon<dark_ui::PG::ActionGear>, 32, true);
        v.audio_format = v.label(L"—", 326, v.card_top + 28, 228, 18, SS_CENTER);
        v.mute = v.button(L"Silenciar audio", mute_id, 326, v.slider_y - 3, 32, gdi_engine::Glyph::Volume, nullptr,
                      32, true);
        v.volume = v.add(gdi_engine::NativeHostKind::Slider, L"", TBS_NOTICKS | WS_TABSTOP, 370, v.slider_y, 220,
                     26, volume_id);
        // Ambos están sobre una tarjeta: sin rectángulo del color del fondo general.
        for (HWND s : {v.bright, v.volume})
            gdi_engine::set_slider_style(s, {true, true});
        v.projection = v.combo(project_id, 53, v.combo_y, 240);
        for (auto x : {L"Solo pantalla del PC", L"Duplicar", L"Extender", L"Solo segunda pantalla"})
            v.append(v.projection, x);
        v.output = v.combo(output_id, 349, v.combo_y, 241);
        v.frequency = v.combo(hz_id, 53, v.combo2_y, 240);
        v.append(v.frequency, L"Consultar frecuencias");
        v.select(v.frequency, 0);
        v.frequency_loading = v.button(L"Consultando…", drr_id, 53, v.combo2_y, 240);
        ShowWindow(v.frequency_loading, SW_HIDE);
        v.input = v.combo(input_id, 349, v.combo2_y, 241);
        v.performance = v.button(L"Rendimiento", performance_id, 16, v.perf_y, 290, gdi_engine::Glyph::Activity);
        v.devices = v.button(L"Dispositivos conectados", devices_id, 312, v.perf_y, 290, gdi_engine::Glyph::Usb);
        const int mx[] = {29, 315, 29, 315}, my[] = {v.metrics_y-30, v.metrics_y-30, v.metrics2_y-30, v.metrics2_y-30};
        for (int i = 0; i < 4; ++i) {
            v.metric_values[i] = v.label(L"—", mx[i] + 123, my[i], 150, 22, SS_RIGHT);
            v.metric_bars[i] = v.progress(1130 + i, mx[i], my[i] + 25, 273, 6);
            ShowWindow(v.metric_values[i], SW_HIDE);
            ShowWindow(v.metric_bars[i], SW_HIDE);
        }
        for (int i = 0; i < 3; ++i) {
            v.temperatures[i] = v.label(L"—", i == 0 ? 50 : i == 1 ? 241 : 430, v.temps_y-30, 155, 24);
            ShowWindow(v.temperatures[i], SW_HIDE);
        }
}
}
