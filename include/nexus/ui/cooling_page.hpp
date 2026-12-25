#pragma once
#include "native_page.hpp"
#include "cooling_builder.hpp"
#include "cards.hpp"
#include <GDIHistory.hpp>
#include <GDIChart.hpp>
#include "thermal_page.hpp"
namespace nexus::ui {
class CoolingPage:public NativePage {
public:
    static constexpr int rpm_top=36,manual_top=60;
    HWND modes{},range{},curve{},channel{},thermal_toggle{};
    std::array<HWND,4>mode_buttons{};
    std::array<HWND,2>rpm_labels{},rpms{},sliders{},edits{},labels{},auto_labels{},autos{};
    ThermalPage thermal;
    int mode_selection=0;std::array<int,2> speeds{45,40},rpm{2400,2100};std::array<bool,2> automatic{true,true};
    std::array<unsigned,3> temperatures{48,42,36};
    gdi_engine::TemperatureHistory history;
    bool close_on_blur=false, menu_open=false;
    std::function<void()> read;
    std::function<void(int)> apply_mode;
    std::function<void(int,int,bool)> apply_speed;
    std::function<void(const gdi_engine::ThermalCurve&,const gdi_engine::ThermalCurve&)> apply_curve;
    int height()const override{return 509;}
    void create(HWND p,HFONT f,int d){create_host(p,f,d);build_cooling(*this,values);
        thermal.create(panel,font,dpi);thermal.history=&history;thermal.saved=[this](unsigned,const ThermalPage::Draft& d){if(apply_curve)apply_curve(d.cpu,d.gpu);};
        sync();}
    HWND add(const wchar_t*cls,const wchar_t*t,DWORD style,int x,int y,int w,int h,int id=0){
        auto kind=lstrcmpiW(cls,L"BUTTON")==0?gdi_engine::NativeHostKind::Button:
            lstrcmpiW(cls,L"EDIT")==0?gdi_engine::NativeHostKind::Edit:
            lstrcmpiW(cls,TRACKBAR_CLASSW)==0?gdi_engine::NativeHostKind::Slider:gdi_engine::NativeHostKind::Label;
        return NativePage::add(kind,t,style|((kind==gdi_engine::NativeHostKind::Label)?SS_CENTERIMAGE:0),x,y,w,h,id);}
    gdi_engine::ActionPresentation mode_presentation(int i)const{return cooling_mode_presentation(i,mode_selection);}
    void refresh()override {if(!panel||!IsWindowVisible(panel))return;if(read)read();
        for(unsigned i=0;i<3;++i)history.add(i,GetTickCount64(),temperatures[i]);
        if(mode_selection==3){gdi_engine::set_curve_editor_markers(thermal.graph,{{{L"CPU",temperatures[0],static_cast<unsigned>(speeds[0]),127,gdi_engine::thermal_icon_palette.cpu,0},
            {L"GPU",temperatures[1],static_cast<unsigned>(speeds[1]),127,gdi_engine::thermal_icon_palette.gpu,1},
            {L"Sistema",temperatures[2],127,127,gdi_engine::thermal_icon_palette.system,-1}}});InvalidateRect(thermal.graph,nullptr,FALSE);}
        sync();InvalidateRect(panel,nullptr,FALSE);}
    void sync(){bool manual=mode_selection==2,thermal=mode_selection==3;
        for(unsigned i=0;i<4;++i)gdi_engine::set_action_presentation(mode_buttons[i],mode_presentation(i));
        for(unsigned i=0;i<2;++i){set(rpms[i],std::to_wstring(rpm[i])+L" RPM");
            gdi_engine::sync_native_slider(sliders[i],speeds[i],!automatic[i]);if(GetFocus()!=edits[i])set(edits[i],std::to_wstring(speeds[i]));
            for(auto h:{sliders[i],edits[i],labels[i],auto_labels[i],autos[i]})ShowWindow(h,manual?SW_SHOW:SW_HIDE);
            for(auto h:{rpm_labels[i],rpms[i]})ShowWindow(h,thermal?SW_HIDE:SW_SHOW);
            InvalidateRect(autos[i],nullptr,FALSE);}
        ShowWindow(this->thermal.panel,thermal?SW_SHOW:SW_HIDE);}
    void paint(HDC dc)override {if(mode_selection==3)return;
        for(int i=0;i<2;++i)dark_ui::rounded(dc,{px(16+296*i),px(36),px(306+296*i),px(mode_selection==2?88:70)},px(8),dark_ui::bg,dark_ui::line);
        auto theme=dark_ui::theme;theme.surface=theme.background;
        gdi_engine::temperature_chart(dc,{px(16),px(mode_selection==2?94:76),px(602),px(503)},dpi,font,theme,history,GetTickCount64());}
    bool draw(const DRAWITEMSTRUCT&d)override {
        if(d.CtlID==726){gdi_engine::paint_owner_item(d,[](const DRAWITEMSTRUCT&i){gdi_engine::draw_history_menu_button(i);});return true;}
        if(d.CtlID==724||d.CtlID==725){gdi_engine::paint_host_toggle(d,automatic[d.CtlID-724]);return true;}return false;}
    bool message(UINT m,WPARAM w,LPARAM l,LRESULT&r)override {
        if(m==WM_COMMAND&&HIWORD(w)==EN_KILLFOCUS&&(LOWORD(w)==722||LOWORD(w)==723)){
            unsigned i=LOWORD(w)-722;wchar_t b[8]{};GetWindowTextW(reinterpret_cast<HWND>(l),b,8);wchar_t*end{};long value=wcstol(b,&end,10);
            if(end&&end!=b&&!*end&&value>=0&&value<=100){if(apply_speed)apply_speed(i,value,automatic[i]);speeds[i]=value;}sync();r=0;return true;}
        return false;
    }
    void changed(int id,int value)override {
        if(id>=710&&id<=713){if(apply_mode)apply_mode(id-710);mode_selection=id-710;sync();InvalidateRect(panel,nullptr,FALSE);return;}
        if(id==720||id==721){auto i=id-720;if(value>=0){if(apply_speed)apply_speed(i,value,automatic[i]);speeds[i]=value;}}
        if(id==724||id==725){auto i=id-724;if(apply_speed)apply_speed(i,speeds[i],!automatic[i]);automatic[i]=!automatic[i];}
        if(id==743){gdi_engine::ThermalCurve a,b;if(gdi_engine::get_curve_editor(curve,a,b))gdi_engine::set_curve_editor(curve,a,b,value==1);}
        if(id==744&&apply_curve){gdi_engine::ThermalCurve a,b;if(gdi_engine::get_curve_editor(curve,a,b))apply_curve(a,b);}
        if(id==726){
            menu_open=true;
            auto n=gdi_engine::history_menu(range,history.range,close_on_blur);
            menu_open=false;
            if(n==-1)close_on_blur=!close_on_blur;
            else if(n>0)history.range=n;
        }
        sync();InvalidateRect(panel,nullptr,FALSE);}
};
}
