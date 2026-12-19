MCU := atmega328p
CC := avr-gcc
OBJCOPY := avr-objcopy
SIZE := avr-size
CFLAGS := -mmcu=$(MCU) -std=c11 -Os -Wall -Wextra -Werror

.PHONY: all blink on size size-on clean

all: blink

blink: main.hex

on: led_on.hex

main.elf: src/main.c Makefile
	$(CC) $(CFLAGS) -o $@ $<

led_on.elf: examples/led_on.c Makefile
	$(CC) $(CFLAGS) -o $@ $<

%.hex: %.elf
	$(OBJCOPY) -O ihex -R .eeprom $< $@

size: main.elf
	$(SIZE) $<

size-on: led_on.elf
	$(SIZE) $<

clean:
	rm -f main.elf main.hex led_on.elf led_on.hex
