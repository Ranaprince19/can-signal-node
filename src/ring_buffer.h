#ifndef RING_BUFFER_H
#define RING_BUFFER_H

#include <stdbool.h>
#include <stdint.h>
#include "can_frame.h"

/* Must be a power of two, so an index can wrap with "& (SIZE - 1)". */
#define RB_SIZE 16u

/*
 * Fixed-size FIFO of CAN frames with no dynamic memory.
 * Safe for one producer (an interrupt) and one consumer (the main loop) on a
 * single-core MCU: only the producer writes head, only the consumer writes tail.
 */
typedef struct {
    can_frame_t frames[RB_SIZE];
    volatile uint32_t head;     /* total frames written */
    volatile uint32_t tail;     /* total frames read */
    volatile uint32_t dropped;  /* frames refused because the buffer was full */
} ring_buffer_t;

void rb_init(ring_buffer_t *rb);
bool rb_push(ring_buffer_t *rb, const can_frame_t *frame);
bool rb_pop(ring_buffer_t *rb, can_frame_t *out);
uint32_t rb_count(const ring_buffer_t *rb);

#endif
