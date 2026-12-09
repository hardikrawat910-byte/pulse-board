# Pulse Board — Pulse Oximeter & Heart-Rate Monitor PCB

![KiCad](https://img.shields.io/badge/KiCad-9.0-314cb0) ![Board](https://img.shields.io/badge/board-82%20x%2049%20mm-2ea043) ![Layers](https://img.shields.io/badge/layers-2--layer%20FR--4-informational) ![Status](https://img.shields.io/badge/status-DRC%20clean%20%26%20Wokwi%20simulated-brightgreen)

A standalone carrier PCB and Arduino firmware project for a **MAX30102** pulse oximeter and heart-rate monitor built around an **Arduino Nano v3**, a **0.96" SSD1306 OLED** display, three hardware-debounced control buttons, and an alarm/heartbeat LED. Designed from scratch in **KiCad 9** and verified in **Wokwi** using a custom I²C `MAX30102` simulator chip.

Designed by **Hardik Rawat** · Part of [PCB Journey](https://github.com/hardikrawat910-byte/pcb-journey) (Board 01).

![3D render](docs/images/render_3d.png)

> [!NOTE]
> **Status: 2-layer PCB routing complete (DRC 0 errors) & Wokwi firmware simulation verified; not yet fabricated.** Before ordering boards, confirm the physical header pin order against your MAX30102 and SSD1306 breakout modules using the checklist in [docs/design-review.md](docs/design-review.md).

---

## Hardware & Pin Mapping

| Part | Ref | Arduino Pin / Bus | Notes |
| :--- | :---: | :--- | :--- |
| Arduino Nano v3 | `A1` | USB `+5V` | Main controller |
| MAX30102 Sensor Module | `U1` | `A4` (SDA), `A5` (SCL), `+5V` | Shared I²C bus — address `0x57` |
| 0.96" SSD1306 OLED | `U2` | `A4` (SDA), `A5` (SCL), `+5V` | Shared I²C bus — address `0x3C` |
| Button 1 (Hold / Resume) | `SW1` | `D2` | `R1` (`10 kΩ`) pull-up + `C1` (`100 nF`) debounce cap |
| Button 2 (Cycle Screens) | `SW2` | `D3` | `R2` (`10 kΩ`) pull-up + `C2` (`100 nF`) debounce cap |
| Button 3 (Reset / LED Mute) | `SW3` | `D4` | `R3` (`10 kΩ`) pull-up + `C3` (`100 nF`) debounce cap |
| Alarm / Heartbeat LED | `D1` | `D12` | Current-limited through `R4` (`1 kΩ`; `220–330 Ω` recommended on real 5 V hardware) |

Both I²C modules share `A4`/`A5` without address conflicts (`0x57` for MAX30102, `0x3C` for SSD1306). See the full parts list in [bom/BOM.csv](bom/BOM.csv).

---

## Schematic & PCB Layout

![Schematic](docs/images/schematic.png)

82 × 49 mm 2-layer board with through-hole components, filled top (`F.Cu`) and bottom (`B.Cu`) ground pours, and 0 DRC errors.

![PCB layout](docs/images/pcb_layout.png)

| 3D Render (Populated) | Bare Board |
| :---: | :---: |
| ![3D render](docs/images/render_3d.png) | ![Bare board](docs/images/render_3d_bare.png) |

---

## Firmware & Wokwi Simulation (`simulation/`)

The firmware and interactive circuit simulation live in [`simulation/`](simulation/) and were built and verified in **Wokwi**:

- **Custom Wokwi MAX30102 I²C Chip (`max30102.chip.json`, `max30102.chip.c`):** Emulates an I²C sensor at address `0x57` with interactive **Heart Rate (`40–180 BPM`)** and **SpO₂ (`80–100%`)** sliders.
- **3-Button Mode & Action UI:**
  - **Button 1 (`D2` — Green):** Hold / Resume (`[HOLD]`) to freeze live readings on screen.
  - **Button 2 (`D3` — Blue):** Cycle between **Live Monitor**, **Session Stats** (`MIN` / `MAX` / `AVG` BPM & sample count), and **Alerts & LED** screens.
  - **Button 3 (`D4` — Black):** Reset session stats on the Stats screen, or mute/unmute the `D12` LED on the Live and Alerts screens.
- **Alert & Heartbeat LED (`D12`):** Pulses in sync with live BPM during normal readings (`50–120 BPM` and `SpO₂ ≥ 92%`), and switches to a rapid warning blink with `[ALT]` on the OLED whenever HR or SpO₂ leaves range.
- **I²C Bus Recovery (`recoverI2CBus()`):** Clocks `SCL` 9 times and issues a manual `STOP` condition at boot alongside a `400 kHz` I²C clock so mid-frame Nano resets never leave the OLED glitched.

---

## Repository Layout

```text
pulse-board/
├── .gitignore
├── README.md
├── hardware/                     KiCad 9 project
│   ├── Praticenew.kicad_pro
│   ├── Praticenew.kicad_sch      schematic
│   ├── Praticenew.kicad_pcb      board layout
│   ├── sym-lib-table             project symbol library table
│   ├── fp-lib-table              project footprint library table
│   └── libraries/
│       ├── New_Library.kicad_sym           custom MAX30102 + SSD1306 symbols
│       └── Library.pretty/                 custom MAX30102 + SSD1306 footprints
├── bom/
│   └── BOM.csv                   bill of materials
├── docs/
│   ├── design-review.md          pre-order review and checklist
│   └── images/                   schematic, layout, 3D renders, and DRC screenshot
└── simulation/                   Wokwi project & Arduino firmware
    ├── sketch.ino                Arduino Nano firmware (OLED UI, buttons, LED, I²C recovery)
    ├── diagram.json              Wokwi breadboard & wiring diagram
    ├── libraries.txt             Adafruit GFX & SSD1306 library dependencies
    ├── max30102.chip.json        custom Wokwi chip definition & sliders
    ├── max30102.chip.c           custom Wokwi I²C 0x57 sensor logic
    └── wokwi-project.txt         Wokwi project configuration
```

---

## Getting Started

### Opening the PCB Project (KiCad 9)
1. Install **KiCad 9.0 or newer**.
2. Clone this repository and open `hardware/Praticenew.kicad_pro`.
3. Project-local `sym-lib-table` and `fp-lib-table` automatically load the custom MAX30102 and SSD1306 libraries via `${KIPRJMOD}`.

### Running the Wokwi Simulation
1. Load the files inside [`simulation/`](simulation/) (`sketch.ino`, `diagram.json`, `libraries.txt`, `max30102.chip.json`, `max30102.chip.c`) into Wokwi or VS Code with the Wokwi extension.
2. Start the simulation, click the **MAX30102 Sensor Breakout** block to adjust BPM and SpO₂ sliders, and use the Green (`D2`), Blue (`D3`), and Black (`D4`) buttons to control the OLED UI.

### Manufacturing Checklist
- Suggested fab settings: **2 layers, 1.6 mm FR-4, HASL finish, 1 oz copper**.
- Refill zones (**B**) and verify 0 DRC errors before exporting Gerbers (`F.Cu`, `B.Cu`, `F.Mask`, `B.Mask`, `F.Silkscreen`, `B.Silkscreen`, `Edge.Cuts`) and Excellon drill files into `fabrication/`.

---

## Roadmap

- [x] Finish 2-layer routing and fill top/bottom GND pours
- [x] Pass DRC (0 errors, 0 unconnected items)
- [x] Write firmware and verify full I²C + OLED + button + LED workflow in Wokwi
- [ ] Verify physical header pinouts and I²C voltage levels against real MAX30102 & SSD1306 modules ([design-review.md](docs/design-review.md))
- [ ] Export Gerbers and order the first PCB batch
- [ ] Assemble, bench-test with real MAX30102 hardware, and add build photos
