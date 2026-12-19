# Embedded C Core

A collection of low-level C components designed to practice and demonstrate
embedded software development concepts.

## Project Orion

The [host demo](demo/) connects the command parser and device state machine.
It logs each event to CSV and imports the log into SQLite for analysis. The
[Arduino Uno R3 firmware](Orion-UNO-LED/) controls the built-in LED independently.
The two LED results in [the observations file](demo/led_observations.csv) came
from visual checks on the board. The host demo does not send commands to the LED.

### Run the host demo

From the repository root, use GCC, Make, Python 3.8+ and the Python
`sqlite3` module with SQLite 3.24 or later. No Arduino is required.

```sh
make test
make demo
make report
```

- `make test` runs the six C test programs.
- `make demo` reads [commands.txt](demo/commands.txt), writes a timestamped
  CSV in `build/logs/`, imports it into `build/device.db` and prints the report.
- `make report` runs the [four SQL queries](demo/queries.sql) without adding a run.
  Before the first run it reads the [sample database](examples/device.db).
  You can also run `python3 demo/report.py` or `py demo\report.py` on Windows.

The [sample report](examples/report.txt) shows nine events, seven accepted
and two rejected. Both rejected START requests preserve the previous state,
once in RUNNING and once in ERROR. The [schema](demo/schema.sql) identifies each
event by the pair `(run_id, step)`. Repeating the demo retains earlier runs
and updates the two manual observations by test ID.

### Build the two AVR examples

With AVR-GCC, AVR Libc and AVR Binutils installed, run the following commands
from the repository root to generate the firmware images without flashing a board.

```sh
make -C Orion-UNO-LED on
make -C Orion-UNO-LED blink
```

### Guides and downloads

- [Technical interview guide (PDF)](docs/Orion-Technical-Interview.pdf)
- [Interactive study guide (HTML)](docs/Orion-Study-Lab.html) — download and open locally in a browser.
- [Standalone Project Orion package (ZIP)](docs/Project-Orion-SQL.zip) — the original
  package includes its own Makefile, sample data and Hebrew guide. The standalone
  package places the library in `embedded-c-core/`. In this repository the library
  is at the root.

## Ring Buffer

The first component is a fixed-capacity byte ring buffer implemented without
dynamic memory allocation.

### Features

- FIFO data handling
- Caller-provided static storage
- Full and empty state detection
- Index wraparound
- Input validation
- Unit tests using `assert`
- Strict compiler warnings
- Logical buffer clearing and reuse

## Command Parser

A fixed-capacity command parser that separates a mutable input string into a
command and arguments without dynamic memory allocation.

### Features

- In-place parsing
- Up to four command arguments
- Space, tab, carriage-return, and newline handling
- Empty-input validation
- Maximum-argument validation
- Caller-owned input storage
- Unit tests using `assert`

## Device Finite State Machine

A table-driven finite state machine that models device states, events, valid
transitions, fault handling, and invalid-event rejection.

### Features

- Explicit device states and events using enums
- Table-driven state transitions
- Normal power and execution lifecycle
- Fault and reset handling
- Invalid-transition rejection
- State preservation after invalid events
- Null-pointer validation
- Unit tests covering every valid transition

## Bit Utilities

A reusable set of 8-bit bit-manipulation utilities for setting, clearing,
toggling, and testing individual bits.

### Features

- Set individual bits
- Clear individual bits
- Toggle individual bits
- Test whether a bit is set
- Bit-mask generation using left shifts
- Invalid bit-index validation
- Fixed-width `uint8_t` operations
- Unit tests covering normal and invalid inputs

## Checksum

An 8-bit additive checksum component for detecting changes or corruption in
byte-oriented data.

### Features

- Additive checksum calculation over byte buffers
- Fixed-width `uint8_t` result
- Natural 8-bit wraparound behavior
- Read-only input using `const`
- Explicit buffer length
- Null-pointer validation
- Zero-length input handling
- Unit tests covering normal, wraparound, and invalid inputs

## CRC-8

A CRC-8 error-detection component using polynomial `0x07` to detect data
corruption in byte-oriented communication.

### Features

- CRC-8 calculation over byte buffers
- Polynomial `0x07`
- Bit-by-bit processing using shifts and XOR
- MSB testing with bit masks
- Read-only input using `const`
- Explicit buffer length
- Null-pointer validation
- Zero-length input handling
- Unit tests covering known CRC values and invalid inputs

## Project Structure

```text
embedded-c-core/
├── demo/             # Host logger, importer and SQL
├── docs/             # Guides and standalone package
├── examples/         # Sample CSV, SQLite database and report
├── Orion-UNO-LED/    # Independent AVR firmware examples
├── include/
│   ├── bit_utils.h
│   ├── checksum.h
│   ├── command_parser.h
│   ├── crc8.h
│   ├── device_fsm.h
│   └── ring_buffer.h
├── src/
│   ├── bit_utils.c
│   ├── checksum.c
│   ├── command_parser.c
│   ├── crc8.c
│   ├── device_fsm.c
│   └── ring_buffer.c
├── tests/
│   ├── test_bit_utils.c
│   ├── test_checksum.c
│   ├── test_command_parser.c
│   ├── test_crc8.c
│   ├── test_device_fsm.c
│   └── test_ring_buffer.c
├── Makefile
├── README.md
└── .gitignore
```

## Build

```bash
make
```

## Run Tests

```bash
make test
```

Expected output:

```text
All ring buffer tests passed.
All command parser tests passed.
All device FSM tests passed.
All bit utils tests passed.
All checksum tests passed.
All CRC-8 tests passed.
```

## Clean Build Files

```bash
make clean
```

## Ring Buffer API

```c
bool ring_buffer_init(
    ring_buffer_t *ring_buffer,
    uint8_t *storage,
    size_t capacity
);

bool ring_buffer_push(
    ring_buffer_t *ring_buffer,
    uint8_t value
);

bool ring_buffer_pop(
    ring_buffer_t *ring_buffer,
    uint8_t *value
);

void ring_buffer_clear(
    ring_buffer_t *ring_buffer
);

bool ring_buffer_is_empty(
    const ring_buffer_t *ring_buffer
);

bool ring_buffer_is_full(
    const ring_buffer_t *ring_buffer
);

size_t ring_buffer_size(
    const ring_buffer_t *ring_buffer
);
```
## Command Parser API

```c
bool command_parser_parse(
    char *input,
    parsed_command_t *parsed_command
);
```

## Device FSM API

```c
void device_fsm_init(
    device_fsm_t *fsm
);

bool device_fsm_handle_event(
    device_fsm_t *fsm,
    device_event_t event
);

device_state_t device_fsm_get_state(
    const device_fsm_t *fsm
);
```

## Bit Utilities API

```c
uint8_t bit_set(
    uint8_t value,
    uint8_t bit
);

uint8_t bit_clear(
    uint8_t value,
    uint8_t bit
);

uint8_t bit_toggle(
    uint8_t value,
    uint8_t bit
);

bool bit_is_set(
    uint8_t value,
    uint8_t bit
);
```
## Checksum API

```c
uint8_t checksum8(
    const uint8_t *data,
    size_t length
);
```
## CRC-8 API

```c
uint8_t crc8(
    const uint8_t *data,
    size_t length
);
```

## Concepts Demonstrated

- Pointers
- Structures
- Fixed-width integer types
- Output parameters
- Caller-provided fixed-size storage
- No dynamic memory allocation
- FIFO data structures
- Modular arithmetic
- Header and source file separation
- Defensive input validation
- Automated builds with Make
- In-place string parsing
- String tokenization
- Fixed-capacity argument handling
- Boundary testing
- Enumerations for states and events
- Finite state machine design
- Table-driven state transitions
- Valid and invalid transition handling
- State preservation after rejected events
- Bitwise AND, OR, XOR, and NOT
- Bit masks
- Left-shift operations
- Set, clear, toggle, and test bit operations
- Invalid bit-index handling
- Additive checksum calculation
- Byte-buffer processing
- Read-only buffers using const
- Pointer-and-length APIs
- Unsigned 8-bit wraparound
- Data-integrity error detection
- CRC-8 error detection
- Polynomial-based data integrity checks
- MSB testing using bit masks
- Bit-by-bit CRC processing
- XOR and left-shift based algorithms
