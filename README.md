# Embedded C Core

**Project Orion** combines six reusable C modules, a host-side event logger and
two bare-metal firmware examples for the Arduino Uno R3. The host demo uses C
to process commands, Python to import CSV logs into SQLite, and SQL to explain
which commands the device model accepted or rejected.

In the [sample run](examples/report.txt), the state machine accepts two
`START` requests and rejects two others. The log preserves the state before
and after each request so you can see why.

[Quick start](#quick-start) · [CSV logs](#c-event-logging) · [Python](#python-importer) ·
[SQLite](#sqlite-schema) · [SQL reports](#sql-reports) · [AVR firmware](#arduino-uno-r3-firmware) ·
[C modules](#embedded-c-modules) · [C API](#c-api-reference) · [Downloads](#guides-and-downloads)

## Quick start

Run the commands from the repository root. The host demo runs without a board.

### Read the sample report

Open the [sample CSV](examples/events.csv) and [report](examples/report.txt)
directly, or run the four SQL queries with Python 3.8+ and its standard-library
`sqlite3` module.

```sh
python3 demo/report.py
```

On Windows with the Python launcher, use `py demo\report.py`.

[report.py](demo/report.py) opens the database in **read-only mode** and prints
the path it chose. A fresh checkout uses [examples/device.db](examples/device.db).
Once `build/device.db` exists, reports use that file. The sample database stays
separate from your run history.

### Generate a new log and import it

For the full demo on Linux, use GCC with C11 support, GNU Make, Python 3.8+
and SQLite 3.24+ for `UPSERT` support. SQLite runs inside the Python process.
No database server, separate SQLite shell or third-party Python packages are required.

```sh
make test
make demo
```

| Command | Effect |
| --- | --- |
| `make test` | Builds and runs the six C unit test programs. |
| `make demo` | Builds the logger, processes [commands.txt](demo/commands.txt), imports one run and prints the report. |
| `make report` | Runs the four queries again without recording another run. |
| `make clean` | Removes the host executables and keeps the CSV logs and SQLite history. |

The supplied commands produce **9 attempts, 7 accepted events and 2 rejections**.
Each successful run creates `build/logs/<run_id>.csv` and adds records to
`build/device.db`. Git ignores these local outputs.

## How the data flows

```mermaid
flowchart TD
    commands["demo/commands.txt"] --> device["C parser and state machine"]
    device --> csv["Event logger · one CSV per run"]
    csv --> importer["Python importer · demo/run.py"]
    manual["demo/led_observations.csv"] --> importer
    importer --> db[("SQLite · build/device.db")]
    db --> report["demo/report.py · four SQL queries"]
```

The host logger records state transitions automatically.
The [LED observations](demo/led_observations.csv)
come from visual checks of the physical board. The firmware runs independently
and has no live command or telemetry connection to the host.

## C event logging

The [C logger](demo/device_log.c) links the [command parser](src/command_parser.c)
and [finite state machine](src/device_fsm.c). Each run starts in `OFF`.
The logger reads one line at a time from standard input with `fgets`, parses the
text in place and maps the command name to a `device_event_t` value.

[commands.txt](demo/commands.txt) accepts one uppercase event per line, with no
arguments. Valid names are `POWER_ON`, `POWER_OFF`, `START`, `STOP`, `FAULT` and
`RESET`. Each line may contain up to 126 bytes, including its line ending.

For every recognized event, the logger saves the current state, calls
`device_fsm_handle_event` once, reads the resulting state and writes five fields
with `fprintf`. Here are steps 2–5 of the [sample log](examples/events.csv).

```csv
step,event_name,state_before,state_after,accepted
2,START,IDLE,RUNNING,1
3,START,RUNNING,RUNNING,0
4,FAULT,RUNNING,ERROR,1
5,START,ERROR,ERROR,0
```

- **Step 2** starts the device from `IDLE`.
- **Step 3** rejects a second `START` because the device is already running.
- **Step 4** accepts `FAULT` and enters `ERROR`. The flag `accepted = 1` means
  a transition rule matched, even when the new state represents a fault.
- **Step 5** rejects `START` in `ERROR`. In step 6, `RESET` returns the model
  to `IDLE`, where `START` is legal again.

A rejected transition is a valid log entry with `accepted = 0` and unchanged
state. The logger rejects an empty file, an unknown command, a blank line,
an extra argument or an oversized line before import. This keeps malformed
input out of rejection counts.

## Python importer

[demo/run.py](demo/run.py) manages a complete execution using the Python
standard library.

1. **Identify the run.** Generate one UTC timestamp before starting the C
   process. Use it for the log filename and every event row in that run.
2. **Run the logger.** Open `commands.txt` and pass it to the C executable
   through `subprocess.run(..., stdin=commands, check=True)`. The logger
   creates a new `.part` file in exclusive mode. Python renames it to `.csv`
   only after the process exits successfully. A failed run can leave a
   partial file, which the importer skips.
3. **Load both CSV files.** Open `build/device.db` with `sqlite3.connect`,
   apply [schema.sql](demo/schema.sql) and read the files with `csv.DictReader`.
   Convert numeric fields to integers and bind values to SQL placeholders.
4. **Commit the import.** Insert event rows and upsert manual LED observations
   in one transaction. On an import error, SQLite rolls back both sets of data
   changes. The completed CSV remains available for diagnosis.

### Where does `run_id` come from?

The C logger writes **five columns**. Python supplies the sixth value,
`run_id`, during the database insert. The importer binds the six values
separately from the SQL statement, using one `?` placeholder per column.

```python
db.execute(
    """INSERT INTO device_events
       (run_id, step, event_name, state_before, state_after, accepted)
       VALUES (?, ?, ?, ?, ?, ?)""",
    (run_id, int(row["step"]), row["event_name"], row["state_before"],
     row["state_after"], int(row["accepted"])),
)
```

Step 3 of the sample run shows the same event in both formats.

```text
CSV     3,START,RUNNING,RUNNING,0
SQLite  20261218T171855417969Z,3,START,RUNNING,RUNNING,0
```

Python generates this ID with `datetime.now(timezone.utc).strftime("%Y%m%dT%H%M%S%fZ")`.
It records the **start of the host run**, here `2026-12-18 17:18:55.417969 UTC`.
Within the run, `step` records execution order. The log contains no per-event
timing measurements.

## SQLite schema

SQLite is a relational database engine that stores the tables and indexes
in a local file. Python's `sqlite3` module runs SQL against that file.
The [schema](demo/schema.sql) defines two tables with different lifecycles.

| Table | Primary key | What one row represents | On the next run |
| --- | --- | --- | --- |
| `device_events` | `(run_id, step)` | One recognized event, its state before and after, and the acceptance flag | Append a new sequence under a new `run_id`. |
| `led_observations` | `test_id` | One firmware test with expected and observed LED behavior | Insert a new test or update the existing test with the same ID. |

The composite key lets different runs each have a step 3 while preventing
duplicate steps within one run. All event fields are required. SQL `CHECK`
constraints enforce positive steps, a binary acceptance flag and unchanged
state on rejection. The transition rules themselves live in C.

The LED import uses `ON CONFLICT(test_id) DO UPDATE`. Editing an observation
and rerunning the demo updates that test in place. A new ID adds a row.

## SQL reports

[demo/report.py](demo/report.py) executes the statements in
[demo/queries.sql](demo/queries.sql) against the selected SQLite database.

| Query | Question | SQL operations |
| --- | --- | --- |
| 1 | What happened in the latest run? | Filter by `MAX(run_id)` and order by `step`. |
| 2 | Which requests were rejected, and in which states? | Filter by `accepted = 0`, group by previous state and event, then count. |
| 3 | How do runs compare, including runs with zero rejections? | Group by `run_id`, count attempts and sum the acceptance flags. |
| 4 | Did the two physical LED checks match expectations? | Use `CASE` to compare `expected` and `observed` and return `PASS` or `REVIEW`. |

### Find the rejected commands

```sql
SELECT state_before, event_name, COUNT(*) AS rejections
FROM device_events
WHERE run_id = (SELECT MAX(run_id) FROM device_events)
  AND accepted = 0
GROUP BY state_before, event_name
ORDER BY rejections DESC, state_before, event_name;
```

| state_before | event_name | rejections |
| --- | --- | ---: |
| ERROR | START | 1 |
| RUNNING | START | 1 |

SQLite compares `run_id` as text. Python formats each timestamp with fixed-width
UTC fields from year through microseconds. The `T` separator and `Z` suffix
occupy identical positions, so the largest value sorts last chronologically
as long as the host clock is consistent.

### Compare executions

```sql
SELECT run_id, COUNT(*) AS attempts, SUM(accepted) AS accepted_count,
       COUNT(*) - SUM(accepted) AS rejected_count
FROM device_events
GROUP BY run_id
ORDER BY run_id DESC;
```

Each accepted event contributes one to `SUM(accepted)`. Counting all rows
before subtracting the accepted events keeps runs with zero rejections in the report.

To reproduce the comparison, run `make demo` with the original commands.
Then change **line 3** of [commands.txt](demo/commands.txt) from `START` to
`STOP` and run `make demo` again. Restore the original line after the experiment.

| Scenario | Attempts | Accepted | Rejected |
| --- | ---: | ---: | ---: |
| Original commands | 9 | 7 | 2 |
| Line 3 changed to `STOP` | 9 | 8 | 1 |

`STOP` returns the model to `IDLE`. The following `FAULT` is valid from
`IDLE`, so the `START` request at step 5 is still rejected. Both runs remain in
the database. Use `make report` to inspect them without adding a third run.

## Arduino Uno R3 firmware

Two independent AVR programs use bit masks to configure `PB5` (digital pin 13)
as an output through `DDRB` and drive the built-in **L** LED through `PORTB`.
The [hardware guide](Orion-UNO-LED/README.md) covers building, uploading
and verifying each image.

| Source | Firmware image | Behavior |
| --- | --- | --- |
| [led_on.c](Orion-UNO-LED/examples/led_on.c) | `led_on.hex` | Set the output high once and hold it. |
| [main.c](Orion-UNO-LED/src/main.c) | `main.hex` | Alternate 500 ms high and 500 ms low for a nominal 1 Hz blink. |

With AVR-GCC, AVR Libc and AVR Binutils installed, build both images for
the ATmega328P and inspect their sizes from the repository root.

```sh
make -C Orion-UNO-LED on blink
make -C Orion-UNO-LED size-on size
```

These commands generate ELF and Intel HEX files locally. Uploading a selected
image is a separate operation that replaces the previous application on the board.

## Guides and downloads

- [Technical interview guide (PDF)](docs/Orion-Technical-Interview.pdf)
- [Interactive study guide (HTML)](docs/Orion-Study-Lab.html) — download and open locally in a browser.
- [Standalone Project Orion package (ZIP)](docs/Project-Orion-SQL.zip) — includes a Makefile, sample data and a Hebrew guide. The archive places the library inside `embedded-c-core/`. In this repository the library is at the root.

## Embedded C modules

Each component has a [public header](include/), an [implementation](src/) and
a [unit test program](tests/). All six use caller-provided or fixed-size
storage. The host logger links the Command Parser and Device Finite State
Machine. The other four modules have their own tests.

### Ring Buffer

A fixed-capacity byte queue with constant-time push and pop operations.

- FIFO data handling
- Caller-provided storage with no heap allocation
- Full and empty state detection
- Index wraparound
- Input validation
- Unit tests using `assert`
- Strict compiler warnings
- Logical buffer clearing and reuse

### Command Parser

A fixed-capacity command parser that separates a mutable input string into a
command and arguments without dynamic memory allocation.

- In-place parsing
- Up to four command arguments
- Space, tab, carriage-return, and newline handling
- Empty-input validation
- Maximum-argument validation
- Caller-owned input storage
- Unit tests using `assert`

### Device Finite State Machine

A table-driven finite state machine that models device states, events, valid
transitions, fault handling, and invalid-event rejection.

- Explicit device states and events using enums
- Table-driven state transitions
- Normal power and execution lifecycle
- Fault and reset handling
- Invalid-transition rejection
- State preservation after invalid events
- Null-pointer validation
- Unit tests covering every valid transition

### Bit Utilities

A reusable set of 8-bit bit-manipulation utilities for setting, clearing,
toggling, and testing individual bits.

- Set individual bits
- Clear individual bits
- Toggle individual bits
- Test whether a bit is set
- Bit-mask generation using left shifts
- Invalid bit-index validation
- Fixed-width `uint8_t` operations
- Unit tests covering normal and invalid inputs

### Checksum

An 8-bit additive checksum component for detecting changes or corruption in
byte-oriented data.

- Additive checksum calculation over byte buffers
- Fixed-width `uint8_t` result
- Natural 8-bit wraparound behavior
- Read-only input using `const`
- Explicit buffer length
- Null-pointer validation
- Zero-length input handling
- Unit tests covering normal, wraparound, and invalid inputs

### CRC-8

A CRC-8 error-detection component using polynomial `0x07` to detect data
corruption in byte-oriented communication.

- CRC-8 calculation over byte buffers
- Polynomial `0x07`
- Bit-by-bit processing using shifts and XOR
- MSB testing with bit masks
- Read-only input using `const`
- Explicit buffer length
- Null-pointer validation
- Zero-length input handling
- Unit tests covering known CRC values and invalid inputs

## Project structure

```text
embedded-c-core/
├── demo/
│   ├── commands.txt          # Scripted input for the host demo
│   ├── device_log.c          # Event validation, state transitions and CSV output
│   ├── led_observations.csv  # Manual hardware test results
│   ├── run.py                # Execution and transactional import
│   ├── schema.sql            # Tables, keys and constraints
│   ├── queries.sql           # Four analysis queries
│   └── report.py             # Read-only report runner
├── docs/             # Guides and standalone package
├── examples/
│   ├── events.csv
│   ├── device.db
│   └── report.txt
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
├── .gitattributes
└── .gitignore
```

## Build and test the C library

The default target builds six executables using GCC with `-std=c11 -Wall -Wextra -Werror -pedantic`.

```bash
make
```

### Run tests

```bash
make test
```

A successful run prints the following messages.

```text
All ring buffer tests passed.
All command parser tests passed.
All device FSM tests passed.
All bit utils tests passed.
All checksum tests passed.
All CRC-8 tests passed.
```

### Clean host executables

```bash
make clean
```

## C API reference

<details>
<summary>Show function signatures for all six modules</summary>

### Ring Buffer API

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

### Command Parser API

```c
bool command_parser_parse(
    char *input,
    parsed_command_t *parsed_command
);
```

### Device FSM API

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

### Bit Utilities API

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

### Checksum API

```c
uint8_t checksum8(
    const uint8_t *data,
    size_t length
);
```

### CRC-8 API

```c
uint8_t crc8(
    const uint8_t *data,
    size_t length
);
```

</details>

## Concepts demonstrated

<details>
<summary>C and embedded software</summary>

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
- AVR cross-compilation, Intel HEX generation and direct GPIO register access

</details>

### Logging and data analysis

- C standard I/O, bounded line reads and exclusive log creation
- Python subprocess management, CSV parsing and parameterized SQL
- SQLite composite keys, integrity constraints, transactions and upserts
- SQL subqueries, grouping, conditional expressions and aggregate reports
