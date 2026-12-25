#pragma once
#include "native_page.hpp"
#include "cards.hpp"
#include "calibration_dialog.hpp"
#include "page_layout.hpp"
namespace nexus::ui {
struct HardwareData {
    std::wstring model,cpu,topology,cache,frequency;
    unsigned cores=0,p=0,e=0;
    std::array<std::wstring,6> cells;
};
struct SystemOption {
    std::wstring label;
    std::vector<std::wstring> choices; // empty for a switch
    int value=-1;
    int column=0,y=0;
};
class SystemPage:public NativePage {
public:
    HardwareData hardware;
    std::vector<SystemOption> options,preferences;
    std::function<void(unsigned,int)> apply_option,apply_preference;
    std::function<std::vector<std::pair<std::wstring,std::wstring>>()> battery_read;
    std::function<void(bool)> calibrate;
    std::function<void()> export_settings,import_settings,reset_settings;
    std::function<void()> refresh_data;
    int height()const override {return summary_y()+hardware_height()+50+(battery_open?battery_height():0)+(prefs_open?prefs_height():0);}
    void create(HWND p,HFONT f,int d){create_host(p,f,d);
        build_rows(options,option_controls,3000,0);
        card=add(gdi_engine::NativeHostKind::Button,L"Información del sistema",BS_OWNERDRAW|WS_TABSTOP,16,summary_y(),586,hardware_height(),3100);
        battery_header=button(L"Batería",3101,16,summary_y()+hardware_height()+6,290,gdi_engine::Glyph::Count,
            gdi_engine::predator_action_icon<dark_ui::PG::ActionBattery>);
        preferences_header=button(L"Preferencias",3102,312,summary_y()+hardware_height()+6,290,gdi_engine::Glyph::Count,
            gdi_engine::predator_action_icon<dark_ui::PG::ActionGear>);
        if(calibrate){cal_note=label(L"Se recomienda mantener conectado el Cargador CA.",16,0,586);
            cal_start=button(L"Calibrar batería…",3400,16,0,287,gdi_engine::Glyph::Count,gdi_engine::predator_action_icon<dark_ui::PG::ActionBattery>,28);
            cal_cancel=button(L"Cancelar calibración…",3401,315,0,287,gdi_engine::Glyph::Count,gdi_engine::predator_action_icon<dark_ui::PG::ActionStop>,28);}
        build_rows(preferences,pref_controls,3200,0);
        if(export_settings)pref_buttons.push_back(button(L"Exportar configuración",3300,16,0,287,gdi_engine::Glyph::Count,
            gdi_engine::predator_action_icon<dark_ui::PG::ActionExport>));
        if(import_settings)pref_buttons.push_back(button(L"Importar configuración",3301,315,0,287,gdi_engine::Glyph::Count,
            gdi_engine::predator_action_icon<dark_ui::PG::ActionImport>));
        if(reset_settings)pref_buttons.push_back(button(L"Restaurar valores predeterminados",3302,16,0,586,gdi_engine::Glyph::Count,
            gdi_engine::predator_action_icon<dark_ui::PG::ActionReset>));
        relayout();refresh();}
    void refresh()override{if(refresh_data)refresh_data();
        for(unsigned i=0;i<options.size();++i){auto h=option_controls[i];EnableWindow(h,options[i].value>=0);
            if(!options[i].choices.empty())select(h,options[i].value);InvalidateRect(h,nullptr,FALSE);}
        for(unsigned i=0;i<preferences.size();++i){auto h=pref_controls[i];EnableWindow(h,preferences[i].value>=0);
            if(!preferences[i].choices.empty())select(h,preferences[i].value);InvalidateRect(h,nullptr,FALSE);}
        if(battery_open)refresh_battery();if(panel)InvalidateRect(card,nullptr,FALSE);}
    bool draw(const DRAWITEMSTRUCT& d)override{
        if(d.CtlID==3100){gdi_engine::HardwareSummaryData info{};info.expanded=expanded;
            info.model=known(hardware.model);info.cpu=known(hardware.cpu);info.topology=known(hardware.topology);
            info.cache=known(hardware.cache);info.frequency=known(hardware.frequency);
            info.cores=hardware.cores;info.performance_cores=hardware.p;info.efficiency_cores=hardware.e;
            using gdi_engine::Glyph;
            const Glyph glyphs[]={Glyph::Memory,Glyph::Monitor,Glyph::Report,Glyph::System,Glyph::Graphics,Glyph::Graphics};
            const wchar_t* labels[]={L"Memoria RAM",L"Pantalla",L"BIOS / placa base",L"Sistema operativo",L"Gráficos 1",L"Gráficos 2"};
            for(unsigned i=0;i<6;++i)info.cells[i]={glyphs[i],labels[i],known(hardware.cells[i])};
            hardware_card(d,dpi,font,info);return true;}
        if(d.CtlID>=3000&&d.CtlID<3000+options.size()){gdi_engine::paint_host_toggle(d,options[d.CtlID-3000].value==1);return true;}
        if(d.CtlID>=3200&&d.CtlID<3200+preferences.size()){gdi_engine::paint_host_toggle(d,preferences[d.CtlID-3200].value==1);return true;}
        return false;
    }
    void changed(int id,int value)override {
        if(id==3100){expanded=!expanded;relayout();return;}
        if(id==3101){battery_open=!battery_open;if(battery_open)prefs_open=false;refresh_battery();relayout();return;}
        if(id==3102){prefs_open=!prefs_open;if(prefs_open)battery_open=false;relayout();return;}
        if((id==3400||id==3401)&&calibrate){if(id==3401||calibration_dialog::confirm(cal_start,font))calibrate(id==3400);refresh();return;}
        if(id==3300&&export_settings)export_settings();
        if(id==3301&&import_settings)import_settings();
        if(id==3302&&reset_settings)reset_settings();
        if(id>=3000 && id<3000+static_cast<int>(options.size())){
            auto i=id-3000;if(value<0)value=options[i].value==1?0:1;
            if(apply_option)apply_option(i,value);}
        if(id>=3200 && id<3200+static_cast<int>(preferences.size())){
            auto i=id-3200;if(value<0)value=preferences[i].value==1?0:1;
            if(apply_preference)apply_preference(i,value);}
        refresh();
    }
private:
    bool expanded=true,battery_open=false,prefs_open=false;
    HWND card{},battery_header{},preferences_header{},cal_note{},cal_start{},cal_cancel{};
    std::vector<HWND> option_controls,pref_controls,pref_labels,pref_buttons,battery_labels;
    std::vector<std::pair<std::wstring,std::wstring>> battery_values;
    static const wchar_t* known(const std::wstring&s){return s.empty()?L"—":s.c_str();}
    int hardware_height()const{return expanded?222:30;}
    int summary_y()const {int y=options.empty()?0:30;for(auto&o:options)y=(std::max)(y,o.y+(o.choices.empty()?24:30)+6);return y;}
    int battery_height()const{return static_cast<int>((battery_values.size()+1)/2)*26+6+(calibrate?54:0);}
    int prefs_height()const {int y=0;for(auto&o:preferences)y=(std::max)(y,o.y+36);
        return y+(pref_buttons.empty()?0:72);}
    void build_rows(const std::vector<SystemOption>& data,std::vector<HWND>& controls,int base,int offset){
        for(unsigned i=0;i<data.size();++i){const auto&o=data[i];int x=o.column?312:16;int width=234;
            if(!o.choices.empty()){auto dc=GetDC(panel);auto old=SelectObject(dc,font);SIZE z{};
                GetTextExtentPoint32W(dc,o.label.c_str(),static_cast<int>(o.label.size()),&z);
                SelectObject(dc,old);ReleaseDC(panel,dc);width=MulDiv(z.cx,96,dpi)+2;}
            auto lab=label(o.label.c_str(),x,o.y+offset,width,o.choices.empty()?24:30);
            if(base==3200)pref_labels.push_back(lab);
            HWND c{};
            if(o.choices.empty())c=add(gdi_engine::NativeHostKind::Button,o.label.c_str(),BS_OWNERDRAW|WS_TABSTOP,x+250,o.y+offset+2,40,20,base+i);
            else {c=combo(base+i,x+width+6,o.y+offset,290-width-6);for(auto&s:o.choices)append(c,s.c_str());select(c,o.value);}
            controls.push_back(c);
        }
    }
    void refresh_battery(){if(!battery_open)return;
        auto values=battery_read?battery_read():std::vector<std::pair<std::wstring,std::wstring>>{};
        if(values.size()!=battery_values.size()){
            for(auto h:battery_labels)DestroyWindow(h);battery_labels.clear();
            for(unsigned i=0;i<values.size();++i){int x=i%2?312:16,y=summary_y()+hardware_height()+42+(i/2)*26;
                battery_labels.push_back(label(values[i].first.c_str(),x,y,176));
                battery_labels.push_back(label(values[i].second.c_str(),x+176,y,111,20,SS_RIGHT|SS_ENDELLIPSIS));}}
        battery_values=std::move(values);for(unsigned i=0;i<battery_values.size();++i){set(battery_labels[2*i],battery_values[i].first);set(battery_labels[2*i+1],battery_values[i].second);}}
    void relayout(){if(!panel)return;int y=summary_y();
        gdi_engine::place(card,px(16),px(y),px(586),px(hardware_height()));y+=hardware_height()+6;
        gdi_engine::place(battery_header,px(16),px(y),px(290),px(30));gdi_engine::place(preferences_header,px(312),px(y),px(290),px(30));
        int pref_y=y+36+(battery_open?battery_height():0);
        for(unsigned i=0;i<pref_controls.size();++i){auto h=pref_controls[i];auto lab=pref_labels[i];RECT r{};
            GetWindowRect(lab,&r);MapWindowPoints(nullptr,panel,reinterpret_cast<POINT*>(&r),2);
            SetWindowPos(lab,nullptr,r.left,px(pref_y+preferences[i].y),0,0,SWP_NOSIZE|SWP_NOZORDER);
            GetWindowRect(h,&r);MapWindowPoints(nullptr,panel,reinterpret_cast<POINT*>(&r),2);
            SetWindowPos(h,nullptr,r.left,px(pref_y+preferences[i].y+(preferences[i].choices.empty()?2:0)),0,0,SWP_NOSIZE|SWP_NOZORDER);
            ShowWindow(lab,prefs_open?SW_SHOW:SW_HIDE);ShowWindow(h,prefs_open?SW_SHOW:SW_HIDE);}
        int buttons_y=pref_y;for(auto&o:preferences)buttons_y=(std::max)(buttons_y,pref_y+o.y+36);
        for(unsigned i=0;i<pref_buttons.size();++i){int id=GetDlgCtrlID(pref_buttons[i]);bool reset=id==3302;
            gdi_engine::place(pref_buttons[i],px(reset?16:id==3300?16:315),px(buttons_y+(reset?36:0)),px(reset?586:287),px(30));
            ShowWindow(pref_buttons[i],prefs_open?SW_SHOW:SW_HIDE);}
        for(unsigned i=0;i<battery_labels.size();++i){int row=i/2;gdi_engine::place(battery_labels[i],px((row%2?312:16)+(i%2?176:0)),px(y+36+(row/2)*26),px(i%2?111:176),px(20));
            ShowWindow(battery_labels[i],battery_open?SW_SHOW:SW_HIDE);}
        if(calibrate){int cal_y=summary_y()+hardware_height()+42+static_cast<int>((battery_values.size()+1)/2)*26;
            gdi_engine::place(cal_note,px(16),px(cal_y),px(586),px(20));
            gdi_engine::place(cal_start,px(16),px(cal_y+26),px(287),px(28));gdi_engine::place(cal_cancel,px(315),px(cal_y+26),px(287),px(28));
            for(auto h:{cal_note,cal_start,cal_cancel})ShowWindow(h,battery_open?SW_SHOW:SW_HIDE);}
        resized();}
};
}
