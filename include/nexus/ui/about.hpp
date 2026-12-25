#pragma once
#include <GDIComposite.hpp>
namespace nexus::ui {
inline void show_about(HWND anchor,const gdi_engine::AboutConfig &config){gdi_engine::show_about_popup(anchor,config);}
}
