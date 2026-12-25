La revisión conserva la versión del proyecto.

Las páginas nuevas se componen con `notebook.hpp`, `controls_page.hpp`, `system_page.hpp`, `profiles_page.hpp`, `cooling_page.hpp`, `thermal_page.hpp`, `lighting_page.hpp` y `energy_panel.hpp`. La Demo presenta Controles, Perfiles, Refrigeración, Iluminación, Energía CPU y Sistema en el orden de PredatorNative. Audio avanzado y Dispositivos reciben proveedores mediante plantillas. Sus proveedores de la Demo son simulados. `page_shell.hpp` conserva la API anterior.

Los constructores `controls_builder.hpp`, `profiles_builder.hpp`, `cooling_builder.hpp` y `thermal_builder.hpp`, la disposición `page_layout.hpp`, las tarjetas y la confirmación de calibración también se usan desde PredatorNative experimental. Los adaptadores de esta revisión requieren comprobación en Windows.

La entrega previa compiló en GitHub Actions según tus resultados. Esta revisión se revisó estáticamente. Su compilación y pruebas quedan a cargo del usuario.
