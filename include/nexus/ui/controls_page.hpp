#pragma once
#include "native_page.hpp"
#include "controls_builder.hpp"
#include "controls_view.hpp"
#include <array>
namespace nexus::ui {
struct ControlsFeatures {
    bool wifi=true,bluetooth=true,touchpad=true,microphone=true,taskbar=true,night=true,energy=true;
    bool performance=true,temperatures=true;
};
struct ControlsData {
    bool radios_busy=false;
    int battery=-1,brightness=-1,volume=-1,projection=-1,wifi=-1,bluetooth=-1,touchpad=-1,microphone=-1;
    int taskbar=-1,night=-1,energy=-1,output=-1,input=-1,refresh_rate=-1;
    bool muted=false;
    std::wstring flow=L"—",power_source=L"—",rate=L"—",remaining=L"—",audio_format=L"—";
    std::vector<std::wstring> outputs,inputs,frequencies;
    std::array<std::wstring,4> metrics{L"—",L"—",L"—",L"—"};
    std::array<int,4> loads{-1,-1,-1,-1};
    std::array<std::wstring,3> temperatures{L"—",L"—",L"—"};
};
class ControlsPage:public NativePage {
public:
    ControlsFeatures features;
    ControlsData data;
    std::function<ControlsData(bool)> read;
    std::function<void(int,int)> action;
    std::function<bool(UINT,WPARAM,LPARAM)> event;
    bool message(UINT m,WPARAM w,LPARAM l,LRESULT&r)override {
        if(m==WM_COMMAND && LOWORD(w)==hz_id && HIWORD(w)==CBN_DROPDOWN &&
           data.frequencies.empty() && action){
            SendMessageW(frequency,CB_SHOWDROPDOWN,FALSE,0);
            PostMessageW(panel,WM_APP+432,0,0);r=0;return true;
        }
        if(m==WM_APP+432){
            if(IsWindowVisible(panel)){
                action(hz_id,-1);refresh();
                if(!data.frequencies.empty())SendMessageW(frequency,CB_SHOWDROPDOWN,TRUE,0);
            }
            r=0;return true;
        }
        if(m==WM_CTLCOLORSTATIC){
            auto child=reinterpret_cast<HWND>(l);
            auto theme=gdi_engine::theme_for_window(panel);
            auto palette=gdi_engine::thermal_label_palette(dark_ui::dark_mode);
            COLORREF colors[]={palette.cpu,palette.gpu,palette.system};
            COLORREF ink=CLR_INVALID;
            for(unsigned i=0;i<3;++i)if(child==temperatures[i])ink=colors[i];
            if(child==battery_flow||child==battery_detail||child==battery_rate||
               child==battery_time||child==audio_format)ink=theme.muted;
            r=gdi_engine::native_control_colors(m,reinterpret_cast<HDC>(w),child,theme.surface,ink);
            return true;
        }
        if(event&&event(m,w,l)){refresh();r=0;return true;}
        return false;
    }
    std::function<void()> devices_action,advanced_audio_action;
    static constexpr int card_top=ControlsView::card_top,slider_y=ControlsView::slider_y,
        combo_y=ControlsView::combo_y,combo2_y=ControlsView::combo2_y,perf_y=ControlsView::perf_y,
        metrics_y=ControlsView::metrics_y,metrics2_y=ControlsView::metrics2_y,temps_y=ControlsView::temps_y;
    HWND battery{},battery_flow{},battery_detail{},battery_rate{},battery_time{},bar{},wifi{},bt{},touchpad{},mic{},
        taskbar{},night{},energy{},power{},bright_value{},bright{},volume_value{},audio_format{},audio_advanced{},
        mute{},volume{},projection{},output{},frequency{},frequency_loading{},input{},performance{},devices{};
    std::array<HWND,4> metric_values{},metric_bars{};
    std::array<HWND,3> temperatures{};
    bool expanded=false;
    int height()const override{return expanded?(features.temperatures?temps_y+48:metrics2_y+66):perf_y+42;}
    void create(HWND p,HFONT f,int d){create_host(p,f,d);build_controls(*this);
        std::array<std::pair<HWND,bool>,7> optional{{{wifi,features.wifi},{bt,features.bluetooth},
            {touchpad,features.touchpad},{mic,features.microphone},{taskbar,features.taskbar},
            {night,features.night},{energy,features.energy}}};
        for(auto v:optional)ShowWindow(v.first,v.second?SW_SHOW:SW_HIDE);
        ShowWindow(performance,features.performance?SW_SHOW:SW_HIDE);
        layout();}
    void layout(){place_performance_buttons(*this);for(auto h:metric_values)ShowWindow(h,expanded?SW_SHOW:SW_HIDE);
        for(auto h:metric_bars)ShowWindow(h,expanded?SW_SHOW:SW_HIDE);
        for(auto h:temperatures)ShowWindow(h,expanded&&features.temperatures?SW_SHOW:SW_HIDE);
        resized();}
    static std::wstring percent(int v){return v<0?L"—":std::to_wstring(v)+L" %";}
    void state(HWND h,gdi_engine::Glyph glyph,int value,gdi_engine::ActionIconPainter painter=nullptr){
        gdi_engine::ActionPresentation p;p.custom_glyph=glyph;p.painter=painter;p.show_icon=true;p.show_text=false;
        p.layout.icon_size=18;p.layout.padding=4;p.selected=value==1;
        gdi_engine::set_action_presentation(h,p);EnableWindow(h,value>=0);}
    void refresh()override {
        if(!panel || !IsWindowVisible(panel))return;
        if(read)data=read(expanded);
        set(battery,percent(data.battery));set(battery_flow,data.flow);set(battery_detail,data.power_source);
        set(battery_rate,data.rate);set(battery_time,data.remaining);
        SendMessageW(bar,PBM_SETPOS,data.battery<0?0:data.battery,0);
        set(bright_value,percent(data.brightness));set(volume_value,percent(data.volume));set(audio_format,data.audio_format);
        if(GetCapture()!=bright)gdi_engine::sync_native_slider(bright,data.brightness,data.brightness>=0);
        if(GetCapture()!=volume)gdi_engine::sync_native_slider(volume,data.volume,data.volume>=0);
        using G=gdi_engine::Glyph;
        state(wifi,data.wifi==0?G::WifiOff:G::Wifi,data.wifi);
        state(bt,data.bluetooth==0?G::BluetoothOff:G::Bluetooth,data.bluetooth);
        if(data.radios_busy){EnableWindow(wifi,FALSE);EnableWindow(bt,FALSE);}
        auto tip=[](HWND h,const wchar_t* name,int value){
            std::wstring text=name;text+=value<0?L" no disponible":value?L" activado":L" desactivado";
            gdi_engine::set_gdi_engine_tooltip(h,text.c_str());
        };
        tip(wifi,L"Wi-Fi",data.wifi);tip(bt,L"Bluetooth",data.bluetooth);
        tip(mic,L"Micrófono",data.microphone);
        gdi_engine::set_gdi_engine_tooltip(mute,data.muted?L"Activar sonido":L"Silenciar audio");
        gdi_engine::set_gdi_engine_tooltip(taskbar,data.taskbar==1?L"Mostrar barra de tareas":L"Ocultar barra de tareas");
        state(touchpad,gdi_engine::Glyph::Count,data.touchpad,data.touchpad==0?gdi_engine::predator_action_icon<dark_ui::PG::OsdTouchpadDisabled>:gdi_engine::predator_action_icon<dark_ui::PG::OsdTouchpadEnabled>);
        state(mic,gdi_engine::Glyph::Count,data.microphone,data.microphone==0?gdi_engine::predator_action_icon<dark_ui::PG::OsdMicMuted>:gdi_engine::predator_action_icon<dark_ui::PG::OsdMicActive>);
        state(taskbar,data.taskbar==1?G::TaskbarHide:G::Taskbar,data.taskbar);state(night,gdi_engine::Glyph::NightLight,data.night);
        state(energy,gdi_engine::Glyph::Leaf,data.energy);state(mute,data.muted?G::VolumeMute:G::Volume,data.volume<0?-1:(data.muted?1:0));
        EnableWindow(audio_advanced,advanced_audio_action!=nullptr);EnableWindow(devices,devices_action!=nullptr);
        if(data.projection>=0)select(projection,data.projection);
        update_choices(output,data.outputs,data.output);update_choices(input,data.inputs,data.input);
        if(data.frequencies.empty())update_choices(frequency,{L"Consultar frecuencias"},0);
        else update_choices(frequency,data.frequencies,data.refresh_rate);
        for(unsigned i=0;i<4;++i){set(metric_values[i],data.metrics[i]);SendMessageW(metric_bars[i],PBM_SETPOS,data.loads[i]<0?0:data.loads[i],0);}
        for(unsigned i=0;i<3;++i)set(temperatures[i],data.temperatures[i]);
    }
    void changed(int id,int value)override {
        if(id==power_id){
            const gdi_engine::PopupItem items[]={
                {1,L"Suspender",true,false,gdi_engine::predator_action_icon<dark_ui::PG::ProfileSilent>},
                {2,L"Apagar",true,false,[](HDC dc,RECT r,COLORREF i,COLORREF p){gdi_engine::draw_ui_glyph(dc,(r.left+r.right)/2,(r.top+r.bottom)/2,r.right-r.left,gdi_engine::Glyph::Power,i,p);}},
                {3,L"Reiniciar",true,false,[](HDC dc,RECT r,COLORREF i,COLORREF p){gdi_engine::draw_ui_glyph(dc,(r.left+r.right)/2,(r.top+r.bottom)/2,r.right-r.left,gdi_engine::Glyph::Refresh,i,p);}}};
            auto selected_action=gdi_engine::popup_menu(power,items,3,true);
            if(selected_action && action)action(id,static_cast<int>(selected_action));
            return;
        }
        if(id==performance_id){expanded=!expanded;layout();refresh();return;}
        if(id==devices_id){if(devices_action)devices_action();return;}
        if(id==audio_advanced_id){if(advanced_audio_action)advanced_audio_action();return;}
        if(action)action(id,value);refresh();
    }
    void paint(HDC dc)override{ControlsView::paint(panel,dc,dpi,font,expanded,height(),true,features.temperatures);}
private:
    static void update_choices(HWND h,const std::vector<std::wstring>& list,int n) {
        if(SendMessageW(h,CB_GETDROPPEDSTATE,0,0))return;
        const int count=static_cast<int>(SendMessageW(h,CB_GETCOUNT,0,0));bool same=count==static_cast<int>(list.size());
        for(int i=0;same&&i<count;++i){const auto len=SendMessageW(h,CB_GETLBTEXTLEN,i,0);
            if(len<0||len>4096){same=false;break;}std::wstring s(static_cast<size_t>(len)+1,L'\0');
            SendMessageW(h,CB_GETLBTEXT,i,reinterpret_cast<LPARAM>(s.data()));s.resize(static_cast<size_t>(len));same=s==list[i];}
        if(!same){SendMessageW(h,CB_RESETCONTENT,0,0);for(auto&s:list)append(h,s.c_str());}
        EnableWindow(h,!list.empty());if(n>=0&&n<static_cast<int>(list.size()))select(h,n);
    }
};
}
