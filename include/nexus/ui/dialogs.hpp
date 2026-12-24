#pragma once
#include <GDIDialog.hpp>
#include <string>

// Diálogos compartidos. Requiere el módulo "dialog" de GDIEngine.
namespace nexus::ui {
inline bool confirm(const std::wstring &title, const std::wstring &message) noexcept {
    gdi_engine::DialogConfig c;
    c.title = title.c_str();
    c.message = message.c_str();
    c.kind = gdi_engine::DialogKind::Confirmation;
    return gdi_engine::show_standalone_dialog(c) == gdi_engine::DialogResult::Accepted;
}

inline void notify(const std::wstring &title, const std::wstring &message, bool error = false) noexcept {
    gdi_engine::DialogConfig c;
    c.title = title.c_str();
    c.message = message.c_str();
    c.kind = error ? gdi_engine::DialogKind::Error : gdi_engine::DialogKind::Information;
    gdi_engine::show_standalone_dialog(c);
}
}
