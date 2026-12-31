# KINETIKA 2.34

KINETIKA is a physics sandbox for designing parts, assembling machines, and measuring how they respond to loads, collisions, and heat.

## Downloads

| Platform | Download |
| --- | --- |
| macOS 15.1 or later, Apple Silicon and Intel | [KINETIKA 2.34 Universal ZIP](https://github.com/WHA100/kinetika-workshop/releases/download/v2.34/Kinetika-2.34-macOS-Universal.zip) |
| Windows x64, OpenGL 3.3 | [KINETIKA 2.34 Windows ZIP](https://github.com/WHA100/kinetika-workshop/releases/download/v2.34/Kinetika-2.34-Windows-x64.zip) |
| Source code and dependencies | [Source ZIP](https://github.com/WHA100/kinetika-workshop/archive/refs/tags/v2.34.zip) · [Build instructions](BUILD.md) |

Extract the ZIP before launching. On Windows, keep `Kinetika.exe`, `assets`, and `licenses` together. The Mac app is ad hoc signed and has no Apple notarization. [SHA-256 checksums for both builds](https://github.com/WHA100/kinetika-workshop/releases/download/v2.34/SHA256SUMS) are available with the release.

## Part Forge

Open **Part Forge** in the workshop. Start with a KPL lesson, insert a code snippet, or adjust the shape and dimensions in the parameters tab. Save a design as a `.kpart` file to reuse it in another assembly.

The [collection](assets/forge/) contains 85 part recipes, including 24 engines, and 14 vehicles and submarines. To test a submarine, select **Наутилус** in **Коллекция → Транспорт**, open it, then press **Запуск**. Hold **X** to fill the ballast tanks or **U** to pump water out. Use **W/S** for thrust and **A/D** to steer.

![Part Forge and the KPL editor](docs/KPL/main.png)

To read the illustrated KPL guide in Russian, extract the source ZIP and open [docs/KPL.html](docs/KPL.html) in a browser. Keep the adjacent [KPL folder](docs/KPL/) with the guide for its screenshots and sample parts.

## Test materials and assemblies

- **Mass and shape.** Generated surfaces, collision geometry, and the deformation lattice use the chosen dimensions. Mass comes from material density and solid volume.
- **Deformation and failure.** Material stiffness and yield affect how parts flex and deform. Structures can shed parts and fracture under load.
- **Heat.** With the thermal circuit enabled, heat can travel from a motor through connected parts. Material affects the transfer. The temperature layer shows local heating and changes in stiffness.
- **Measurement.** Use the physics lab to run controlled tests and review traces and reports.

This two-meter drop used the same geometry for both specimens. The steel beam weighed 610.4 kg and reached 11.85 kJ of kinetic energy. The aluminum beam weighed 210.0 kg and reached 4.06 kJ. Both reached about 6.2 m/s.

![In-game comparison of steel and aluminum samples in the same drop test](docs/screenshots/material-drop.png)

## License

The original KINETIKA code is available under the [MIT License](LICENSE). Third-party software, fonts, and models retain their own licenses. See [Third-party notices](THIRD_PARTY_NOTICES.md) and [model credits](licenses/Models.txt).
