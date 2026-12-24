#pragma once

// Modelos de presentación. Un adaptador real implementa DataProvider sin tocar la interfaz.
namespace nexus::ui {
struct Snapshot {
    int cpu_load, cpu_temp, gpu_load, gpu_temp, vram_used_mb, memory_percent;
    int cpu_fan, gpu_fan, battery_percent, brightness, power_limit_w;
    bool on_ac, touchpad, lighting;
    int profile;
};

class DataProvider {
public:
    virtual ~DataProvider() = default;
    virtual Snapshot read() = 0;
    virtual void set_brightness(int percent) = 0;
    virtual void set_power_limit(int watts) = 0;
    virtual void set_fans(int percent) = 0;
    virtual void set_touchpad(bool enabled) = 0;
    virtual void set_lighting(bool enabled) = 0;
    virtual void set_profile(int index) = 0;
};
}
