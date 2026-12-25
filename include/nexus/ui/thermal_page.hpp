#pragma once
#include "native_page.hpp"
#include "thermal_builder.hpp"
#include "page_layout.hpp"
#include "cards.hpp"
#include <GDIHistory.hpp>
#include <GDIChart.hpp>
namespace nexus::ui {
class ThermalPage:public NativePage {
public:
    static constexpr int slot_id=740,name_id=741,interval_id=742,channel_id=743,save_id=744,toggle_id=745,quant_id=746,
        hyst_id=747,cpu_auto_id=748,gpu_auto_id=750,gear_id=751,gpu_channel_id=752,view_curve_id=753,view_history_id=754;
    HWND profile_label{},cpu_auto{},gpu_auto{},edit_label{},channel_cpu{},channel_gpu{},view_curve{},view_history{},gear{},
        slot{},name{},save{},toggle{},minutes{},hysteresis{},quant{},graph{};
    HFONT heading{};std::vector<HWND> options;
    struct Draft {gdi_engine::ThermalCurve cpu,gpu;unsigned seconds=5,hysteresis=2,quant=2;bool cpu_auto=false,gpu_auto=false;};
    std::array<Draft,4> profiles;
    std::function<void(unsigned,const Draft&)> saved;
    std::function<void(bool)> enabled;
    gdi_engine::TemperatureHistory* history{};
    int height()const override{return 473;}
    void create(HWND p,HFONT f,int d){create_host(p,f,d,36);heading=f;
        for(auto &draft:profiles){draft.cpu.count=7;draft.cpu.points={{{30,40},{40,45},{50,55},{60,70},{70,85},{80,100},{100,100}}};draft.gpu=draft.cpu;}
        build_thermal(*this);graph=thermal_editor(panel,755,font,profiles[0].cpu,profiles[0].gpu);
        if(!graph)throw std::runtime_error("Thermal graph");
        for(auto t:{L"1. Silencioso",L"2. Equilibrado",L"3. Gaming",L"4. Intensivo"})NativePage::append(slot,t);
        select(slot,0);load();layout_options();}
    HWND add(const wchar_t*cls,const wchar_t*t,DWORD style,int x,int y,int w,int h,int id=0){return NativePage::add(
        lstrcmpiW(cls,L"BUTTON")==0?gdi_engine::NativeHostKind::Button:lstrcmpiW(cls,L"EDIT")==0?gdi_engine::NativeHostKind::Edit:
        lstrcmpiW(cls,L"COMBOBOX")==0?gdi_engine::NativeHostKind::Dropdown:gdi_engine::NativeHostKind::Label,t,style,x,y,w,h,id);}
    int text_width(const wchar_t*t)const{auto dc=GetDC(panel);auto old=SelectObject(dc,font);SIZE s{};GetTextExtentPoint32W(dc,t,lstrlenW(t),&s);
        SelectObject(dc,old);ReleaseDC(panel,dc);return MulDiv(s.cx,96,dpi)+1;}
    static void append(HWND h,const std::wstring&s){NativePage::append(h,s.c_str());}
    void layout_options(){for(auto h:options)ShowWindow(h,expanded?SW_SHOW:SW_HIDE);ShowWindow(name,SW_HIDE);
        auto y=layout::thermal_graph_top(expanded);gdi_engine::place(graph,px(16),px(y),px(586),px(473-y-6));
        InvalidateRect(panel,nullptr,FALSE);}
    void load(){auto &p=profiles[index];set(profile_label,profile_names[index]);
        select(minutes,static_cast<int>(std::find(thermal_choices::intervals.begin(),thermal_choices::intervals.end(),p.seconds)-thermal_choices::intervals.begin()));
        select(hysteresis,p.hysteresis-1);select(quant,static_cast<int>(std::find(thermal_choices::quantizers.begin(),thermal_choices::quantizers.end(),p.quant)-thermal_choices::quantizers.begin()));
        gdi_engine::set_curve_editor(graph,p.cpu,p.gpu,gpu_selected,(p.cpu_auto?0:1)|(p.gpu_auto?0:2));gdi_engine::set_curve_editor_editable(graph,!running);InvalidateRect(panel,nullptr,TRUE);}
    bool draw(const DRAWITEMSTRUCT&d)override {if(d.CtlID==748||d.CtlID==750){gdi_engine::paint_host_toggle(d,d.CtlID==748?profiles[index].cpu_auto:profiles[index].gpu_auto);return true;}
        if(d.CtlID==743||d.CtlID==752||d.CtlID==753||d.CtlID==754||d.CtlID==751){
            gdi_engine::ActionPresentation p;p.show_text=false;p.show_icon=true;p.layout.icon_size=18;
            p.custom_glyph=d.CtlID==751?gdi_engine::Glyph::Wrench:d.CtlID==754?gdi_engine::Glyph::Activity:gdi_engine::Glyph::Count;
            if(d.CtlID==743)p.painter=gdi_engine::predator_action_icon<dark_ui::PG::PowerCpu>;
            if(d.CtlID==752)p.painter=gdi_engine::predator_action_icon<dark_ui::PG::PowerGpu>;
            if(d.CtlID==753)p.painter=gdi_engine::predator_action_icon<dark_ui::PG::CoolingThermal>;
            p.selected=d.CtlID==751?expanded:d.CtlID==754?history_view:d.CtlID==753?!history_view:d.CtlID==752?gpu_selected:!gpu_selected;
            gdi_engine::paint_owner_item(d,[&](const DRAWITEMSTRUCT&i){gdi_engine::paint_action_button(i,dark_ui::theme,font,p);});return true;}return false;}
    void changed(int id,int v)override {auto &p=profiles[index];
        if(id==751){expanded=!expanded;layout_options();return;}
        if(id==740&&v>=0&&v<4){index=v;load();return;}
        if(id==748)p.cpu_auto=!p.cpu_auto;if(id==750)p.gpu_auto=!p.gpu_auto;
        if(id==743||id==752)gpu_selected=id==752;
        if(id==742&&v>=0&&v<16)p.seconds=thermal_choices::intervals[v];
        if(id==747&&v>=0&&v<5)p.hysteresis=v+1;
        if(id==746&&v>=0&&v<4)p.quant=thermal_choices::quantizers[v];
        if(id==744){if(saved)saved(index,p);}
        if(id==745){if(enabled)enabled(!running);running=!running;set(toggle,running?L"Detener":L"Iniciar");}
        if(id==753||id==754){history_view=id==754;gdi_engine::set_curve_editor_alternate(graph,history_view?paint_history:nullptr,this);}
        load();}
    bool message(UINT m,WPARAM w,LPARAM,LRESULT&r)override{if(m==WM_COMMAND&&LOWORD(w)==name_id&&HIWORD(w)==EN_KILLFOCUS){finish_name(true);r=0;return true;}if(m==WM_COMMAND&&HIWORD(w)==gdi_engine::GDI_ENGINE_CURVE_CHANGED){
        gdi_engine::get_curve_editor(graph,profiles[index].cpu,profiles[index].gpu);r=0;return true;}return false;}
    std::array<std::wstring,4> profile_names{L"Silencioso",L"Equilibrado",L"Gaming",L"Intensivo"};
    void finish_name(bool accept){
        if(accept){wchar_t text[33]{};GetWindowTextW(name,text,33);if(*text)profile_names[index]=text;}
        SendMessageW(slot,CB_RESETCONTENT,0,0);for(unsigned i=0;i<4;++i)append(slot,std::to_wstring(i+1)+L". "+profile_names[i]);
        select(slot,index);ShowWindow(name,SW_HIDE);ShowWindow(slot,expanded?SW_SHOW:SW_HIDE);load();
    }
    static LRESULT CALLBACK rename_proc(HWND h,UINT m,WPARAM w,LPARAM l,UINT_PTR id,DWORD_PTR context){
        auto self=reinterpret_cast<ThermalPage*>(context);
        if(m==WM_NCDESTROY)RemoveWindowSubclass(h,rename_proc,id);
        else if(m==WM_KEYDOWN&&(w==VK_RETURN||w==VK_ESCAPE)){self->finish_name(w==VK_RETURN);return 0;}
        return DefSubclassProc(h,m,w,l);
    }
    static LRESULT CALLBACK slot_proc(HWND h,UINT m,WPARAM w,LPARAM l,UINT_PTR id,DWORD_PTR context){
        auto self=reinterpret_cast<ThermalPage*>(context);
        if(m==WM_NCDESTROY)RemoveWindowSubclass(h,slot_proc,id);
        else if(m==WM_CONTEXTMENU&&!self->running){POINT point{GET_X_LPARAM(l),GET_Y_LPARAM(l)};
            if(point.x==-1&&point.y==-1){RECT r{};GetWindowRect(h,&r);point={r.left,r.bottom};}
            const gdi_engine::PopupItem rows[]={{1,L"Renombrar perfil"}};
            if(gdi_engine::popup_context_menu(h,point,rows,1)==1){set(self->name,self->profile_names[self->index]);
                ShowWindow(self->slot,SW_HIDE);ShowWindow(self->name,SW_SHOW);SetFocus(self->name);SendMessageW(self->name,EM_SETSEL,0,-1);}return 0;}
        return DefSubclassProc(h,m,w,l);
    }
private:
    unsigned index=0;bool expanded=false,gpu_selected=false,history_view=false,running=false;
    static void paint_history(HDC dc,RECT r,unsigned dpi,HFONT f,const gdi_engine::Theme&t,void* context)noexcept{
        auto self=static_cast<ThermalPage*>(context);if(self->history)gdi_engine::temperature_chart(dc,r,dpi,f,t,*self->history,GetTickCount64());}
};
}
