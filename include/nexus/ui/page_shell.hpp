#pragma once
#include <windows.h>
#include <functional>
#include <string>
#include <vector>

// Ventana de páginas compartida: navegación, un texto y controles por página.
// Sigue el tema claro u oscuro de Windows. No conoce hardware. Úsese solo desde el hilo de interfaz.
namespace nexus::ui {
class PageShell {
public:
    std::function<std::wstring(int page)> text;          // contenido de la página
    std::function<void(int page)> entered;               // al mostrarse una página
    std::function<void(int id, int value)> changed;      // el usuario cambió un control

    // Composición explícita. Los índices son los iconos de módulo de GDIEngine.
    std::vector<int> icons;
    // Disposición de la vista común de pantalla y audio.
    struct Dashboard {
        int page=-1,brightness=-1,volume=-1,projection=-1,toggle=-1;
        std::wstring toggle_label;
    } dashboard;
    std::function<std::wstring()> battery;
    std::function<void()> closing;
    std::function<int(int)> controls_top;
    std::function<void(int,const DRAWITEMSTRUCT&)> paint;
    bool card(int page,int id,const wchar_t *title,int x,int y,int width,int height);
    bool attach(int page,int id,HWND child);
    void redraw(int id) noexcept;
    HWND handle() const noexcept { return window_; }
    int current() const noexcept { return page_; }
    HFONT font() const noexcept { return font_; }
    void embed(int page, HWND pane);
    PageShell() = default;
    PageShell(const PageShell &) = delete;
    PageShell &operator=(const PageShell &) = delete;
    ~PageShell();

    // Crea la ventana. Después añada los controles y llame a show().
    bool open(HINSTANCE instance, const wchar_t *title, const std::vector<std::wstring> &pages);
    void show() noexcept;
    bool is_open() const noexcept { return window_ != nullptr; }
    void close() noexcept;
    bool translate(MSG &message) noexcept; // navegación por teclado

    // Un id repetido sustituye al control anterior.
    bool add_slider(int page, int id, int low, int high, int value);
    bool add_dropdown(int page, int id, const std::vector<std::wstring> &options, int selected);
    bool add_toggle(int page, int id, const wchar_t *label, bool checked);
    void set(int id, int value) noexcept;
    void enable(int id, bool enabled) noexcept;
    void refresh() noexcept;

private:
    enum class Kind { Slider, Dropdown, Toggle, Custom };
    struct Item {
        HWND window;
        int id, page;
        Kind kind;
    };

    bool keep(HWND control, int id, int page, Kind kind);
    const Item *find(int id) const noexcept;
    void select(int page);
    void layout() noexcept;
    void apply_theme() noexcept;
    void paint_background(HDC dc) noexcept;
    LRESULT message(UINT m, WPARAM w, LPARAM l);
    static LRESULT CALLBACK procedure(HWND h, UINT m, WPARAM w, LPARAM l);

    HWND window_{}, label_{}, pane_{};
    int embedded_=-1;
    HFONT font_{};
    std::vector<HWND> tiles_;
    std::vector<Item> items_;
    int page_ = 0;
    HBRUSH surface_{};
};
}
