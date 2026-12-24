# NexusUI
Biblioteca visual sobre GDIEngine. v0.5.0 contiene el OSD de batería, diálogos, modelos y una Demo; la extracción de las seis páginas es parcial.

## Ecosistema Nexus

- Repositorio: [NexusUI](https://github.com/spectrum95654/NexusUI)
- Dependencias directas: [GDIEngine](https://github.com/spectrum95654/GDIEngine)
- Relacionados: [PredatorNative](https://github.com/spectrum95654/PredatorNative), [NexusControl](https://github.com/spectrum95654/NexusControl), [NexusSetup](https://github.com/spectrum95654/NexusSetup), [NexusEngine](https://github.com/spectrum95654/NexusEngine)

`nexus/ui/dialogs.hpp` ofrece `confirm` y `notify` (requiere el módulo `dialog` de GDIEngine). Demo básica de seis páginas con datos simulados (`-DNEXUS_UI_BUILD_DEMO=ON`); `NexusUI::Pages` (`page_shell.hpp`) es la ventana de páginas compartida; con tema claro/oscuro de Windows y tarjetas compartidas. Incluye el panel de energía, la vista de controles, la curva, los perfiles y la vista previa de iluminación.
