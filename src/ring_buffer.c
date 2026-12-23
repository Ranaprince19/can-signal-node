#include "ring_buffer.h"

/* Stops the compiler moving the frame copy to the other side of the index update. */
#define COMPILER_BARRIER() __asm__ volatile("" : : : "memory")

void rb_init(ring_buffer_t *rb)
{
    rb->head = 0u;
    rb->tail = 0u;
    rb->dropped = 0u;
}

uint32_t rb_count(const ring_buffer_t *rb)
{
    uint32_t head = rb->head;
    uint32_t tail = rb->tail;

    /* Unsigned subtraction stays correct even after head wraps past 2^32. */
    return head - tail;
}

bool rb_push(ring_buffer_t *rb, const can_frame_t *frame)
{
    uint32_t head = rb->head;

    if (rb_count(rb) == RB_SIZE) {
        rb->dropped = rb->dropped + 1u;
        return false;
    }
    rb->frames[head & (RB_SIZE - 1u)] = *frame;
    COMPILER_BARRIER();
    rb->head = head + 1u;   /* publish only after the frame is stored */
    return true;
}

bool rb_pop(ring_buffer_t *rb, can_frame_t *out)
{
    uint32_t tail = rb->tail;

    if (rb_count(rb) == 0u) {
        return false;
    }
    *out = rb->frames[tail & (RB_SIZE - 1u)];
    COMPILER_BARRIER();
    rb->tail = tail + 1u;   /* free the slot only after it is copied out */
    return true;
}
