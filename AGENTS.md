# Repository Guidelines

Run commands from the repository root. The C library, Project Orion host demo,
and Arduino Uno firmware have separate build and verification steps.

## C library

- Keep public declarations in `include/<module>.h`, implementations in
  `src/<module>.c`, and tests in `tests/test_<module>.c`. Update the API
  examples in `README.md` when signatures or behavior change.
- Follow the existing C11 style with four spaces, braces on their own lines,
  `snake_case` names, and `static` helpers. Keep the GCC flags
  `-Wall -Wextra -Werror -pedantic` enabled.
- Use fixed-capacity, caller-owned storage and avoid heap allocation. Use
  `uint8_t` for bytes, `size_t` for lengths, and `const` for read-only input.
  The parser modifies its input in place. Its tokens point into that buffer,
  so callers must keep the buffer alive while using them.
- Add `assert` cases for normal, boundary, and invalid inputs. Call each test
  from the test file's `main`. For a new module, add a build rule, include the
  binary in `TEST_TARGETS` and `.gitignore`, and run it in the `test` recipe.
- `make` builds the test binaries. Run `make test` to execute all six suites.
  For a focused check, use `make test_ring_buffer && ./test_ring_buffer`.

## Project Orion host demo

Use GCC, Make, Python 3.8+ and Python's `sqlite3` module with SQLite 3.24+.
After parser, state machine, or demo changes, check the full pipeline.

- `make demo` feeds `demo/commands.txt` to the C logger, writes a timestamped
  CSV under `build/logs/`, imports it into `build/device.db`, and prints a report.
  The default run has seven accepted events and two rejected `START` events.
  Rejection must preserve the state. Malformed input stops the logger.
- Keep the enum mappings in `demo/device_log.c` aligned with `include/device_fsm.h`.
  For log format changes, check `demo/run.py`, `demo/schema.sql`, and
  `demo/queries.sql` together. Events use the key `(run_id, step)`.
- `make report` reads the local database or falls back to `examples/device.db`.
  `make clean` preserves run history. Use a temporary copy without `build/` for
  a fresh database. Keep generated runs separate from the tracked samples in
  `examples/`.

## Uno R3 firmware

With AVR-GCC, AVR Libc, and AVR Binutils, run `make -C Orion-UNO-LED on blink`
to build both ATmega328P images and `make -C Orion-UNO-LED size-on size` to
inspect them. Each program has its own `main`. These commands leave the board
unchanged. The host demo runs independently. Only update
`demo/led_observations.csv` from actual hardware observations.
