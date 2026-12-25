#pragma once
#include "dark_ui.hpp"
namespace nexus::ui {
namespace profile_layout {
inline constexpr int card_height=96,gap=6,card_y=25,select_y=127,tiles_y=150,cycle_y=216,checks_y=245,eco_y=275;
inline constexpr int profile_card=820,tile=821,cycle=826,eco_threshold_id=841;
inline constexpr const wchar_t* names[]={L"Eco",L"Silencioso",L"Equilibrado",L"Rendimiento",L"Turbo"};
}
template<class View> void build_profiles(View&v) {
        v.control(L"STATIC", L"Perfiles de rendimiento", 0, 16, 0, 586, 19, 0, true);
        v.current = v.control(L"BUTTON", L"Perfil actual", BS_OWNERDRAW, 16, profile_layout::card_y, 586,
                          profile_layout::card_height, profile_layout::profile_card);
        v.control(L"STATIC", L"Seleccionar perfil", 0, 16, profile_layout::select_y, 586, 17);
        for (unsigned i = 0; i < 5; ++i)
            v.tiles[i] = v.control(L"BUTTON", profile_layout::names[i], BS_OWNERDRAW | WS_TABSTOP,
                               16 + 118 * static_cast<int>(i), profile_layout::tiles_y, 114, 60, profile_layout::tile + static_cast<int>(i));
        v.control(L"STATIC", L"Ciclo de perfiles", 0, 40, profile_layout::cycle_y, 562, 23, 0, true);
        for (unsigned i = 0; i < 5; ++i)
            v.cycles[i] =
                v.control(L"BUTTON", profile_layout::names[i], BS_AUTOCHECKBOX | WS_TABSTOP,
                        16 + 118 * static_cast<int>(i), profile_layout::checks_y, 114, 24, profile_layout::cycle + static_cast<int>(i));
        v.control(L"STATIC", L"Eco automático (batería / USB-C PD)", 0, 16, profile_layout::eco_y + 4, 430, 22);
        v.eco_threshold = v.control(L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_TABSTOP | WS_VSCROLL, 476, profile_layout::eco_y, 126,
                                220, profile_layout::eco_threshold_id);
        for (unsigned i = 0; i <= 100; ++i) {
            auto label = i ? std::to_wstring(i) + L" %" : std::wstring(L"Desactivado");
            SendMessageW(v.eco_threshold, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(label.c_str()));
        }
}
}
