#pragma once
#include "native_page.hpp"
#include "page_layout.hpp"
#include "module_tile.hpp"
#include "about.hpp"
#include "windows_theme.hpp"
#include <GDIWindow.hpp>
#include <GDIList.hpp>
#include <algorithm>
namespace nexus::ui {
// The application chooses the sections and attaches providers. No hardware discovery.
class Notebook {
public:
    struct Section {
        std::wstring title;
        int icon;
        HWND pane{};
        std::function<int()> height;
        std::function<void(bool)> visible;
        std::function<void()> refresh;
        std::function<void()> create;
        unsigned poll_ms=1000;
    };
    std::vector<Section> sections;
    std::function<void()> closing;
    std::function<void()> display_changed;
    int *session_page=nullptr; // Borrowed, process lifetime. Never persisted.
    std::function<bool(bool)> change_theme=windows_theme::write;
    std::function<bool()> dismiss_on_blur;
    gdi_engine::ActionIconPainter about_emblem=nullptr;
    HWND handle()const{return window_;}
    HFONT font()const{return font_;}
    int dpi()const{return dpi_;}
    int current()const{return selected_;}
    bool is_open()const{return window_ && IsWindow(window_);}
    ~Notebook(){close();if(font_)DeleteObject(font_);}
    bool open(HINSTANCE instance,const wchar_t* title) {
        if(sections.empty()||sections.size()>6)return false;
        title_=title;
        WNDCLASSW wc{};wc.hInstance=instance;wc.lpfnWndProc=procedure;wc.lpszClassName=L"NexusUI.Notebook";
        wc.hCursor=LoadCursorW(nullptr,IDC_ARROW);wc.hIcon=LoadIconW(instance,MAKEINTRESOURCEW(101));if(!wc.hIcon)wc.hIcon=LoadIconW(nullptr,IDI_APPLICATION);
        if(!RegisterClassW(&wc) && GetLastError()!=ERROR_CLASS_ALREADY_EXISTS)return false;
        if(!CreateWindowExW(WS_EX_TOOLWINDOW|WS_EX_TOPMOST,wc.lpszClassName,title,WS_POPUP|WS_BORDER|WS_CLIPCHILDREN,
            CW_USEDEFAULT,CW_USEDEFAULT,618,450,nullptr,nullptr,instance,this))return false;
        dpi_=static_cast<int>(GetDpiForWindow(window_));dark_=gdi_engine::system_prefers_dark();theme();
        font_=gdi_engine::create_font(dpi_,dark_ui::text_px);if(!font_){close();return false;}
        gdi_engine::HeaderButton buttons[]={
            {900,L"Tema",gdi_engine::HeaderCommand::Action,[](HDC dc,RECT r,COLORREF ink,COLORREF paper,void* p){
                auto s=static_cast<Notebook*>(p);gdi_engine::draw_list_glyph(dc,s->dark_?gdi_engine::ListGlyph::Sun:gdi_engine::ListGlyph::Moon,r,ink,paper);},this},
            {901,L"Información",gdi_engine::HeaderCommand::Action,[](HDC dc,RECT r,COLORREF ink,COLORREF paper,void*){
                gdi_engine::predator_action_icon<dark_ui::PG::ActionInfo>(dc,r,ink,paper);}},
            {0,L"Cerrar",gdi_engine::HeaderCommand::Close}};
        gdi_engine::HeaderConfig cfg;cfg.title=title_.c_str();cfg.buttons=buttons;cfg.count=3;cfg.dark=dark_;
        cfg.icon=wc.hIcon;if(!header_.create(window_,cfg)){close();return false;}
        for(unsigned i=0;i<sections.size();++i){
            auto c=CreateWindowW(L"BUTTON",sections[i].title.c_str(),WS_CHILD|WS_VISIBLE|BS_OWNERDRAW|WS_TABSTOP,
                0,0,0,0,window_,reinterpret_cast<HMENU>(static_cast<INT_PTR>(100+i)),instance,nullptr);
            if(!c){close();return false;}SendMessageW(c,WM_SETFONT,reinterpret_cast<WPARAM>(font_),FALSE);tiles_.push_back(c);
        }
        fit();return true;
    }
    void attach(unsigned index,NativePage& page,std::function<void(bool)> visible={}) {
        auto &s=sections.at(index);s.pane=page.panel;s.height=[&page]{return page.height();};
        s.refresh=[&page]{page.refresh();};s.visible=std::move(visible);ShowWindow(page.panel,SW_HIDE);
    }
    void attach(unsigned index,HWND pane,int height,std::function<void(bool)> visible) {
        auto &s=sections.at(index);s.pane=pane;s.height=[height]{return height;};s.visible=std::move(visible);
        ShowWindow(pane,SW_HIDE);
    }
    void show(){if(!is_open())return;if(!IsWindowVisible(window_)){select(session_page && *session_page>=0 && *session_page<static_cast<int>(sections.size())?*session_page:0);ShowWindow(window_,SW_SHOW);
            refresh();SetTimer(window_,1,1000,nullptr);}else ShowWindow(window_,SW_RESTORE);SetForegroundWindow(window_);}
    void close(){if(is_open())DestroyWindow(window_);}
    bool translate(MSG&m){
        if(!is_open() || (m.hwnd!=window_&&!IsChild(window_,m.hwnd)))return false;
        if(m.message==WM_KEYDOWN && m.wParam==VK_ESCAPE){
            PostMessageW(window_,WM_CLOSE,0,0);
            return true;
        }
        gdi_engine::update_focus_input(m);
        const bool handled=IsDialogMessageW(window_,&m)!=FALSE;
        if(is_open() && m.message==WM_KEYDOWN && m.wParam==VK_TAB){
            HWND focus=GetFocus();
            if(focus && sections[selected_].pane && IsChild(sections[selected_].pane,focus)){
                RECT r{},client{};GetWindowRect(focus,&r);GetClientRect(window_,&client);
                MapWindowPoints(nullptr,window_,reinterpret_cast<POINT*>(&r),2);
                int top=MulDiv(layout::panel_top,dpi_,96);
                if(r.top<top)scroll(scroll_+r.top-top);
                else if(r.bottom>client.bottom)scroll(scroll_+r.bottom-client.bottom);
            }
        }
        return handled;
    }
    void refresh(){if(!is_open()||IsIconic(window_))return;
        refresh_clock();
        if(sections[selected_].refresh)sections[selected_].refresh();
        next_poll_=GetTickCount64()+sections[selected_].poll_ms;
    }
    void refresh_clock(){
        SYSTEMTIME time{};GetLocalTime(&time);wchar_t t[6]{};swprintf_s(t,L"%02u:%02u",time.wHour,time.wMinute);header_.set_right_text(t,48);}
    void fit(){if(!is_open())return;
        int height=104+(selected_<static_cast<int>(sections.size())&&sections[selected_].height?sections[selected_].height():350);
        RECT bounds{},client{};GetWindowRect(window_,&bounds);GetClientRect(window_,&client);
        const int nonclient_h=static_cast<int>(bounds.bottom-bounds.top-client.bottom);
        MONITORINFO monitor{sizeof(monitor)};
        if(!GetMonitorInfoW(MonitorFromWindow(window_,MONITOR_DEFAULTTONEAREST),&monitor))return;
        const int desired=MulDiv(height,dpi_,96);
        const int gap=MulDiv(layout::edge_margin,dpi_,96);
        const int maxh=(std::max)(1,static_cast<int>(monitor.rcWork.bottom-monitor.rcWork.top)-2*gap);
        const int h=(std::min)(desired+nonclient_h,maxh);
        const bool scrolling=h<desired+nonclient_h;
        ShowScrollBar(window_,SB_VERT,scrolling);
        if(!scrolling)scroll_=0;
        GetWindowRect(window_,&bounds);
        GetClientRect(window_,&client);
        const int w=MulDiv(layout::width,dpi_,96)+static_cast<int>(bounds.right-bounds.left-client.right);
        const int x=layout::anchored_edge(monitor.rcWork.left,monitor.rcWork.right,w,gap);
        const int y=layout::anchored_edge(monitor.rcWork.top,monitor.rcWork.bottom,h,gap);
        SetWindowPos(window_,HWND_TOPMOST,x,y,w,h,SWP_NOACTIVATE);
        const int viewport=(std::max)(1,h-nonclient_h-MulDiv(104,dpi_,96)),content=(std::max)(1,desired-MulDiv(104,dpi_,96));
        scroll_=(std::max)(0,(std::min)(scroll_,content-viewport));
        SCROLLINFO info{sizeof(info),SIF_RANGE|SIF_PAGE|SIF_POS};info.nMax=content-1;info.nPage=viewport;info.nPos=scroll_;
        if(scrolling)SetScrollInfo(window_,SB_VERT,&info,TRUE);
        place_pane();
        header_.place(MulDiv(618,dpi_,96),dpi_);
        const int count=static_cast<int>(tiles_.size());
        for(int i=0;i<count;++i){
            const int x=MulDiv(16+588*i/count,dpi_,96);
            const int right=MulDiv(14+588*(i+1)/count,dpi_,96);
            MoveWindow(tiles_[i],x,MulDiv(32,dpi_,96),right-x,MulDiv(66,dpi_,96),TRUE);
        }
    }
private:
    HWND window_{};HFONT font_{};int dpi_=96,selected_=0,scroll_=0;bool dark_=false;
    static constexpr UINT check_focus=WM_APP+431;
    bool armed_=false,pending_=false,active_=false;
    ULONGLONG next_poll_=0;
    std::wstring context_,notice_;
    int priority_=0;
    void status(UINT message,const wchar_t* value){
        using Kind=gdi_engine::NoticeKind;
        std::wstring str=value?value:L"";
        if(message==WM_APP+117){
            context_=str;
            if(!priority_)header_.set_status(Kind::Info,context_.c_str());
            return;
        }
        int rank=str.empty()?0:str.find(L"Error")!=str.npos?4:
            str.find(L"No se")!=str.npos||str.find(L"denegó")!=str.npos?3:
            str.find(L"aplicad")!=str.npos||str.find(L"guardad")!=str.npos?2:1;
        if(rank && rank<priority_)return;
        KillTimer(window_,2);priority_=rank;notice_=str;
        header_.set_status(rank==4?Kind::Error:rank==3?Kind::Warning:rank==2?Kind::Success:Kind::Info,
            rank?notice_.c_str():context_.c_str());
        if(rank)SetTimer(window_,2,4500,nullptr);
    }
    bool can_dismiss()const{
        return armed_ && IsWindowVisible(window_) && IsWindowEnabled(window_) &&
            (!dismiss_on_blur || dismiss_on_blur());
    }
    std::wstring title_;std::vector<HWND> tiles_;gdi_engine::WindowHeader header_;
    void place_pane(){if(selected_>=static_cast<int>(sections.size()))return;auto pane=sections[selected_].pane;if(!pane)return;
        SetWindowPos(pane,nullptr,0,MulDiv(104,dpi_,96)-scroll_,0,0,SWP_NOSIZE|SWP_NOZORDER|SWP_NOACTIVATE);
        if(scroll_){RECT r{};GetClientRect(pane,&r);auto region=CreateRectRgn(0,scroll_,r.right,r.bottom);
            if(region&&!SetWindowRgn(pane,region,TRUE))DeleteObject(region);}else SetWindowRgn(pane,nullptr,TRUE);}
    void scroll(int position){SCROLLINFO info{sizeof(info),SIF_ALL};GetScrollInfo(window_,SB_VERT,&info);
        scroll_=(std::max)(0,(std::min)(position,info.nMax-static_cast<int>(info.nPage)+1));info.fMask=SIF_POS;info.nPos=scroll_;SetScrollInfo(window_,SB_VERT,&info,TRUE);place_pane();}
    void theme(){dark_ui::set_theme(dark_);gdi_engine::set_window_theme(window_,dark_);gdi_engine::set_container_background(window_,dark_ui::bg);
        gdi_engine::apply_window_frame(window_,dark_);header_.set_dark(dark_);RedrawWindow(window_,nullptr,nullptr,RDW_INVALIDATE|RDW_ERASE|RDW_ALLCHILDREN);}
    void select(int n){if(n<0||n>=static_cast<int>(sections.size()))return;
        if(active_&&selected_==n)return;
        if(!sections[n].pane&&sections[n].create)sections[n].create();
        if(!sections[n].pane)throw std::runtime_error("Missing page");
        if(active_&&sections[selected_].visible)sections[selected_].visible(false);
        active_=true;
        if(session_page)*session_page=n;
        context_.clear();status(WM_APP+27,L"");
        selected_=n;scroll_=0;
        for(unsigned i=0;i<sections.size();++i)if(sections[i].pane)ShowWindow(sections[i].pane,static_cast<int>(i)==n?SW_SHOW:SW_HIDE);
        if(sections[n].visible)sections[n].visible(true);
        fit();refresh();
        RedrawWindow(window_,nullptr,nullptr,RDW_INVALIDATE|RDW_ERASE|RDW_ALLCHILDREN);
    }
    static LRESULT CALLBACK procedure(HWND h,UINT m,WPARAM w,LPARAM l){
        if(m==WM_NCCREATE){auto s=static_cast<Notebook*>(reinterpret_cast<CREATESTRUCTW*>(l)->lpCreateParams);s->window_=h;SetWindowLongPtrW(h,GWLP_USERDATA,reinterpret_cast<LONG_PTR>(s));}
        auto s=reinterpret_cast<Notebook*>(GetWindowLongPtrW(h,GWLP_USERDATA));if(!s)return DefWindowProcW(h,m,w,l);
        LRESULT r{};if(gdi_engine::window_frame_message(h,m,w,l,r))return m==WM_NCHITTEST&&r==HTCAPTION?HTCLIENT:r;
        try {
            if((m==WM_NCLBUTTONDOWN&&w==HTCAPTION)||(m==WM_SYSCOMMAND&&(w&0xfff0)==SC_MOVE))return 0;
            if(m==WM_ACTIVATE && LOWORD(w)!=WA_INACTIVE)s->armed_=true;
            if((m==WM_ACTIVATE && LOWORD(w)==WA_INACTIVE)||(m==WM_ACTIVATEAPP&&!w)){
                if(!s->pending_&&s->can_dismiss())s->pending_=PostMessageW(h,check_focus,0,0)!=FALSE;
            }
            if(m==check_focus){
                s->pending_=false;
                if(s->can_dismiss() && GetAncestor(GetForegroundWindow(),GA_ROOTOWNER)!=h)
                    SendMessageW(h,WM_CLOSE,0,0);
                return 0;
            }
            if(m==WM_COMMAND && HIWORD(w)==BN_CLICKED){unsigned id=LOWORD(w);
                if(id>=100&&id<100+s->sections.size()){s->select(id-100);return 0;}
                if(id==900){if(!s->change_theme||s->change_theme(!s->dark_)){s->dark_=!s->dark_;s->theme();}
                    else s->header_.set_status(gdi_engine::NoticeKind::Warning,L"No se pudo cambiar el tema de Windows");return 0;}
                if(id==901){
                    using Line=gdi_engine::AboutLine;
                    const Line lines[]={{L"Control integral. Eficiencia nativa.",14,Line::Tone::Accent},
                        {L"Desarrollado por Abel Elias Ledo Amachi"},
                        {L"C++ nativo · Win32 · x64 · GDIEngine"},
                        {L"a.ledo.amachi@gmail.com"},
                        {L"Proyecto independiente, no afiliado a Acer.",11,Line::Tone::Muted}};
                    gdi_engine::AboutConfig cfg;
                    cfg.title=s->title_.c_str();cfg.lines=lines;cfg.count=5;cfg.width=373;
                    cfg.emblem=s->about_emblem;
                    show_about(s->header_.button(1),cfg);return 0;
                }
            }
            if(m==WM_DRAWITEM && l){auto &d=*reinterpret_cast<DRAWITEMSTRUCT*>(l);unsigned i=d.CtlID-100;
                if(i<s->sections.size()){draw_module_tile(d,s->sections[i].icon,static_cast<int>(i)==s->selected_);return TRUE;}}
            if(m==page_layout_message){
                s->fit();
                RedrawWindow(h,nullptr,nullptr,RDW_INVALIDATE|RDW_ERASE|RDW_ALLCHILDREN);
                return 0;
            }
            if(m==WM_APP+27||m==WM_APP+117){s->status(m,reinterpret_cast<const wchar_t*>(l));return 0;}
            if(m==WM_TIMER && w==2){s->status(WM_APP+27,L"");return 0;}
            if(m==WM_TIMER && w==1){
                if(s->sections[s->selected_].poll_ms && GetTickCount64()>=s->next_poll_)s->refresh();
                else s->refresh_clock();
                return 0;
            }
            if(m==WM_TIMECHANGE){s->refresh_clock();return 0;}
            if(m==WM_DISPLAYCHANGE){if(s->display_changed)s->display_changed();s->fit();if(s->active_)s->refresh();return 0;}
            if(m==WM_POWERBROADCAST && w==PBT_APMSUSPEND){PostMessageW(h,WM_CLOSE,0,0);return TRUE;}
            if(m==WM_VSCROLL){SCROLLINFO info{sizeof(info),SIF_ALL};GetScrollInfo(h,SB_VERT,&info);int pos=s->scroll_;
                switch(LOWORD(w)){case SB_LINEUP:pos-=32;break;case SB_LINEDOWN:pos+=32;break;
                case SB_PAGEUP:pos-=info.nPage;break;case SB_PAGEDOWN:pos+=info.nPage;break;
                case SB_THUMBTRACK:case SB_THUMBPOSITION:pos=info.nTrackPos;break;case SB_TOP:pos=0;break;case SB_BOTTOM:pos=info.nMax;break;}
                s->scroll(pos);return 0;}
            if(m==WM_MOUSEWHEEL){s->scroll(s->scroll_-GET_WHEEL_DELTA_WPARAM(w)/WHEEL_DELTA*48);return 0;}
            if(m==WM_SIZE){if(w==SIZE_MINIMIZED)KillTimer(h,1);else if(IsWindowVisible(h))SetTimer(h,1,1000,nullptr);return 0;}
            if(m==WM_SHOWWINDOW&&!w)KillTimer(h,1);
            if(m==WM_SETTINGCHANGE){s->dark_=gdi_engine::system_prefers_dark();s->theme();return 0;}
            if(m==WM_ERASEBKGND){gdi_engine::erase_host_background(h,reinterpret_cast<HDC>(w),dark_ui::bg);return 1;}
            if(m==WM_DESTROY){if(s->sections[s->selected_].visible)s->sections[s->selected_].visible(false);if(s->closing)s->closing();}
            if(m==WM_NCDESTROY){s->window_=nullptr;s->tiles_.clear();}
        }catch(...){s->header_.set_status(gdi_engine::NoticeKind::Warning,L"No se pudo completar la operación.");}
        return DefWindowProcW(h,m,w,l);
    }
};
}
