#ifndef ENGINE_MSG_H
#define ENGINE_MSG_H

#include <stdbool.h>
#include <stdint.h>
#include "can_frame.h"

#define ENGINE_MSG_ID 0x100u

/* Engine status in physical units. Integers only: Cortex-M3 has no FPU. */
typedef struct {
    uint16_t rpm;         /* 0 to 16383 rpm */
    int16_t coolant_c;    /* -40 to 215 degrees C */
    uint16_t speed_dkmh;  /* 0.1 km/h per unit */
    uint8_t counter;      /* 0 to 15, goes up by one per message */
} engine_status_t;

typedef enum {
    MSG_OK = 0,
    MSG_WRONG_ID,
    MSG_WRONG_LENGTH,
    MSG_BAD_CRC
} msg_result_t;

bool engine_msg_encode(const engine_status_t *status, can_frame_t *frame);
msg_result_t engine_msg_decode(const can_frame_t *frame, engine_status_t *status);

/* Valid messages missing between two rolling counters (up to 15). */
uint8_t engine_msg_missed(uint8_t previous, uint8_t current);

#endif
