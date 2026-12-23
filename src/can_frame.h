#ifndef CAN_FRAME_H
#define CAN_FRAME_H

#include <stdint.h>

#define CAN_MAX_DLC 8u

/* Classic CAN data frame: 11-bit identifier and up to 8 data bytes. */
typedef struct {
    uint16_t id;
    uint8_t dlc;
    uint8_t data[CAN_MAX_DLC];
} can_frame_t;

#endif
