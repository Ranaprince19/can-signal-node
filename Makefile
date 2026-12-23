CC       ?= gcc
ARM_CC   := arm-none-eabi-gcc
WARN     := -std=c11 -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror
LIB      := src/ring_buffer.c src/can_signal.c src/engine_msg.c
FW       := firmware/startup.c firmware/uart.c firmware/main.c
HEADERS  := $(wildcard src/*.h firmware/*.h)
ARMFLAGS := -mcpu=cortex-m3 -mthumb -Os -g -ffreestanding -nostdlib -DQEMU_EXIT

.PHONY: all test firmware run lint clean
all: test run

test: build/test_all
	./build/test_all

build/test_all: $(LIB) tests/test_all.c $(HEADERS)
	@mkdir -p build
	$(CC) $(WARN) -g -fsanitize=address,undefined -Isrc $(LIB) tests/test_all.c -o $@

firmware: build/firmware.elf
	arm-none-eabi-size $<

build/firmware.elf: $(LIB) $(FW) firmware/lm3s6965.ld $(HEADERS)
	@mkdir -p build
	$(ARM_CC) $(WARN) $(ARMFLAGS) -Isrc -Ifirmware $(LIB) $(FW) -T firmware/lm3s6965.ld -lgcc -o $@

run: firmware
	python3 tools/check_firmware.py build/firmware.elf

lint:
	cppcheck --enable=warning,style,performance,portability --error-exitcode=1 \
	  --suppress=missingIncludeSystem --inline-suppr -Isrc -Ifirmware src firmware

clean:
	rm -rf build
