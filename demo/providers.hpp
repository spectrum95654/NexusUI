#pragma once
#include <windows.h>
#include <array>
#include <cstdint>
#include <string>
#include <vector>
#include <algorithm>
namespace simulated {
using Guid=std::array<std::uint8_t,16>;
struct AudioValue {std::wstring id,name,path,stable;int volume=-1;bool muted=false,stale=false;};
struct SpatialFormat {Guid id{};std::wstring name;};
struct Spatial {std::wstring endpoint=L"demo.audio",status;std::vector<SpatialFormat>formats{{{},L"Desactivado"},{{1},L"Windows Sonic (simulado)"}};
    Guid selected{};bool readable=true,writable=true;};
struct AudioSnapshot {std::vector<AudioValue>sessions{{L"demo.browser",L"Navegador",L"",L"browser",60},{L"demo.music",L"Reproductor",L"",L"player",45},{L"demo.system",L"Sonidos del sistema",L"",L"system",80}};
    int microphone=70;bool error=false;Spatial spatial;unsigned spatial_completed=0;std::wstring spatial_error,visual_endpoint=L"demo.audio";};
struct AudioCommand {std::wstring id;int value;bool mute=false;unsigned spatial_request=0;Guid target{};};
class AudioWorker {
    HWND receiver{};AudioSnapshot data;
public:
    void initial(){}
    void attach(HWND h){receiver=h;}
    void detach(){receiver=nullptr;}
    AudioSnapshot snapshot(){return data;}
    void command(AudioCommand c){if(c.spatial_request){data.spatial.selected=c.target;data.spatial_completed=c.spatial_request;}
        else if(c.id.empty())data.microphone=std::clamp(c.value,0,100);
        else for(auto&s:data.sessions)if(s.id==c.id){if(c.mute)s.muted=c.value!=0;else s.volume=std::clamp(c.value,0,100);}
        if(receiver)PostMessageW(receiver,WM_APP+195,0,0);}
};
struct AudioProvider {using Worker=AudioWorker;using Snapshot=AudioSnapshot;using Value=AudioValue;};
struct DeviceItem {std::wstring key,title,detail,port,manufacturer,driver,instance;};
struct DeviceCategory {const wchar_t*title;std::vector<DeviceItem>items;};
class DeviceProvider {
public:
    using Item=DeviceItem;using Category=DeviceCategory;
    void start(HWND){}
    void stop(){}
    void read(std::vector<Category>&groups,std::wstring&name,std::wstring&ip,std::wstring&rx,std::wstring&tx){
        for(auto&g:groups)g.items.clear();
        groups[0].items.push_back({L"demo.com",L"Puerto de comunicaciones",L"Conectado",L"COM3",L"Proveedor simulado",L"1.0",L"DEMO\\COM3"});
        groups[1].items.push_back({L"demo.usb",L"Ratón USB",L"Conectado",L"USB 3.0",L"Proveedor simulado",L"1.0",L"DEMO\\MOUSE"});
        groups[2].items.push_back({L"demo.bt",L"Auriculares Bluetooth",L"Conectados"});
        groups[3].items.push_back({L"demo.display",L"Pantalla integrada",L"2560 × 1600 · 240 Hz"});
        groups[4].items.push_back({L"demo.sound",L"Altavoces",L"Salida de audio"});
        groups[5].items.push_back({L"demo.wifi",L"Adaptador Wi-Fi",L"Conectado"});
        groups[6].items.push_back({L"demo.ssd",L"SSD NVMe",L"2 TB"});
        name=L"Wi-Fi";ip=L"192.0.2.10";rx=L"150 Mb/s";tx=L"50 Mb/s";
    }
};
}
