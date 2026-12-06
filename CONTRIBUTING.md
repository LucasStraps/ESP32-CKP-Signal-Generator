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

Please use the project's vocabulary in code, comments, logs and LCD text:
trigger pattern, tooth position, gap, CMP edge, engine cycle, Stopped,
Operator panel, RPM knob (see [Terms](README.md#terms)).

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
