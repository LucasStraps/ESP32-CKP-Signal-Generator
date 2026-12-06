# ESP32 CKP Signal Generator

[![CI](https://github.com/LucasStraps/ESP32-CKP-Signal-Generator/actions/workflows/ci.yml/badge.svg)](https://github.com/LucasStraps/ESP32-CKP-Signal-Generator/actions/workflows/ci.yml)

A bench tool that imitates an engine's crankshaft (CKP) and camshaft (CMP)
position sensors, so an ECU can be powered up and tested on the bench without
an engine.

You pick a **trigger pattern** (one engine's CKP and CMP description) on a
16x2 LCD, set the engine speed with a knob, and the ESP32 generates both
signals with timing driven by a hardware timer interrupt. Adding your own
engine is one line of C.

- CKP as a 5 V Hall-style square wave **and** as a 12 V square wave
  AC-coupled through a capacitor, standing in for an inductive sensor.
- CMP as a 5 V Hall-style level.
- Up to 250 teeth per revolution, any number of missing teeth, up to 16 CMP
  edges per engine cycle.
- Engine speed from **Stopped** (0 rpm) up to a configurable maximum
  (10 000 rpm by default), in 10 rpm steps.

## Contents

- [Terms](#terms)
- [Hardware](#hardware)
- [Getting the firmware onto the board](#getting-the-firmware-onto-the-board)
- [Configuration (menuconfig)](#configuration-menuconfig)
- [Operating the generator](#operating-the-generator)
- [Trigger pattern format](#trigger-pattern-format)
- [Running the PC tests](#running-the-pc-tests)
- [Repository layout](#repository-layout)
- [Contributing](#contributing)
- [License](#license)

## Terms

The code, the LCD and this README use these words consistently:

| Term | Meaning |
| --- | --- |
| **Trigger pattern** | The full description of one engine's CKP and CMP over an engine cycle: total teeth, missing teeth and CMP edges. It is what you pick in the menu. |
| **CKP** | Crankshaft position signal: one pulse per tooth of the crank trigger wheel, with a gap once per revolution. |
| **CMP** | Camshaft position signal: a level that changes at fixed tooth positions over one engine cycle. |
| **Engine cycle** | Two crankshaft revolutions, the period after which both CKP and CMP repeat. |
| **Tooth position** | A slot on the crank trigger wheel, counted 1..2N across the engine cycle (N = total teeth per revolution). Position 1 is the first tooth after the gap; missing teeth still occupy positions. |
| **Gap** | The missing teeth at the end of each revolution: positions N−M+1..N and 2N−M+1..2N for M missing teeth. |
| **CMP edge** | A tooth position at which the CMP changes level. An engine cycle always has an even number of them. |
| **Stopped** | 0 rpm: the engine cycle is frozen at the current tooth position and resumes from there when the RPM rises. |
| **Operator panel** | The 16x2 LCD, the three buttons (up, down, confirm) and the RPM knob. |
| **RPM knob** | The potentiometer that sets engine speed from Stopped up to the maximum RPM. |

## Hardware

### Schematic

Main board: ESP32-DevKitC, 12 V to 5 V regulator, Operator panel and the
level shifter block.

![Main schematic](schematic/ESP32%20CKP%20Signal%20Generator%20Schematic.png)

Level shifter: turns the ESP32's 3.3 V CKP and CMP into the output signals.

![Level shifter schematic](schematic/Level%20Shifter%20Schematic.png)

### Outputs

| Output (schematic net) | Signal | How it is made |
| --- | --- | --- |
| `CKP_HALL_OUTPUT` | CKP, 0–5 V square wave | Two BC548 stages (Q1, Q2) with 1 kΩ pull-ups to 5 V |
| `CKP_INDUCTIVE_OUTPUT` | CKP, 12 V square wave, AC-coupled | BC548 driver (Q3) into a BC548/BC557 push-pull pair (Q4, Q5) on 12 V, through C1 220 µF with R12 10 Ω to ground, so the signal swings around 0 V |
| `CMP_5V_SIGNAL` | CMP, 0–5 V | Two BC548 stages (Q6, Q7) with 1 kΩ pull-ups to 5 V |

An inductive-sensor input on an ECU looks for the zero crossings, so a square
wave works in place of the sine-like wave of a real sensor.

### Bill of materials

Derived from the two schematic sheets (main rev 1.1, level shifter rev 1.0).

| Qty | Reference | Part |
| --- | --- | --- |
| 1 | U1 | ESP32-DevKitC board |
| 1 | U2 | L7805 5 V linear regulator |
| 1 | J4 | 2-pin power input connector, 12 V DC supply |
| 1 | J2 | 16x2 HD44780 LCD with a PCF8574 I2C backpack (4-pin: GND, 5 V, SDA, SCL) |
| 1 | RV1 | Potentiometer (the RPM knob; value not given on the schematic) |
| 3 | SW2, SW3, SW4 | Momentary push buttons (down, confirm, up) |
| 6 | Q1, Q2, Q3, Q4, Q6, Q7 | BC548 NPN transistor |
| 1 | Q5 | BC557 PNP transistor |
| 7 | R7, R8, R9, R11, R13, R14, R15 | 1 kΩ resistor |
| 2 | R5, R10 | 10 kΩ resistor |
| 1 | R6 | 470 Ω resistor |
| 1 | R12 | 10 Ω resistor |
| 1 | C1 | 220 µF electrolytic capacitor |
| 1 | C2 | 100 nF capacitor |

### ESP32 connections

These are the firmware defaults; every one can be changed in
[menuconfig](#configuration-menuconfig).

| Function | Default GPIO | Notes |
| --- | --- | --- |
| CKP out | 27 | To the level shifter through R6 (470 Ω) |
| CMP out | 25 | To the level shifter through R5 (10 kΩ) |
| RPM knob | 4 (ADC2 channel 0) | Wiper of RV1, ends on 3.3 V and GND |
| Up button | 23 | Button to GND, internal pull-up |
| Down button | 18 | Button to GND, internal pull-up |
| Confirm button | 19 | Button to GND, internal pull-up |
| LCD SDA | 21 | I2C backpack at address 0x27 |
| LCD SCL | 22 | |

> **Button wiring note.** The button defaults keep the v1 firmware's wiring
> (up 23, down 18, confirm 19), which is how the reference unit is built. The
> schematic (rev 1.1) labels the buttons differently (SW_Up on GPIO 18,
> SW_Down on GPIO 19, SW_Confirm on GPIO 23). If you build from the schematic,
> either wire the buttons to the defaults above or set the three button GPIOs
> in menuconfig to match your board.

## Getting the firmware onto the board

### Option A: flash a release binary (no toolchain needed)

Each release on the
[Releases page](https://github.com/LucasStraps/ESP32-CKP-Signal-Generator/releases)
has one merged binary, `ESP32-CKP-Signal-Generator-<version>.bin`, holding
the bootloader, partition table and application. It is built with the default
configuration (the pins in the table above) and flashes at offset `0x0`:

```bash
pip install esptool
python -m esptool --chip esp32 --port <PORT> write_flash 0x0 ESP32-CKP-Signal-Generator-<version>.bin
```

`<PORT>` is the board's serial port, for example `COM3` on Windows or
`/dev/ttyUSB0` on Linux. If you need different pins, build from source
instead.

Every CI run also uploads the same kind of binary as the `firmware-merged`
artifact, if you want to try an unreleased commit.

### Option B: build and flash from source

You need [ESP-IDF](https://docs.espressif.com/projects/esp-idf/en/v5.3.2/esp32/get-started/index.html)
**5.3 or later** (CI builds with v5.3.2). With the ESP-IDF environment
loaded (`export.sh` / `export.ps1`, or the ESP-IDF terminal):

```bash
git clone https://github.com/LucasStraps/ESP32-CKP-Signal-Generator.git
cd ESP32-CKP-Signal-Generator
idf.py set-target esp32
idf.py menuconfig            # optional, see below
idf.py build
idf.py -p <PORT> flash monitor
```

The VS Code ESP-IDF extension runs the same steps from its command palette.

The monitor shows the boot log, including one line per trigger pattern saying
whether it was accepted or rejected (and why).

## Configuration (menuconfig)

Run `idf.py menuconfig` and open **CKP Signal Generator**:

| Option | Default | Range | What it does |
| --- | --- | --- | --- |
| CKP output GPIO | 27 | 0–31 | GPIO for CKP. Must be below 32 so CKP and CMP change in the same register write. |
| CMP output GPIO | 25 | 0–31 | GPIO for CMP. Below 32 and different from the CKP GPIO (checked at build time). |
| RPM knob ADC2 channel | 0 | 0–9 | ADC2 channel of the RPM knob; channel 0 is GPIO 4. ADC2 only works with Wi-Fi off, which this firmware never turns on. |
| Maximum RPM | 10000 | 100–25000 | Engine speed at full RPM knob travel. |
| Up button GPIO | 23 | 0–33 | Up button, wired to GND. GPIOs 34–39 have no pull-up and are not allowed. |
| Down button GPIO | 18 | 0–33 | Down button, wired to GND. |
| Confirm button GPIO | 19 | 0–33 | Confirm button, wired to GND. |
| LCD I2C SDA GPIO | 21 | 0–33 | SDA of the LCD's I2C backpack. |
| LCD I2C SCL GPIO | 22 | 0–33 | SCL of the LCD's I2C backpack. |
| LCD I2C address | 0x27 | 0x08–0x77 | 7-bit address of the PCF8574 backpack. 0x27 is the most common; PCF8574A backpacks usually answer at 0x3F. |

`sdkconfig.defaults` also keeps the timer interrupt and its control functions
in IRAM, and leaves the task watchdog enabled on both cores. The generator
does not need the watchdog disabled.

## Operating the generator

1. **Menu.** At power-up the LCD shows `Trigger pattern:` and, on the second
   line, `>` followed by the first trigger pattern. **Up** and **down** move
   through the list and wrap around at either end.
2. **Confirm.** Press **confirm**. The LCD shows `Selected:` and the name
   for about a second.
3. **Running.** Generation starts at tooth position 1 with CMP low. The LCD
   shows the trigger pattern name on the first line and the engine speed on
   the second, for example `850 rpm`, refreshed about three times a second.
   Turn the **RPM knob** to change the speed; the new speed takes effect from
   the next half tooth, so the sequence of tooth positions is never broken.
4. **Stopped.** Turning the knob to the bottom (about the first 2% of its
   travel) shows `Stopped`. The engine cycle freezes at the current tooth
   position, with CKP low and CMP held at its level. Turning the knob back up
   resumes from that same tooth position, as a real engine would when it
   restarts.
5. **Back to the menu.** Press **any** button while running. Both outputs go
   low and the menu comes back.

Details worth knowing:

- The knob reading is averaged and rounded to 10 rpm, and small wobbles are
  ignored, so the displayed speed holds steady. The lowest running speed is
  10 rpm.
- A speed whose half tooth would last less than 20 µs is too fast to time
  reliably; it is clamped to the fastest safe speed and a warning is logged.
  That limit is 1 500 000 ÷ total teeth rpm, e.g. 25 000 rpm for a 60-tooth
  wheel. The LCD then shows the clamped speed, the one actually generated.
- Each half tooth lasts a whole number of 0.1 µs timer ticks, rounded down,
  so the real CKP frequency can be slightly above the displayed speed: by
  less than 0.5% at the 20 µs limit, and by at most 0.2% around 10 000 rpm
  with 60 teeth.
- Nothing is saved: the generator always boots into the menu.
- Invalid trigger patterns are left out of the menu and logged with the
  reason. If none is valid, the LCD shows `No valid trigger` /
  `pattern; see log` and the outputs stay low.

## Trigger pattern format

The built-in trigger patterns live in
[`components/trigger_pattern/trigger_pattern_catalogue.c`](components/trigger_pattern/trigger_pattern_catalogue.c),
one line each, in menu order:

```c
const trigger_pattern_t trigger_pattern_catalogue[] = {
    {"VW EA111 60-2", 60, 2, {14, 19, 27, 49, 57, 79, 104, 110}, 8},
    {"Fiat Fire 60-2", 60, 2, {8, 30, 38, 59, 68, 99}, 6},
};
```

Each line is:

```c
{"Name", total_teeth, missing_teeth, {CMP edges...}, cmp_edge_count}
```

| Field | Meaning |
| --- | --- |
| `name` | Text shown on the LCD. The menu shows the first 15 characters (after the `>`), the running screen the first 16. |
| `total_teeth` | N, the teeth per revolution **including** the missing ones (60 for a 60-2 wheel). |
| `missing_teeth` | M, the teeth missing in the gap (2 for a 60-2 wheel). |
| CMP edges | The tooth positions, 1..2N, at which CMP changes level. |
| `cmp_edge_count` | How many CMP edges are listed. |

### How the waveform is built

- One engine cycle is 2N tooth positions. Tooth position 1 is the first
  tooth after the gap.
- Each tooth is high for the first half of its tooth position and low for
  the second half.
- The gap, positions N−M+1..N and 2N−M+1..2N, stays low throughout.
- CMP is low at the start of the engine cycle and changes level at the start
  of each tooth position listed as a CMP edge.

### Worked example: Sync Test

```c
{"Sync Test", 100, 4, {50, 51}, 2}
```

- N = 100, M = 4, so the engine cycle has tooth positions 1..200.
- The gap is positions 97–100 and 197–200: each revolution has 96 real teeth
  followed by 4 missing ones.
- CMP starts low, goes high at the start of tooth position 50 and low again
  at the start of tooth position 51. So once per engine cycle, during the
  first revolution, CMP is high for exactly one tooth position.
- At 1000 rpm one tooth position lasts 60 s ÷ 1000 ÷ 100 = 600 µs (300 µs
  high, 300 µs low). The fastest safe speed for 100 teeth is
  1 500 000 ÷ 100 = 15 000 rpm.

Sync Test is only an example; it is not in the catalogue.

### Validation rules

Every trigger pattern is checked at boot (and by the PC tests). The first
rule broken is reported, with this message:

| Rule | Message when broken |
| --- | --- |
| Total teeth is 1..250 | `total teeth must be 1..250` |
| Missing teeth is 0..total teeth − 1 | `missing teeth must be 0..total teeth - 1` |
| At most 16 CMP edges | `more than 16 CMP edges` |
| The CMP edge list (the non-zero entries, which must come first) has exactly `cmp_edge_count` entries | `CMP edge count does not match the CMP edge list` |
| The CMP edge count is even, so CMP is in the same phase every engine cycle | `CMP edge count must be even` |
| Every CMP edge is a tooth position 1..2N | `CMP edge outside tooth positions 1..2N` |
| No CMP edge is listed twice | `CMP edge repeated` |

A CMP edge may fall in the gap: tooth positions in the gap still exist, they
just carry no tooth.

### Adding your engine

1. Find N, M and the tooth positions where CMP changes level, counting from
   the first tooth after the gap across two revolutions.
2. Add one line to `trigger_pattern_catalogue[]`.
3. Run the [PC tests](#running-the-pc-tests): they fail if any catalogue
   entry is invalid. Then build, flash and check the boot log.

To share it, open a
[New trigger pattern issue](https://github.com/LucasStraps/ESP32-CKP-Signal-Generator/issues/new/choose)
or a pull request.

## Running the PC tests

The pure C modules (trigger pattern, catalogue, RPM knob mapping, LCD text
fitting, button debouncer, menu index) have no ESP-IDF dependency and are
tested on a PC. You need CMake 3.16+ and a C99 compiler (GCC or Clang);
ESP-IDF is not needed.

```bash
cmake -S test -B build/test
cmake --build build/test
ctest --test-dir build/test --output-on-failure
```

CI runs the same tests and a full firmware build on every push and pull
request.

## Repository layout

| Path | What is there |
| --- | --- |
| `main/` | `app_main`: the operator flow, and the menuconfig options (`Kconfig.projbuild`) |
| `components/trigger_pattern/` | Trigger pattern validation, waveform building and the catalogue |
| `components/signal_generator/` | GPTimer alarm interrupt that writes CKP and CMP |
| `components/rpm_knob/` | ADC2 reading and the knob-to-RPM mapping |
| `components/operator_panel/` | Menu, screens and button debouncing |
| `components/hd44780/` | HD44780 LCD driver over a PCF8574 I2C backpack |
| `test/` | PC tests for the pure C modules |
| `tools/` | Scripts that build and check the merged release binary |
| `schematic/` | Schematic images |

## Contributing

See [CONTRIBUTING.md](CONTRIBUTING.md).

## License

MIT. See [LICENSE](LICENSE).
