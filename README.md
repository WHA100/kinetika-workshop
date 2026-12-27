# KINETIKA

KINETIKA is a physics sandbox for designing parts, assembling machines, and measuring how they respond to loads, collisions, and heat. The 2.26 source adds a procedural part generator to the workshop.

## Generate parts

Open the workshop and choose **Generator** in the parts catalog. Select a beam, sheet, or block, set its dimensions in meters, and choose steel, aluminum, rubber, or glass. The generator shows the part’s mass before placement.

A single click can place a row of up to 12 parts. Set a length increment to create progressively longer samples, then place the row with the workshop brush. Undo removes the row as one edit. Generated dimensions and materials are stored with the project.

![The KINETIKA 2.26 generator configured for four aluminum beams with increasing lengths](docs/screenshots/generator.png)

![Four generated beams on the workshop floor](docs/screenshots/generated-row.png)

## Test materials and assemblies

- **Mass and shape.** Generated surfaces, collision geometry, and the deformation lattice use the chosen dimensions. Mass comes from material density and solid volume.
- **Deformation and failure.** Material stiffness and yield affect how parts flex and deform. Structures can shed parts and fracture under load.
- **Heat.** With the thermal circuit enabled, heat can travel from a motor through connected parts. Material affects the transfer. The temperature layer shows local heating and changes in stiffness.
- **Measurement.** Use the physics lab to run controlled tests and review traces and reports.

This two-meter drop used the same geometry for both specimens. The steel beam weighed 610.4 kg and reached 11.85 kJ of kinetic energy. The aluminum beam weighed 210.0 kg and reached 4.06 kJ. Both reached about 6.2 m/s.

![In-game comparison of steel and aluminum samples in the same drop test](docs/screenshots/material-drop.png)

## Download or build

| Platform | Download |
| --- | --- |
| macOS 15.1 or later, Apple Silicon and Intel | [KINETIKA 2.23 Sequoia app bundle](builds/macos-universal/) |
| Windows x64 | [KINETIKA 2.23 Windows ZIP](https://github.com/WHA100/kinetika-workshop/releases/download/v2.23/Kinetika-2.23-Windows-x64.zip) |

Clone the repository to retrieve the complete macOS app bundle. On Windows, extract the ZIP and run `Kinetika.exe` from the extracted folder alongside `assets`. The current 2.26 source and build instructions are in [BUILD.md](BUILD.md).

## License

The original KINETIKA code is available under the [MIT License](LICENSE). Third-party software, fonts, and models retain their own licenses. See [Third-party notices](THIRD_PARTY_NOTICES.md) and [model credits](licenses/Models.txt).
