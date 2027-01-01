# KINETIKA 2.36

KINETIKA is a physics sandbox for designing parts, assembling machines, and measuring how they respond to loads, collisions, and heat.

## Downloads

| Platform | Download |
| --- | --- |
| macOS 15.1 or later, Apple Silicon and Intel | [KINETIKA 2.36 Universal ZIP](https://github.com/WHA100/kinetika-workshop/releases/download/v2.36/Kinetika-2.36-macOS-Universal.zip) |
| Windows x64, OpenGL 3.3 | [KINETIKA 2.36 Windows ZIP](https://github.com/WHA100/kinetika-workshop/releases/download/v2.36/Kinetika-2.36-Windows-x64.zip) |
| Source code and dependencies | [Source ZIP](https://github.com/WHA100/kinetika-workshop/archive/refs/tags/v2.36.zip) · [Build instructions](BUILD.md) |

Extract the ZIP before launching. On Windows, keep `Kinetika.exe`, `assets`, and `licenses` together. The Mac app is ad hoc signed and has no Apple notarization. [SHA-256 checksums for both builds](https://github.com/WHA100/kinetika-workshop/releases/download/v2.36/SHA256SUMS) are available with the release.

## Edit a vehicle in Part Forge

The [collection](assets/forge/) includes 123 part recipes, 27 of them engines, and 20 vehicle blueprints. Open **Part Forge → Коллекция → Транспорт**, search for **Нерпа**, and open the submarine. Select **Корпус Нерпы** in the installed parts list and edit it in Part Forge.

Use **Параметры let** to change `wallMm` from 16 to 18 mm. The hull gains mass without changing its external dimensions, so it needs less ballast to dive. The panel edits values in the source while preserving formulas and comments. Compare the [hull](assets/forge/parts/121.kpart), [ballast tank](assets/forge/parts/122.kpart), and [dive plane](assets/forge/parts/123.kpart) recipes.

To fit a pair of tanks, open **Модуль · каркас**, select **Модуль 4,1 м**, and open [Секция 400 л](assets/forge/parts/93.kpart) through **Part Forge → Коллекция → Детали**. Choose **В редактор**, then **Установить 2 шт.**. The `place` rule creates two tanks 2,400 mm apart along the selected part’s Z axis. Each pump is rated at 72 L/s. Change `rate` to test slower pumps or `halfGap` to change the spacing. The editor checks the whole group for overlap before placement.

## Test in water

Use **В бассейн** to try any assembly in the pool. The simulation computes the submerged volume and center of buoyancy from the waterline. Pump power, flooding and the location of ballast affect how the craft dives and trims.

| Controls | Action |
| --- | --- |
| **W/S**, **A/D** | Set thrust and steer |
| **X**, **U** | Fill or empty ballast tanks and cancel depth hold. Keep holding **U** to drain a leaking compartment. |
| **Y**, **[** and **]** | Toggle depth hold and adjust the target by 0.5 m |
| **←**, **→** | Transfer water to the stern or bow |
| **I/K**, **C** | Move the dive planes or switch cameras |

Use an English keyboard layout. To read the illustrated introduction from version 2.34, open [docs/KPL.html](docs/KPL.html) locally with the adjacent [KPL folder](docs/KPL/). For the new controls and recipes, use the steps above and the in-game lessons.

## Test materials and assemblies

- **Mass and shape.** Generated surfaces, collision geometry, and the deformation lattice use the chosen dimensions. Mass comes from material density and solid volume.
- **Deformation and failure.** Material stiffness and yield affect how parts flex and deform. Structures can shed parts and fracture under load.
- **Heat.** With the thermal circuit enabled, heat can travel from a motor through connected parts. Material affects the transfer. The temperature layer shows local heating and changes in stiffness.
- **Measurement.** Use the physics lab to run controlled tests and review traces and reports.

This two-meter drop used the same geometry for both specimens. The steel beam weighed 610.4 kg and reached 11.85 kJ of kinetic energy. The aluminum beam weighed 210.0 kg and reached 4.06 kJ. Both reached about 6.2 m/s.

![In-game comparison of steel and aluminum samples in the same drop test](docs/screenshots/material-drop.png)

## License

The original KINETIKA code is available under the [MIT License](LICENSE). Third-party software, fonts, and models retain their own licenses. See [Third-party notices](THIRD_PARTY_NOTICES.md) and [model credits](licenses/Models.txt).
