#pragma once
#include "native_page.hpp"
#include "profiles_builder.hpp"
#include "cards.hpp"
#include <GDIPredatorActiveCard.hpp>
namespace nexus::ui {
class ProfilesPage:public NativePage {
public:
    HWND current{},eco_threshold{};std::array<HWND,5>tiles{},cycles{};
    unsigned selected_profile=2,cycle_mask=31,eco_percent=0,battery_percent=76;
    std::array<std::wstring,3> power{L"80 W",L"160 W",L"115 W"};
    std::function<void(unsigned)> apply_profile;
    std::function<void(unsigned,unsigned)> apply_cycle;
    int height()const override{return 318;}
    void create(HWND p,HFONT f,int d){create_host(p,f,d);build_profiles(*this);refresh();}
    HWND control(const wchar_t*cls,const wchar_t*t,DWORD style,int x,int y,int w,int h,int id=0,bool=false){
        return add(lstrcmpiW(cls,L"BUTTON")==0?gdi_engine::NativeHostKind::Button:
            lstrcmpiW(cls,L"COMBOBOX")==0?gdi_engine::NativeHostKind::Dropdown:gdi_engine::NativeHostKind::Label,t,style,x,y,w,h,id);}
    void refresh()override {if(!panel)return;select(eco_threshold,eco_percent);
        for(unsigned i=0;i<5;++i){SendMessageW(cycles[i],BM_SETCHECK,cycle_mask&(1<<i)?BST_CHECKED:BST_UNCHECKED,0);InvalidateRect(tiles[i],nullptr,FALSE);}
        InvalidateRect(current,nullptr,FALSE);}
    bool draw(const DRAWITEMSTRUCT&d)override {
        using namespace profile_layout;
        if(d.CtlID>=tile&&d.CtlID<tile+5){profile_tile(d,d.CtlID-tile,selected_profile==d.CtlID-tile);return true;}
        if(d.CtlID==profile_card){gdi_engine::PredatorActiveCardData info;info.profile=selected_profile;info.source=gdi_engine::CardPowerSource::AC;
            info.battery_percent=battery_percent;info.pl1=power[0].c_str();info.pl2=power[1].c_str();info.gpu_reference=power[2].c_str();
            auto battery_font=gdi_engine::create_font(dpi,dark_ui::battery_px);
            gdi_engine::paint_owner_item(d,[&](const DRAWITEMSTRUCT&i){gdi_engine::paint_predator_active_card(i.hDC,i.rcItem,dpi,
                dark_ui::theme,font,values,battery_font,info);});if(battery_font)DeleteObject(battery_font);return true;}
        return false;}
    void paint(HDC dc)override {gdi_engine::draw_predator(dc,px(25),px(profile_layout::cycle_y+10),px(16),
        dark_ui::PG::ActionRepeat,dark_ui::fg,dark_ui::bg);}
    void changed(int id,int value)override {
        using namespace profile_layout;
        if(id>=tile&&id<tile+5){if(apply_profile)apply_profile(id-tile);selected_profile=id-tile;}
        if(id>=cycle&&id<cycle+5){auto next=cycle_mask^(1u<<(id-cycle));if(next){if(apply_cycle)apply_cycle(next,eco_percent);cycle_mask=next;}}
        if(id==eco_threshold_id&&value>=0){if(apply_cycle)apply_cycle(cycle_mask,value);eco_percent=value;}
        refresh();}
};
}
