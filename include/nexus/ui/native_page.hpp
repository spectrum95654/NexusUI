#pragma once
#include "dark_ui.hpp"
#include <GDIPopup.hpp>
#include <functional>
#include <cwchar>
#include <cstdlib>
#include <stdexcept>
#include <vector>
namespace nexus::ui {
inline constexpr UINT page_layout_message=WM_APP+430;
class NativePage {
public:
    HWND panel{},parent{};
    HFONT font{},values{};
    int dpi=96;
    virtual ~NativePage(){if(panel && IsWindow(panel)) DestroyWindow(panel);if(values)DeleteObject(values);}
    NativePage()=default;
    NativePage(const NativePage&)=delete;
    NativePage& operator=(const NativePage&)=delete;
    int px(int v)const {return MulDiv(v,dpi,96);}
    virtual int height()const {return 350;}
    virtual void refresh(){}
    virtual void changed(int,int){}
    virtual void paint(HDC){}
    virtual bool draw(const DRAWITEMSTRUCT&){return false;}
    virtual bool message(UINT,WPARAM,LPARAM,LRESULT&){return false;}
    void create_host(HWND p,HFONT f,int d,int top=104) {
        parent=p;font=f;dpi=d;
        values=gdi_engine::create_font(d, dark_ui::value_px);
        if(!values)throw std::runtime_error("Page font");
        WNDCLASSW wc{};wc.hInstance=GetModuleHandleW(nullptr);wc.lpfnWndProc=procedure;
        wc.hCursor=LoadCursorW(nullptr,IDC_ARROW);wc.lpszClassName=L"NexusUI.NativePage";
        if(!RegisterClassW(&wc) && GetLastError()!=ERROR_CLASS_ALREADY_EXISTS)throw std::runtime_error("Page class");
        panel=CreateWindowExW(WS_EX_CONTROLPARENT,wc.lpszClassName,L"",WS_CHILD|WS_CLIPCHILDREN|WS_CLIPSIBLINGS,
            0,px(top),px(618),px(height()),p,nullptr,wc.hInstance,this);
        if(!panel)throw std::runtime_error("Page window");
        // Inherit the active theme from the notebook, including later theme changes.
    }
    HWND add(gdi_engine::NativeHostKind kind,const wchar_t* text,DWORD style,int x,int y,int w,int h,int id=0) {
        auto c=gdi_engine::create_native_control(0,kind,text,WS_CHILD|WS_VISIBLE|WS_CLIPSIBLINGS|style,
            px(x),px(y),px(w),px(h),panel,reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)),
            GetModuleHandleW(nullptr),nullptr,dark_ui::theme);
        if(!c)throw std::runtime_error("Page control");
        if(kind==gdi_engine::NativeHostKind::Button)gdi_engine::attach_native_control(c,L"BUTTON",style);
        if(kind==gdi_engine::NativeHostKind::Edit)gdi_engine::attach_native_control(c,L"EDIT",style);
        SendMessageW(c,WM_SETFONT,reinterpret_cast<WPARAM>(font),TRUE);return c;
    }
    HWND label(const wchar_t*t,int x,int y,int w,int h=20,DWORD style=0){return add(gdi_engine::NativeHostKind::Label,t,style,x,y,w,h);}
    HWND combo(int id,int x,int y,int w){return add(gdi_engine::NativeHostKind::Dropdown,L"",CBS_DROPDOWNLIST|WS_TABSTOP,x,y,w,30,id);}
    HWND button(const wchar_t*t,int id,int x,int y,int w,gdi_engine::Glyph glyph=gdi_engine::Glyph::Count,
                gdi_engine::ActionIconPainter painter=nullptr,int h=30,bool icon_only=false) {
        gdi_engine::ActionPresentation p;p.custom_glyph=glyph;p.painter=painter;
        p.show_icon=glyph!=gdi_engine::Glyph::Count||painter;p.show_text=!icon_only;
        p.layout.icon_size=18;p.layout.padding=4;
        auto c=gdi_engine::create_action_button(panel,id,t,p);
        if(!c)throw std::runtime_error("Page action");
        gdi_engine::place(c,px(x),px(y),px(w),px(h));SendMessageW(c,WM_SETFONT,reinterpret_cast<WPARAM>(font),TRUE);
        gdi_engine::set_gdi_engine_tooltip(c,t);return c;
    }
    HWND progress(int id,int x,int y,int w,int h,bool green=false) {
        gdi_engine::ProgressOptions o;o.label=gdi_engine::ProgressLabel::Hidden;
        if(green)o.status=gdi_engine::ProgressStatus::Success;
        auto c=gdi_engine::create_progress(panel,id,0,100,0,o);
        if(!c)throw std::runtime_error("Page progress");gdi_engine::place(c,px(x),px(y),px(w),px(h));return c;
    }
    static void append(HWND h,const wchar_t*t){SendMessageW(h,CB_ADDSTRING,0,reinterpret_cast<LPARAM>(t));}
    static void select(HWND h,int n){SendMessageW(h,CB_SETCURSEL,n,0);}
    static int selected(HWND h){return static_cast<int>(SendMessageW(h,CB_GETCURSEL,0,0));}
    static void set(HWND h,const std::wstring&t){gdi_engine::set_native_text(h,t.c_str());}
    void resized(){if(panel)SetWindowPos(panel,nullptr,0,0,px(618),px(height()),SWP_NOMOVE|SWP_NOZORDER|SWP_NOACTIVATE);
        SendMessageW(parent,page_layout_message,0,0);InvalidateRect(panel,nullptr,FALSE);}
private:
    static LRESULT CALLBACK procedure(HWND h,UINT m,WPARAM w,LPARAM l) {
        if(m==WM_NCCREATE)SetWindowLongPtrW(h,GWLP_USERDATA,reinterpret_cast<LONG_PTR>(reinterpret_cast<CREATESTRUCTW*>(l)->lpCreateParams));
        auto s=reinterpret_cast<NativePage*>(GetWindowLongPtrW(h,GWLP_USERDATA));
        if(!s)return DefWindowProcW(h,m,w,l);
        try {
            LRESULT r{};if(s->message(m,w,l,r))return r;
            if(m==WM_PAINT){
                gdi_engine::PaintScope p(h);
                gdi_engine::paint_frame(h,p.dc(),[&](HDC dc){
                    RECT area{};
                    GetClientRect(h,&area);
                    gdi_engine::fill(dc,area,dark_ui::bg);
                    s->paint(dc);
                });
                return 0;
            }
            if(m==WM_ERASEBKGND)return 1;
            if(m==WM_CTLCOLORSTATIC||m==WM_CTLCOLOREDIT||m==WM_CTLCOLORLISTBOX||m==WM_CTLCOLORBTN)return dark_ui::colors(m,w,l);
            if(m==WM_DRAWITEM && l && s->draw(*reinterpret_cast<DRAWITEMSTRUCT*>(l)))return TRUE;
            if(m==WM_HSCROLL){s->changed(GetDlgCtrlID(reinterpret_cast<HWND>(l)),gdi_engine::slider_value(reinterpret_cast<HWND>(l)));return 0;}
            if(m==WM_COMMAND){if(HIWORD(w)==BN_CLICKED)s->changed(LOWORD(w),-1);
                else if(HIWORD(w)==CBN_SELCHANGE)s->changed(LOWORD(w),selected(reinterpret_cast<HWND>(l)));return 0;}
        } catch(const std::exception&){ui_error(s->parent);}
        if(m==WM_NCDESTROY){s->panel=nullptr;if(s->values){DeleteObject(s->values);s->values=nullptr;}}
        return DefWindowProcW(h,m,w,l);
    }
    static void ui_error(HWND h){SendMessageW(h,WM_APP+27,0,reinterpret_cast<LPARAM>(L"No se pudo completar la operación."));}
};
}
