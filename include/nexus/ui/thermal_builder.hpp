#pragma once
#include "dark_ui.hpp"
namespace nexus::ui {
namespace thermal_choices {
inline constexpr std::array<unsigned,16> intervals{1,2,5,10,15,30,60,120,180,240,300,360,420,480,540,600};
inline constexpr std::array<unsigned,4> quantizers{1,2,5,10};
}
template<class View> void build_thermal(View&view) {
        view.profile_label = view.add(L"STATIC", L"", SS_ENDELLIPSIS, 16, 0, 98, 28);
        SendMessageW(view.profile_label, WM_SETFONT, reinterpret_cast<WPARAM>(view.heading), TRUE);
        view.add(L"STATIC", L"CPU AUTO", 0, 118, 0, 70, 28);
        view.cpu_auto = view.add(L"BUTTON", L"CPU AUTO", BS_OWNERDRAW | WS_TABSTOP, 190, 4, 40, 20, view.cpu_auto_id);
        view.add(L"STATIC", L"GPU AUTO", 0, 234, 0, 70, 28);
        view.gpu_auto = view.add(L"BUTTON", L"GPU AUTO", BS_OWNERDRAW | WS_TABSTOP, 306, 4, 40, 20, view.gpu_auto_id);
        view.edit_label = view.add(L"STATIC", L"Editar", 0, 376, 0, 30, 28);
        view.channel_cpu = view.add(L"BUTTON", L"CPU", BS_OWNERDRAW | WS_TABSTOP, 418, 0, 32, 28, view.channel_id);
        view.channel_gpu = view.add(L"BUTTON", L"GPU", BS_OWNERDRAW | WS_TABSTOP, 456, 0, 32, 28, view.gpu_channel_id);
        view.view_curve = view.add(L"BUTTON", L"Curvas", BS_OWNERDRAW | WS_TABSTOP, 494, 0, 32, 28, view.view_curve_id);
        view.view_history =
            view.add(L"BUTTON", L"Historial", BS_OWNERDRAW | WS_TABSTOP, 532, 0, 32, 28, view.view_history_id);
        view.gear = view.add(L"BUTTON", L"Ajustes térmicos", BS_OWNERDRAW | WS_TABSTOP, 570, 0, 32, 28, view.gear_id);
        auto opt = [&](const wchar_t *cls, const wchar_t *text, DWORD style, int x, int y, int w, int h,
                       int id = 0) {
            auto c = view.add(cls, text, style, x, y, w, h, id);
            view.options.push_back(c);
            return c;
        };
        const int profile_w = view.text_width(L"Perfil térmico"), profile_x = 16 + profile_w + 6;
        opt(L"STATIC", L"Perfil térmico", 0, 16, 34, profile_w, 30);
        view.slot = opt(L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_TABSTOP, profile_x, 34, 367 - profile_x - 6, 180,
                   view.slot_id);
        view.name =
            view.add(L"EDIT", L"", ES_AUTOHSCROLL | WS_TABSTOP, profile_x, 34, 367 - profile_x - 6, 30, view.name_id);
        SendMessageW(view.name, EM_SETLIMITTEXT, 32, 0);
        ShowWindow(view.name, SW_HIDE);
        SetWindowSubclass(view.slot, view.slot_proc, 1, reinterpret_cast<DWORD_PTR>(&view));
        SetWindowSubclass(view.name, view.rename_proc, 1, reinterpret_cast<DWORD_PTR>(&view));
        view.save = opt(L"BUTTON", L"Guardar", WS_TABSTOP, 367, 34, 114, 30, view.save_id);
        gdi_engine::set_action_presentation(view.save, dark_ui::action_presentation<dark_ui::PG::ActionSave>());
        view.toggle = opt(L"BUTTON", L"Iniciar", WS_TABSTOP, 487, 34, 115, 30, view.toggle_id);
        gdi_engine::ActionPresentation presentation;
        presentation.custom_glyph = gdi_engine::Glyph::Play;
        gdi_engine::set_action_presentation(view.toggle, presentation);
        auto param = [&](const wchar_t *t, int x, int w, int id, int list_height) {
            int label_width = view.text_width(t);
            opt(L"STATIC", t, 0, x, 70, label_width, 30);
            return opt(L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_TABSTOP, x + label_width + 6, 70,
                       w - label_width - 6, list_height, id);
        };
        view.minutes = param(L"Intervalo", 16, 191, view.interval_id, 240);
        for (auto v : thermal_choices::intervals)
            view.append(view.minutes, v < 60 ? std::to_wstring(v) + (v == 1 ? L" segundo" : L" segundos")
                                   : std::to_wstring(v / 60) + (v == 60 ? L" minuto" : L" minutos"));
        view.hysteresis = param(L"Histéresis", 213, 191, view.hyst_id, 160);
        for (unsigned v = 1; v <= 5; ++v)
            view.append(view.hysteresis, std::to_wstring(v) + L" °C");
        view.quant = param(L"Cuantización", 410, 192, view.quant_id, 150);
        for (auto v : thermal_choices::quantizers)
            view.append(view.quant, std::to_wstring(v) + L" %");

}
}
