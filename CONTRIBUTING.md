# Contributing

Thanks for helping. Contributions are welcome in English, and are accepted
under the project's [MIT licence](LICENSE).

## Proposing a change

- **New trigger pattern.** Open a
  [New trigger pattern issue](https://github.com/LucasStraps/ESP32-CKP-Signal-Generator/issues/new/choose),
  or send a pull request that adds one line to
  `components/trigger_pattern/trigger_pattern_catalogue.c`. The format and
  the validation rules are in the [README](README.md#trigger-pattern-format).
- **Bug or idea.** Open an issue describing what you saw or want, with the
  boot log from `idf.py monitor` if it is about the firmware.
- **Code.** Fork the repository, make your change on a branch and open a
  pull request against `main`. Keep commits small and focused, one module
  per commit where possible, with English commit messages.

## Vocabulary

Use these words in code, comments, logs and LCD text:

| Term | Meaning |
| --- | --- |
| Trigger pattern | One engine's CKP and CMP: total teeth, missing teeth and CMP edges. |
| Engine cycle | Two crankshaft revolutions; CKP and CMP repeat after it. |
| Tooth position | A slot on the crank wheel, 1..2N over the engine cycle; 1 is the first tooth after the gap. |
| Gap | The missing teeth at the end of each revolution. |
| CMP edge | A tooth position where CMP changes level; always an even number. |
| Stopped | 0 rpm: frozen at the current tooth position, resumes from there. |
| Operator panel | The LCD, the three buttons and the RPM knob. |

## Repository layout

| Path | What is there |
| --- | --- |
| `main/` | The operator flow and the menuconfig options |
| `components/trigger_pattern/` | Validation, waveform building and the catalogue |
| `components/signal_generator/` | GPTimer interrupt that writes CKP and CMP |
| `components/rpm_knob/` | ADC reading and knob-to-RPM mapping |
| `components/operator_panel/` | Menu, screens and buttons |
| `components/hd44780/` | LCD driver for the PCF8574 I2C backpack |
| `test/` | PC tests |
| `tools/` | Scripts that build and check the release binary |

## Running the tests

The pure C modules are tested on a PC with CMake 3.16+ and a C99 compiler:

```bash
cmake -S test -B build/test
cmake --build build/test
ctest --test-dir build/test --output-on-failure
```

Tests are built with `-Wall -Wextra -Werror -pedantic`, so warnings fail the
build. New logic that does not need ESP-IDF belongs in a pure C module with
a test in `test/`.

To check the firmware still builds, use ESP-IDF 5.3 or later:

```bash
idf.py set-target esp32
idf.py build
```

CI runs both on every push and pull request; a pull request needs CI green
before it is merged.
