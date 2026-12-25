# NexusUI
Biblioteca visual sobre GDIEngine. v0.5.0 incorpora las seis páginas, los paneles flotantes y la Demo con proveedores simulados.

## Ecosistema Nexus

- Repositorio: [NexusUI](https://github.com/spectrum95654/NexusUI)
- Dependencias directas: [GDIEngine](https://github.com/spectrum95654/GDIEngine)
- Relacionados: [PredatorNative](https://github.com/spectrum95654/PredatorNative), [NexusControl](https://github.com/spectrum95654/NexusControl), [NexusSetup](https://github.com/spectrum95654/NexusSetup), [NexusEngine](https://github.com/spectrum95654/NexusEngine)

Las páginas nuevas se componen con `notebook.hpp`, `controls_page.hpp`, `system_page.hpp`, `profiles_page.hpp`, `cooling_page.hpp`, `thermal_page.hpp`, `lighting_page.hpp` y `energy_panel.hpp`. La Demo presenta Controles, Perfiles, Refrigeración, Iluminación, Energía CPU y Sistema en el orden de PredatorNative. Audio avanzado y Dispositivos reciben proveedores mediante plantillas. Sus proveedores de la Demo son simulados. `page_shell.hpp` conserva la API anterior.

Los constructores `controls_builder.hpp`, `profiles_builder.hpp`, `cooling_builder.hpp` y `thermal_builder.hpp`, la disposición `page_layout.hpp`, las tarjetas y la confirmación de calibración también se usan desde PredatorNative experimental. Los adaptadores de esta revisión requieren comprobación en Windows.

[Revisión 2](REVISION2.md) describe los cambios de esta entrega.
