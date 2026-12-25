// Complete simulated composition. No NexusEngine dependency or hardware calls.
#include "providers.hpp"
#include <nexus/ui/advanced_audio.hpp>
#include <nexus/ui/devices_panel.hpp>
#include <nexus/ui/notebook.hpp>
#include <nexus/ui/controls_page.hpp>
#include <nexus/ui/system_page.hpp>
#include <nexus/ui/profiles_page.hpp>
#include <nexus/ui/cooling_page.hpp>
#include <nexus/ui/lighting_page.hpp>
#include <nexus/ui/energy_panel.hpp>
#include <commdlg.h>
#include <fstream>
#include <filesystem>
namespace {
using namespace nexus::ui;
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



struct Demo {
    ControlsPage controls;
    ProfilesPage profiles;
    CoolingPage cooling;
    LightingPage lighting;
    SystemPage system;
    energy::Panel energy;
    Notebook window;
    ControlsData state;
    Values current=reference;
    energy::Panel::Settings saved{0,{reference,reference}};
    unsigned tick=0;bool calibration_active=false;
    void file(bool save){
        wchar_t path[MAX_PATH]=L"NexusUI_Demo.txt";OPENFILENAMEW dialog{};dialog.lStructSize=sizeof(dialog);
        dialog.hwndOwner=window.handle();dialog.lpstrFilter=L"Configuración de demostración\0*.txt\0\0";
        dialog.lpstrFile=path;dialog.nMaxFile=MAX_PATH;dialog.lpstrDefExt=L"txt";
        dialog.Flags=OFN_NOCHANGEDIR|(save?OFN_OVERWRITEPROMPT:OFN_FILEMUSTEXIST);
        if(!(save?GetSaveFileNameW(&dialog):GetOpenFileNameW(&dialog)))return;
        if(save){std::ofstream out{std::filesystem::path(path)};if(!out)throw std::runtime_error("Export");
            out<<"NexusUIDemo 1\n"<<state.brightness<<' '<<state.volume<<' '<<profiles.selected_profile<<'\n';
            for(auto n:current)out<<n<<' ';out<<'\n';if(!out)throw std::runtime_error("Export");}
        else {std::ifstream in{std::filesystem::path(path)};std::string signature;unsigned version=0,brightness=0,volume=0,profile=0;
            Values next{};in>>signature>>version>>brightness>>volume>>profile;
            for(auto &n:next)in>>n;
            if(!in||signature!="NexusUIDemo"||version!=1||brightness>100||volume>100||profile>4)throw std::runtime_error("Import");
            for(unsigned i=0;i<26;++i)if(next[i]>(i>=22?5:i>=20?6:100))throw std::runtime_error("Import");
            state.brightness=brightness;state.volume=volume;profiles.selected_profile=profile;current=next;
            energy.show(false);if(window.current()==4)energy.show(true);}
    }
    void create(HINSTANCE instance){
        window.sections={{L"Controles",6},{L"Perfiles",3},{L"Refrigeración",1},{L"Iluminación",0},{L"Energía CPU",4},{L"Sistema",2}};
        window.about_emblem=[](HDC dc,RECT r,COLORREF ink,COLORREF paper) noexcept {
            gdi_engine::fill(dc,r,paper);
            gdi_engine::draw_predator(dc,(r.left+r.right)/2,(r.top+r.bottom)/2,
                (std::min)(r.right-r.left,r.bottom-r.top),
                gdi_engine::PredatorGlyph::ExtraEmblem,ink,paper);
        };
        if(!window.open(instance,L"NexusUI Demo · Simulación"))throw std::runtime_error("Window");
        state.battery=76;state.brightness=60;state.volume=55;state.projection=0;state.wifi=1;state.bluetooth=1;
        state.touchpad=1;state.microphone=1;state.taskbar=0;state.night=0;state.energy=0;
        state.flow=L"En reposo";state.power_source=L"USB-C PD";state.rate=L"0,0 W";state.remaining=L"—";
        state.audio_format=L"2 canales · 24 bits · 2304 kbps · 48 kHz";
        state.outputs={L"Altavoces (simulados)",L"Auriculares (simulados)"};state.output=0;
        state.inputs={L"Micrófono integrado (simulado)",L"Micrófono USB (simulado)"};state.input=0;
        controls.features.touchpad=true;controls.features.temperatures=true;
        controls.read=[this](bool expanded){if(expanded){unsigned wave=++tick%20;state.loads={static_cast<int>(20+wave),static_cast<int>(10+wave),30,25};
                for(unsigned i=0;i<4;++i)state.metrics[i]=std::to_wstring(state.loads[i])+L" %";
                state.temperatures={std::to_wstring(48+wave/2)+L" °C",std::to_wstring(44+wave/2)+L" °C",L"36 °C"};}return state;};
        controls.action=[this](int id,int value){switch(id){
            case wifi_id:state.wifi^=1;break;case bt_id:state.bluetooth^=1;break;case touch_id:state.touchpad^=1;break;
            case mic_id:state.microphone^=1;break;case taskbar_id:state.taskbar^=1;break;case night_id:state.night^=1;break;case energy_id:state.energy^=1;break;
            case brightness_id:state.brightness=value;break;case volume_id:state.volume=value;break;case mute_id:state.muted=!state.muted;break;
            case project_id:state.projection=value;break;case output_id:state.output=value;break;case input_id:state.input=value;break;
            case hz_id:state.frequencies={L"60 Hz",L"120 Hz",L"165 Hz",L"240 Hz"};state.refresh_rate=value<0?3:value;break;
            case power_id:MessageBoxW(window.handle(),value==1?L"Suspender · Simulación":value==2?L"Apagar · Simulación":L"Reiniciar · Simulación",L"Alimentación",MB_OK);break;}};
        controls.devices_action=[this]{simulated::DeviceProvider provider;nexus::ui::devices::show(controls.devices,provider,window.font());};
        controls.advanced_audio_action=[this]{nexus::ui::advanced_audio::show<simulated::AudioProvider>(controls.audio_advanced,window.font());};
        controls.create(window.handle(),window.font(),window.dpi());window.attach(0,controls);
        profiles.create(window.handle(),window.font(),window.dpi());window.attach(1,profiles);
        cooling.read=[this]{unsigned wave=++tick%20;cooling.temperatures={48+wave/2,44+wave/2,36+wave/4};
            for(unsigned i=0;i<2;++i){if(cooling.mode_selection==1)cooling.speeds[i]=100;
                else if(cooling.mode_selection==0)cooling.speeds[i]=40+wave/2;
                cooling.rpm[i]=cooling.speeds[i]*60;}};
        cooling.create(window.handle(),window.font(),window.dpi());window.attach(2,cooling);
        window.dismiss_on_blur=[this]{
            return !cooling.menu_open && (window.current()!=2 || cooling.close_on_blur);
        };
        cooling.apply_curve=[this](const auto&,const auto&){SendMessageW(window.handle(),WM_APP+27,0,reinterpret_cast<LPARAM>(L"Curva guardada en la simulación"));};
        lighting.create(window.handle(),window.font(),window.dpi());window.attach(3,lighting);
        energy.source.presets=presets;std::copy_n(names,9,energy.source.names.begin());
        energy.source.load=[this]{return saved;};energy.source.read=[this](bool defaults){return defaults?reference:current;};
        energy.source.live=[this]{return current;};energy.source.apply=[this](const auto&v,const auto&cfg){current=v;saved=cfg;};
        energy.create(window.handle(),window.font(),window.dpi(),104);window.attach(4,energy.panel,energy::Panel::height,[this](bool on){energy.show(on);});
        system.hardware={L"Acer · Predator PHN16-73 · Simulación",L"Intel(R) Core(TM) Ultra 9 275HX",L"24 núcleos · 24 hilos · 8 P-Core / 16 E-Core",
            L"Caché L1 + L2 + L3: 78,38 MiB total",L"Máx. CPUID: —",24,8,16,
            {L"32,00 GiB · DDR5 · 6400 MT/s",L"2560 × 1600 · 240 Hz máx.",L"V1.28 · Macan_ARX",L"Windows x64 · Demostración",L"NVIDIA GeForce RTX 5070 Ti Laptop GPU · 12 GiB",L"Intel Graphics · 128 MiB"}};
        system.options={
            {L"Modo gráfico (MUX)",{L"Optimus",L"Solo NVIDIA",L"Automático"},2,0,0},
            {L"Carga USB (equipo apagado)",{L"Desactivado",L"10 %",L"20 %",L"30 %"},0,1,0},
            {L"Límite de carga al 80 %",{},1,0,36},{L"Overdrive de pantalla",{},1,1,36},
            {L"Temporizador del teclado",{},1,0,66},{L"Animación de arranque (POST)",{},0,1,66},
            {L"Bloquear tecla Windows",{},0,0,96}};
        system.apply_option=[this](unsigned i,int value){system.options[i].value=value;};
        system.battery_read=[this]{return std::vector<std::pair<std::wstring,std::wstring>>{
            {L"Nivel de carga",std::to_wstring(state.battery)+L" %"},{L"Salud de la batería",L"98 %"},{L"Desgaste",L"2 %"},{L"Ciclos de carga",L"12"},
            {L"Temperatura",L"30 °C"},{L"Capacidad de diseño",L"90 Wh"},{L"Capacidad máxima",L"88,2 Wh"},{L"Energía restante",L"67 Wh"},
            {L"Tensión",L"15,4 V"},{L"Corriente",L"0 mA"},{L"Potencia",L"0 W"},{L"Alimentación",L"USB-C PD"},{L"Fabricante",L"Simulado"},{L"Calibración",calibration_active?L"En curso (simulada)":L"Inactiva"}};};
        system.calibrate=[this](bool start){calibration_active=start;};
        system.export_settings=[this]{file(true);};system.import_settings=[this]{file(false);};
        system.reset_settings=[this]{state.brightness=60;state.volume=55;profiles.selected_profile=2;current=reference;};
        system.create(window.handle(),window.font(),window.dpi());window.attach(5,system);window.show();
    }
};
}
int WINAPI wWinMain(HINSTANCE instance,HINSTANCE,LPWSTR,int){
    SetProcessDPIAware();INITCOMMONCONTROLSEX controls{sizeof(controls),ICC_STANDARD_CLASSES|ICC_BAR_CLASSES|ICC_TAB_CLASSES|ICC_UPDOWN_CLASS};InitCommonControlsEx(&controls);
    try{Demo demo;demo.create(instance);MSG m{};while(demo.window.is_open()&&GetMessageW(&m,nullptr,0,0)>0){
        if(!demo.window.translate(m)){TranslateMessage(&m);DispatchMessageW(&m);}}return 0;}catch(...){return 2;}
}
