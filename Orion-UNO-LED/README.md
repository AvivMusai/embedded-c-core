# Arduino Uno R3 LED examples

Two bare-metal AVR programs drive the built-in **L** LED on an Arduino Uno R3
(ATmega328P, 16 MHz). They use direct register access through AVR Libc.
Each program has its own `main`. Upload one image at a time.

| Source | Output file | Expected behavior |
| --- | --- | --- |
| [examples/led_on.c](examples/led_on.c) | `led_on.hex` | LED stays on |
| [src/main.c](src/main.c) | `main.hex` | LED alternates between high and low every 500 ms |

Both programs set bit 5 of `DDRB` to configure PB5 (digital pin 13) as an
output. Writing that bit in `PORTB` changes the output level and preserves
the other bits. The steady program writes once. The blinking program uses
two blocking delays for a nominal 1 Hz cycle with a 50% duty cycle.

## Build

Install GNU Make, AVR-GCC, AVR Binutils and AVR Libc. From the repository root,
build and inspect both images with the following commands.

```sh
make -C Orion-UNO-LED on blink
make -C Orion-UNO-LED size-on size
```

The build creates an ELF executable for each program. `avr-objcopy` exports
the Flash data as Intel HEX. Building alone leaves the board unchanged.

## Upload and check the LED

Connect the board over USB to the machine running Arduino CLI. If you build
on a remote machine, first copy the selected HEX file to the upload machine.
Run the following commands in the directory containing the HEX file.

```sh
arduino-cli core update-index
arduino-cli core install arduino:avr
arduino-cli board list
```

Check that the board is an Uno R3. Replace `PORT` with the serial port listed
for that board. **Uploading replaces the application on the board.** The
following command programs the blinking version. For steady light, substitute
`led_on.hex`.

```sh
arduino-cli upload -p PORT -b arduino:avr:uno --input-file main.hex --verify
```

Verification checks the programmed image. Inspect the **L** LED beside D13
to check behavior. **ON** indicates power and **RX** and **TX** indicate
serial activity.

## Relationship to the host demo

The two source files reproduce successive versions of the same lab program.
The [manual observations](../demo/led_observations.csv) record the visible
behavior in each experiment. No frequency measurement was taken. The host
state machine runs independently of these programs.

[Uno R3 board reference](https://docs.arduino.cc/hardware/uno-rev3/) ·
[AVR Libc delay functions](https://avrdudes.github.io/avr-libc/avr-libc-user-manual/group__util__delay.html)
