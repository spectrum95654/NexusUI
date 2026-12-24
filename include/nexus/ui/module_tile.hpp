#pragma once
#include "dark_ui.hpp"
namespace nexus::ui {
inline void draw_module_tile(const DRAWITEMSTRUCT& d,int icon,bool selected) {
    gdi_engine::paint_owner_item(d,[&](const DRAWITEMSTRUCT &item){
        gdi_engine::draw_module_tile(item,icon,selected);
    });
}
}
