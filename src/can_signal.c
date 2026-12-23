#include "can_signal.h"

static bool signal_fits(uint8_t start_bit, uint8_t length)
{
    return (length >= 1u) && (length <= 32u) && (((uint32_t)start_bit + length) <= 64u);
}

bool can_signal_pack(uint8_t data[8], uint8_t start_bit, uint8_t length, uint32_t value)
{
    if (!signal_fits(start_bit, length)) {
        return false;
    }
    if ((length < 32u) && ((value >> length) != 0u)) {
        return false;   /* value needs more bits than the signal has */
    }
    for (uint8_t i = 0u; i < length; i++) {
        uint8_t bit = (uint8_t)(start_bit + i);
        uint8_t mask = (uint8_t)(1u << (bit % 8u));

        if (((value >> i) & 1u) != 0u) {
            data[bit / 8u] |= mask;
        } else {
            data[bit / 8u] &= (uint8_t)~mask;
        }
    }
    return true;
}

bool can_signal_unpack(const uint8_t data[8], uint8_t start_bit, uint8_t length, uint32_t *value)
{
    uint32_t result = 0u;

    if (!signal_fits(start_bit, length)) {
        return false;
    }
    for (uint8_t i = 0u; i < length; i++) {
        uint8_t bit = (uint8_t)(start_bit + i);

        result |= (((uint32_t)data[bit / 8u] >> (bit % 8u)) & 1u) << i;
    }
    *value = result;
    return true;
}

uint8_t crc8_j1850(const uint8_t *bytes, size_t length)
{
    uint8_t crc = 0xFFu;

    while (length-- > 0u) {
        crc ^= *bytes++;
        for (uint8_t bit = 0u; bit < 8u; bit++) {
            if ((crc & 0x80u) != 0u) {
                crc = (uint8_t)(((uint32_t)crc << 1) ^ 0x1Du);
            } else {
                crc = (uint8_t)(crc << 1);
            }
        }
    }
    return crc ^ 0xFFu;
}
