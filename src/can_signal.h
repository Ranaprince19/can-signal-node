#ifndef CAN_SIGNAL_H
#define CAN_SIGNAL_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/*
 * Pack or unpack an unsigned signal of 1 to 32 bits anywhere in 8 data bytes.
 * Little-endian ("Intel") bit order: bit n is bit (n % 8) of byte (n / 8).
 * Both return false, and change nothing, if the signal does not fit.
 */
bool can_signal_pack(uint8_t data[8], uint8_t start_bit, uint8_t length, uint32_t value);
bool can_signal_unpack(const uint8_t data[8], uint8_t start_bit, uint8_t length, uint32_t *value);

/* CRC-8 SAE J1850: polynomial 0x1D, initial value 0xFF, final XOR 0xFF. */
uint8_t crc8_j1850(const uint8_t *bytes, size_t length);

#endif
