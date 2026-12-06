# ESP32 CKP Signal Generator

[![CI](https://github.com/LucasStraps/ESP32-CKP-Signal-Generator/actions/workflows/ci.yml/badge.svg)](https://github.com/LucasStraps/ESP32-CKP-Signal-Generator/actions/workflows/ci.yml)

A bench tool that imitates an engine's crankshaft (CKP) and camshaft (CMP)
position sensors, so an ECU can be tested without an engine.

Pick a **trigger pattern** on the 16x2 LCD, set the speed with the RPM knob,
and the ESP32 generates both signals from a hardware timer interrupt:

- CKP as a 5 V Hall-style square wave and as a 12 V AC-coupled square wave
  (in place of an inductive sensor); CMP as a 5 V level.
- Up to 250 teeth, any number of missing teeth, up to 16 CMP edges.
- From **Stopped** (0 rpm) up to 10 000 rpm (configurable), in 10 rpm steps.
- Adding your own engine is one line of C.

## Hardware

![Main schematic](schematic/ESP32%20CKP%20Signal%20Generator%20Schematic.png)

![Level shifter schematic](schematic/Level%20Shifter%20Schematic.png)

### Bill of materials

| Qty | Reference | Part |
| --- | --- | --- |
| 1 | U1 | ESP32-DevKitC |
| 1 | U2 | L7805 5 V regulator |
| 1 | J4 | 2-pin connector, 12 V DC input |
| 1 | J2 | 16x2 HD44780 LCD with PCF8574 I2C backpack |
| 1 | RV1 | Potentiometer (RPM knob; value not on the schematic) |
| 3 | SW2–SW4 | Momentary push buttons |
| 6 | Q1–Q4, Q6, Q7 | BC548 NPN |
| 1 | Q5 | BC557 PNP |
| 7 | R7–R9, R11, R13–R15 | 1 kΩ |
| 2 | R5, R10 | 10 kΩ |
| 1 | R6 | 470 Ω |
| 1 | R12 | 10 Ω |
| 1 | C1 | 220 µF electrolytic |
| 1 | C2 | 100 nF |

## Flashing

**Release binary (no toolchain).** Download
`ESP32-CKP-Signal-Generator-<version>.bin` from the
[Releases page](https://github.com/LucasStraps/ESP32-CKP-Signal-Generator/releases).
It uses the default pins below and flashes at `0x0`:

```bash
pip install esptool
python -m esptool --chip esp32 --port <PORT> write_flash 0x0 ESP32-CKP-Signal-Generator-<version>.bin
```

**From source.** With [ESP-IDF](https://docs.espressif.com/projects/esp-idf/en/v5.3.2/esp32/get-started/index.html)
5.3 or later:

```bash
idf.py set-target esp32
idf.py menuconfig    # optional
idf.py -p <PORT> flash monitor
```

The boot log says which trigger patterns were accepted, and why any were
rejected.

## Configuration

In `idf.py menuconfig` → **CKP Signal Generator**:

| Option | Default |
| --- | --- |
| CKP / CMP output GPIO (both below 32) | 27 / 25 |
| RPM knob ADC2 channel | 0 (GPIO 4) |
| Maximum RPM | 10000 |
| Up / down / confirm button GPIO | 23 / 18 / 19 |
| LCD SDA / SCL GPIO | 21 / 22 |
| LCD I2C address | 0x27 (0x3F is also common) |

The button defaults keep the v1 wiring; the schematic labels the buttons
differently (up 18, down 19, confirm 23). Wire to the defaults or change them
here. The task watchdog stays enabled.

## Operating

1. **Menu.** Up and down move through the trigger patterns (wrapping around);
   confirm selects one.
2. **Running.** The LCD shows the name and the RPM. Turn the RPM knob to
   change speed; the tooth sequence is never broken.
3. **Stopped.** The bottom ~2% of the knob freezes the engine cycle at the
   current tooth position (CKP low, CMP held); turning it up resumes from
   there.
4. **Back.** Any button stops both outputs and returns to the menu.

Speeds whose half tooth would be under 20 µs (above 25 000 rpm for 60 teeth)
are clamped and logged, and the LCD shows the clamped speed. Timer rounding
can make the real speed up to 0.5% above the display.

## Trigger patterns

Built-in patterns are in
[`trigger_pattern_catalogue.c`](components/trigger_pattern/trigger_pattern_catalogue.c),
one line each:

```c
{"Name", total_teeth, missing_teeth, {CMP edges...}, cmp_edge_count}
```

- **Tooth positions** run 1..2N over the engine cycle (two revolutions, N =
  total teeth). Position 1 is the first tooth after the **gap**; the missing
  teeth still count as positions.
- Each tooth is high for the first half of its position; the gap stays low.
- CMP starts low and toggles at the start of each listed **CMP edge**.

**Example:** `{"Sync Test", 100, 4, {50, 51}, 2}` is a 100-4 wheel: positions
97–100 and 197–200 are the gap, and CMP is high during tooth position 50
only, once per engine cycle.

A pattern is rejected at boot (logged, left out of the menu) unless:

- total teeth is 1..250 and missing teeth is less than total teeth;
- there are at most 16 CMP edges, the count matches the list and is even;
- every CMP edge is in 1..2N and none is repeated.

To share a new engine, open a
[New trigger pattern issue](https://github.com/LucasStraps/ESP32-CKP-Signal-Generator/issues/new/choose).

## Tests

The pure C modules are tested on a PC (CMake and GCC or Clang, no ESP-IDF):

```bash
cmake -S test -B build/test && cmake --build build/test
ctest --test-dir build/test --output-on-failure
```

They fail if a catalogue entry is invalid. See
[CONTRIBUTING.md](CONTRIBUTING.md) to contribute.

## License

MIT. See [LICENSE](LICENSE).
