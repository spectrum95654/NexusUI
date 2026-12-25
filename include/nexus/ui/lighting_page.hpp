#pragma once
#include "native_page.hpp"
#include "page_layout.hpp"
#include "cards.hpp"
#include <GDIColorPicker.hpp>
namespace nexus::ui {
class LightingPage:public NativePage {
public:
    struct State {int effect=0,brightness=100,speed=1,direction=0;std::array<COLORREF,4> colors{RGB(185,40,91),RGB(105,81,203),RGB(35,140,174),RGB(57,183,109)};};
    std::array<State,3> devices;
    std::function<void(unsigned,const State&,bool)> apply;
    int height()const override{return layout::rgb_height-104;}
    void create(HWND p,HFONT f,int d){create_host(p,f,d);
        auto general=label(L"Iluminación general",16,5,405,23);
        gdi_engine::attach_painted_label(general,{false,gdi_engine::predator_action_icon<dark_ui::PG::RgbLabelBrightness>});
        power=NativePage::add(gdi_engine::NativeHostKind::Button,L"Iluminación general",BS_OWNERDRAW|WS_TABSTOP,562,3,40,24,3600);
        tabs=NativePage::add(gdi_engine::NativeHostKind::Tabs,L"",WS_TABSTOP|TCS_FIXEDWIDTH,16,36,586,34,3601);
        for(auto n:{L"Teclado",L"Botón de perfiles",L"Logotipo de la tapa"}){TCITEMW item{};item.mask=TCIF_TEXT;item.pszText=const_cast<wchar_t*>(n);TabCtrl_InsertItem(tabs,TabCtrl_GetItemCount(tabs),&item);}
        TabCtrl_SetItemSize(tabs,px(193),px(30));dark_ui::rgb_tabs(tabs);
        effect_label=label(L"Efecto",16,0,290,18);brightness_label=label(L"Brillo (%)",312,0,290,18);
        speed_label=label(L"Velocidad (1–9)",16,0,290,18);direction_label=label(L"Dirección",312,0,290,18);
        const gdi_engine::ActionIconPainter painters[]={gdi_engine::predator_action_icon<dark_ui::PG::RgbLabelEffects>,
            gdi_engine::predator_action_icon<dark_ui::PG::RgbLabelBrightness>,gdi_engine::predator_action_icon<dark_ui::PG::RgbLabelSpeed>,
            gdi_engine::predator_action_icon<dark_ui::PG::RgbLabelDirection>};
        const HWND labels[]={effect_label,brightness_label,speed_label,direction_label};
        for(unsigned i=0;i<4;++i)gdi_engine::attach_painted_label(labels[i],{false,painters[i]});
        effect=combo(3602,16,0,290);brightness=NativePage::add(gdi_engine::NativeHostKind::Slider,L"",TBS_NOTICKS|WS_TABSTOP,312,0,232,28,3603);
        speed=NativePage::add(gdi_engine::NativeHostKind::Slider,L"",TBS_NOTICKS|WS_TABSTOP,16,0,232,28,3604);
        brightness_value=NativePage::add(gdi_engine::NativeHostKind::Edit,L"100",ES_NUMBER|ES_CENTER|WS_TABSTOP,554,0,48,25,3610);
        speed_value=NativePage::add(gdi_engine::NativeHostKind::Edit,L"1",ES_NUMBER|ES_CENTER|WS_TABSTOP,258,0,48,25,3611);
        direction=combo(3605,312,0,290);append(direction,L"Izquierda");append(direction,L"Derecha");
        preview=NativePage::add(gdi_engine::NativeHostKind::Button,L"Vista de zonas",BS_OWNERDRAW|WS_TABSTOP,16,0,586,116,3606);
        for(int i=0;i<4;++i){pickers[i]=NativePage::add(gdi_engine::NativeHostKind::Button,L"Elegir color",BS_OWNERDRAW|WS_TABSTOP,16+148*i,0,142,26,3620+i);
            colors[i]=NativePage::add(gdi_engine::NativeHostKind::Edit,L"",ES_UPPERCASE|ES_CENTER|WS_TABSTOP,16+148*i,0,142,25,3630+i);SendMessageW(colors[i],EM_SETLIMITTEXT,6,0);}
        populate();}
    void populate(){auto&s=devices[device];SendMessageW(effect,CB_RESETCONTENT,0,0);
        const wchar_t*effects[]={L"Directo",L"Estático",L"Respiración",L"Neón",L"Onda",L"Desplazamiento",L"Zoom",L"Meteoro",L"Destellos"};
        for(int i=0;i<(device==0?9:4);++i)append(effect,effects[i]);select(effect,s.effect);select(direction,s.direction);
        SendMessageW(brightness,TBM_SETRANGE,TRUE,MAKELPARAM(0,device==0?4:100));SendMessageW(speed,TBM_SETRANGE,TRUE,MAKELPARAM(1,device==0?9:5));
        gdi_engine::sync_native_slider(brightness,device==0?s.brightness/25:s.brightness,true);gdi_engine::sync_native_slider(speed,s.speed,true);
        set(brightness_value,std::to_wstring(s.brightness));set(speed_value,std::to_wstring(s.speed));
        bool moving=s.effect>=2, wave=device==0&&(s.effect==4),colored=color_count()!=0;
        auto l=layout::rgb_layout(moving,wave,colored);auto place=[&](HWND h,int x,int y,int w,int ht){gdi_engine::place(h,px(x),px(y-104),px(w),px(ht));};
        place(effect_label,16,l.effect_label,290,18);place(effect,16,l.effect,290,30);
        place(brightness_label,312,l.brightness_label,290,18);place(brightness,312,l.brightness,232,28);place(brightness_value,554,l.brightness,48,25);
        place(speed_label,16,l.speed_label,wave?290:586,18);place(speed,16,l.speed,(wave?290:586)-58,28);place(speed_value,(wave?306:602)-48,l.speed,48,25);
        place(direction_label,312,l.direction_label,290,18);place(direction,312,l.direction,290,30);
        place(preview,16,l.preview,586,l.preview_height);
        ShowWindow(speed,moving?SW_SHOW:SW_HIDE);ShowWindow(speed_value,moving?SW_SHOW:SW_HIDE);ShowWindow(speed_label,moving?SW_SHOW:SW_HIDE);
        ShowWindow(direction_label,wave?SW_SHOW:SW_HIDE);ShowWindow(direction,wave?SW_SHOW:SW_HIDE);
        int count=color_count();
        for(int i=0;i<4;++i){int x=16+(count==4?148*i:0),w=count==4?142:586;
            place(pickers[i],x,l.picker,w,26);place(colors[i],x,l.color,w,25);ShowWindow(pickers[i],i<count?SW_SHOW:SW_HIDE);ShowWindow(colors[i],i<count?SW_SHOW:SW_HIDE);
            wchar_t text[7]{};swprintf_s(text,L"%02X%02X%02X",GetRValue(s.colors[i]),GetGValue(s.colors[i]),GetBValue(s.colors[i]));set(colors[i],text);}
        for(HWND h:{effect,brightness,brightness_value,speed,speed_value,direction})EnableWindow(h,on);
        InvalidateRect(panel,nullptr,TRUE);}
    void paint(HDC dc)override {auto&s=devices[device];auto l=layout::rgb_layout(s.effect>=2,device==0&&(s.effect==4),color_count()!=0);
        gdi_engine::fill(dc,{px(16),px(l.divider-104),px(602),px(l.divider-102)},dark_ui::line);}
    bool draw(const DRAWITEMSTRUCT&d)override {
        auto&s=devices[device];if(d.CtlID==3600){gdi_engine::paint_host_toggle(d,on);return true;}
        if(d.CtlID==3606){auto shaded=s.colors;
            const std::array<COLORREF,4> samples{RGB(185,40,91),RGB(105,81,203),RGB(35,140,174),RGB(57,183,109)};
            if(!color_count())shaded=samples;
            for(auto&c:shaded)c=on?RGB(GetRValue(c)*s.brightness/100,GetGValue(c)*s.brightness/100,GetBValue(c)*s.brightness/100):RGB(8,8,8);
            if(device==0)keyboard_preview(d,shaded,zone);else gdi_engine::paint_owner_item(d,[&](const DRAWITEMSTRUCT&i){gdi_engine::draw_rgb_aux_preview(i.hDC,i.rcItem,dpi,device,shaded[0]);});return true;}
        if(d.CtlID>=3620&&d.CtlID<3624){int i=d.CtlID-3620;auto text=L"Zona "+std::to_wstring(i+1);
            gdi_engine::paint_owner_item(d,[&](const DRAWITEMSTRUCT&item){gdi_engine::draw_color_swatch(item,s.colors[i],zone==i,text.c_str());});return true;}
        return false;}
    void changed(int id,int v)override {auto&s=devices[device];
        if(id==3600)on=!on;if(id==3602&&v>=0)s.effect=v;
        if(id==3603&&v>=0)s.brightness=device==0?v*25:v;if(id==3604&&v>=0)s.speed=v;if(id==3605&&v>=0)s.direction=v;
        if(id>=3620&&id<3624){zone=id-3620;auto c=s.colors[zone];auto chosen=gdi_engine::choose_color(panel,{GetRValue(c),GetGValue(c),GetBValue(c)});
            if(chosen)s.colors[zone]=RGB(chosen->r,chosen->g,chosen->b);}
        if(apply)apply(device,s,on);populate();}
    bool message(UINT m,WPARAM w,LPARAM l,LRESULT&r)override{
        if(m==WM_NOTIFY && l){auto h=reinterpret_cast<NMHDR*>(l);if(h->hwndFrom==tabs&&h->code==TCN_SELCHANGE){device=TabCtrl_GetCurSel(tabs);populate();r=0;return true;}}
        if(m==WM_COMMAND&&HIWORD(w)==EN_KILLFOCUS){int id=LOWORD(w);auto&s=devices[device];
            if(id==3610||id==3611){wchar_t b[8]{};GetWindowTextW(reinterpret_cast<HWND>(l),b,8);wchar_t*end{};long n=wcstol(b,&end,10);
                if(end&&end!=b&&!*end){if(id==3610&&n>=0&&n<=100)s.brightness=device==0?static_cast<int>((n+12)/25)*25:n;
                    if(id==3611&&n>=1&&n<=(device==0?9:5))s.speed=n;}}
            if(id>=3630&&id<3634){wchar_t b[7]{};GetWindowTextW(reinterpret_cast<HWND>(l),b,7);wchar_t*end{};auto c=wcstoul(b,&end,16);
                if(lstrlenW(b)==6&&end&&!*end)s.colors[id-3630]=RGB((c>>16)&255,(c>>8)&255,c&255);}
            if(id==3610||id==3611||(id>=3630&&id<3634)){if(apply)apply(device,s,on);populate();r=0;return true;}}
        return false;}
private:
    int color_count()const {auto effect=devices[device].effect;return effect==0||effect==1?(device==0?4:1):device==1&&effect==2?1:0;}
    HWND power{},tabs{},effect_label{},speed_label{},brightness_label{},direction_label{},effect{},speed{},brightness{},direction{},preview{},brightness_value{},speed_value{};
    std::array<HWND,4>pickers{},colors{};int device=0,zone=0;bool on=true;
};
}
