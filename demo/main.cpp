// Demo de NexusUI: seis páginas con datos simulados, sin hardware.
#include "nexus/ui/models.hpp"
#include "nexus/ui/cards.hpp"
#include "nexus/ui/page_shell.hpp"
#include "nexus/ui/energy_panel.hpp"
#include <algorithm>
#include <string>
#include <vector>

namespace {
using nexus::ui::Snapshot;
using Values=std::array<unsigned,26>;
inline constexpr Values reference{5, 5,  5, 5,   100, 100, 100, 100, 33, 33, 50, 50, 100,
                                  0, 10, 0, 100, 100, 100, 100, 2,   2,  5,  5,  5,  5};
inline constexpr std::array<Values, 7> presets{
    {reference,
     {5, 5, 5, 5, 60, 40, 50, 30, 100, 100, 100, 100, 10, 0, 10, 0, 100, 25, 100, 25, 0, 0, 4, 4, 4, 4},
     {0, 0, 0, 0, 80, 60, 70, 50, 80, 90, 90, 100, 10, 0, 10, 0, 100, 75, 100, 50, 0, 0, 4, 4, 4, 4},
     {5, 5, 5, 5, 100, 85, 90, 75, 50, 60, 60, 70, 25, 0, 10, 0, 100, 100, 100, 100, 3, 3, 4, 4, 5, 5},
     {5, 5, 5, 5, 100, 100, 100, 100, 33, 33, 50, 50, 32, 0, 10, 0, 100, 100, 100, 100, 4, 3, 5, 5, 5, 5},
     {5, 5, 5, 5, 100, 100, 100, 100, 15, 10, 25, 20, 100, 25, 32, 10, 100, 100, 100, 100, 2, 4, 5, 5, 2, 2},
     {5, 5, 5, 5, 100, 100, 100, 100, 0, 0, 0, 0, 100, 100, 100, 100, 100, 100, 100, 100, 2, 2, 2, 2, 2, 2}}};
inline constexpr const wchar_t *names[] = {L"Predeterminado de Windows",
                                           L"Powerbank",
                                           L"Ahorro máximo",
                                           L"Eficiencia",
                                           L"Equilibrado",
                                           L"Rendimiento",
                                           L"Máximo rendimiento",
                                           L"Personalizado 1",
                                           L"Personalizado 2"};



class Simulated final : public nexus::ui::DataProvider {
    Snapshot s{20, 48, 10, 44, 900, 41, 30, 30, 76, 60, 80, true, true, true, 1};
    int tick = 0;

public:
    Snapshot read() override {
        const int wave = ++tick % 20;
        s.cpu_load = 20 + wave;
        s.gpu_load = 10 + wave;
        s.cpu_temp = 48 + wave / 2;
        s.gpu_temp = 44 + wave / 2;
        return s;
    }
    void set_brightness(int v) override { s.brightness = std::clamp(v, 0, 100); }
    void set_power_limit(int v) override { s.power_limit_w = std::clamp(v, 35, 140); }
    void set_fans(int v) override { s.cpu_fan = s.gpu_fan = std::clamp(v, 0, 100); }
    void set_touchpad(bool v) override { s.touchpad = v; }
    void set_lighting(bool v) override { s.lighting = v; }
    void set_profile(int v) override { s.profile = v; }
};

enum Id { brightness_id = 100, touchpad_id, power_id, fans_id, lighting_id, profile_id };
const std::vector<std::wstring> profile_names = {L"Eco",L"Silencioso", L"Equilibrado", L"Rendimiento",L"Turbo"};

std::wstring describe(const Snapshot &s, int page) {
    auto n = [](int v) { return std::to_wstring(v); };
    switch (page) {
    case 0: return L"Brillo: " + n(s.brightness) + L" %";
    case 1: return L"Límite de potencia: " + n(s.power_limit_w) + L" W";
    case 2:
        return L"CPU " + n(s.cpu_load) + L" %  " + n(s.cpu_temp) + L" °C\nGPU " + n(s.gpu_load) + L" %  " +
               n(s.gpu_temp) + L" °C\nVRAM " + n(s.vram_used_mb) + L" MB\nMemoria " + n(s.memory_percent) +
               L" %\nBatería " + n(s.battery_percent) + (s.on_ac ? L" % (CA)" : L" %");
    case 3: return L"Perfil activo: " + profile_names[static_cast<std::size_t>(s.profile)];
    case 4: return L"Ventilador CPU " + n(s.cpu_fan) + L" %\nVentilador GPU " + n(s.gpu_fan) + L" %";
    default: return s.lighting ? L"Iluminación encendida" : L"Iluminación apagada";
    }
}
}

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, LPWSTR, int) {
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    Simulated simulated;
    nexus::ui::DataProvider &data = simulated;
    nexus::ui::energy::Panel energy;
    auto current=reference;
    nexus::ui::energy::Panel::Settings saved{0,{reference,reference}};
    energy.source.presets=presets;
    std::copy_n(names,9,energy.source.names.begin());
    energy.source.load=[&]{return saved;};
    energy.source.read=[&](bool defaults){return defaults ? reference : current;};
    energy.source.live=[&]{return current;};
    energy.source.apply=[&](const auto &v,const auto &cfg){current=v;saved=cfg;};
    nexus::ui::PageShell shell;
    shell.icons={6,4,2,3,1,0};
    shell.dashboard={0,brightness_id,300,301,touchpad_id};
    shell.battery=[] { return std::wstring(L"76 % · Corriente alterna · Simulación"); };
    shell.entered=[&](int page){energy.show(page==1);};
    HWND graph{};
    int volume=55;
    shell.text = [&](int page) {
        auto snapshot=data.read();
        if(page==4 && graph) {
            gdi_engine::ThermalCurve cpu,gpu;
            if(gdi_engine::get_curve_editor(graph,cpu,gpu)) {
                snapshot.cpu_fan=cpu.interpolate(snapshot.cpu_temp);
                snapshot.gpu_fan=gpu.interpolate(snapshot.gpu_temp);
            }
        }
        if(page==0) return describe(snapshot,page)+L"    ·    Volumen: "+std::to_wstring(volume)+L" %";
        return describe(snapshot,page);
    };
    bool expanded=true;
    shell.paint=[&](int id,const DRAWITEMSTRUCT &d) {
        const auto s=data.read();
        if(id>=200 && id<205) nexus::ui::profile_tile(d,id-200,s.profile==id-200);
        if(id==210) {
            gdi_engine::HardwareSummaryData info{};
            info.model=L"Equipo de demostración · Datos simulados";
            info.cpu=L"Intel Core Ultra 9 275HX";
            info.topology=L"24 núcleos · 8 de rendimiento y 16 de eficiencia";
            info.cores=24; info.performance_cores=8; info.efficiency_cores=16;
            info.cache=L"36 MB"; info.frequency=L"3,2 GHz"; info.expanded=expanded;
            using gdi_engine::Glyph;
            info.cells={{{Glyph::Memory,L"Memoria RAM",L"32 GB"},{Glyph::Monitor,L"Pantalla",L"2560 × 1600"},
                         {Glyph::Report,L"BIOS",L"Simulada"},{Glyph::System,L"Sistema operativo",L"Windows 11"},
                         {Glyph::Graphics,L"Gráficos 1",L"GPU integrada"},{Glyph::Graphics,L"Gráficos 2",L"GPU dedicada"}}};
            nexus::ui::hardware_card(d,GetDpiForWindow(shell.handle()),shell.font(),info);
        }
        if(id==211) {
            std::array<COLORREF,4> rgb{RGB(185,40,91),RGB(105,81,203),RGB(35,140,174),RGB(57,183,109)};
            if(!s.lighting) rgb.fill(RGB(8,8,8));
            nexus::ui::keyboard_preview(d,rgb);
        }
    };
    shell.changed = [&](int id, int value) {
        if(id==300) volume=value;
        if(id>=200 && id<205) data.set_profile(id-200);
        if(id==210) expanded=!expanded;
        if(id==213 && graph) {
            gdi_engine::ThermalCurve cpu,gpu;
            if(gdi_engine::get_curve_editor(graph,cpu,gpu))
                gdi_engine::set_curve_editor(graph,cpu,gpu,value!=0);
        }
        switch (id) {
        case brightness_id: data.set_brightness(value); break;
        case touchpad_id: data.set_touchpad(value != 0); break;
        case power_id: data.set_power_limit(value); break;
        case fans_id: data.set_fans(value); break;
        case lighting_id: data.set_lighting(value != 0); break;
        case profile_id: if (value < 3) data.set_profile(value); break;
        }
    };
    shell.controls_top=[](int p){return p==4?380:265;};
    if (!shell.open(instance, L"NexusUI Demo (simulada)",
                    {L"Controles", L"Energía CPU", L"Sistema", L"Perfiles", L"Refrigeración", L"Iluminación"}))
        return 1;
    if (!shell.add_slider(0,300,0,100,55) ||
        !shell.add_dropdown(0,301,{L"Solo pantalla del PC",L"Duplicar",L"Extender",L"Solo segunda pantalla"},0) ||
        !shell.add_slider(0, brightness_id, 0, 100, 60) || !shell.add_toggle(0, touchpad_id, L"Touchpad", true) ||
        !shell.card(2,210,L"Equipo",22,244,586,225) ||
        !shell.card(5,211,L"Teclado",22,148,586,104) ||
        !shell.add_toggle(4,213,L"Editar curva de GPU",false) || !shell.add_toggle(5, lighting_id, L"Iluminación", true))
        return 1;
    for(int i=0;i<5;++i)
        if(!shell.card(3,200+i,profile_names[i].c_str(),22+i*118,163,114,94)) return 2;
    gdi_engine::ThermalCurve curve;
    curve.count=7;
    curve.points={{{30,40},{40,45},{50,55},{60,70},{70,85},{80,100},{100,100}}};
    graph=nexus::ui::thermal_editor(shell.handle(),212,shell.font(),curve,curve);
    if(!graph || !shell.attach(4,212,graph)) return 2;
    auto px=[&](int n){return MulDiv(n,GetDpiForWindow(shell.handle()),96);};
    MoveWindow(graph,px(22),px(142),px(586),px(218),TRUE);
    try {
        energy.create(shell.handle(),shell.font(),GetDpiForWindow(shell.handle()),100);
        shell.embed(1,energy.panel);
    } catch (...) { return 2; }
    shell.show();
    MSG message{};
    while (shell.is_open() && GetMessageW(&message, nullptr, 0, 0) > 0) {
        if (!shell.translate(message)) {
            TranslateMessage(&message);
            DispatchMessageW(&message);
        }
    }
    return 0;
}
