#include <stdio.h>
#include <string.h>
#include "can_signal.h"
#include "engine_msg.h"
#include "ring_buffer.h"

static int checks;
static int failures;

#define CHECK(condition)                                              \
    do {                                                              \
        checks++;                                                     \
        if (!(condition)) {                                           \
            failures++;                                               \
            printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #condition); \
        }                                                             \
    } while (0)

static void test_ring_buffer(void)
{
    ring_buffer_t rb;
    can_frame_t in = { 0 };
    can_frame_t out = { 0 };

    rb_init(&rb);
    CHECK(!rb_pop(&rb, &out));

    for (uint16_t i = 0u; i < RB_SIZE; i++) {
        in.id = i;
        CHECK(rb_push(&rb, &in));
    }
    CHECK(rb_count(&rb) == RB_SIZE);
    CHECK(!rb_push(&rb, &in));
    CHECK(rb.dropped == 1u);
    for (uint16_t i = 0u; i < RB_SIZE; i++) {
        CHECK(rb_pop(&rb, &out) && (out.id == i));
    }
    CHECK(rb_count(&rb) == 0u);

    /* The indexes must survive wrapping past the largest uint32_t. */
    rb.head = UINT32_MAX - 1u;
    rb.tail = UINT32_MAX - 1u;
    for (uint16_t i = 0u; i < 5u; i++) {
        in.id = i;
        CHECK(rb_push(&rb, &in));
    }
    CHECK(rb_count(&rb) == 5u);
    for (uint16_t i = 0u; i < 5u; i++) {
        CHECK(rb_pop(&rb, &out) && (out.id == i));
    }
}

static void test_signals(void)
{
    uint8_t data[8] = { 0 };
    uint8_t before[8];
    uint32_t value = 0u;

    /* Known answer: 0xABC, 12 bits, from bit 4. */
    CHECK(can_signal_pack(data, 4u, 12u, 0xABCu));
    CHECK((data[0] == 0xC0u) && (data[1] == 0xABu) && (data[2] == 0u));

    /* Every legal position and length, with neighbouring bits set to 1. */
    for (uint8_t length = 1u; length <= 32u; length++) {
        uint32_t max = (length == 32u) ? UINT32_MAX : ((1u << length) - 1u);
        uint32_t pattern = 0xA5A5A5A5u & max;

        for (uint8_t start = 0u; (start + length) <= 64u; start++) {
            bool neighbours_kept = true;

            memset(data, 0xFF, sizeof data);
            CHECK(can_signal_pack(data, start, length, pattern));
            CHECK(can_signal_unpack(data, start, length, &value) && (value == pattern));
            for (uint8_t bit = 0u; bit < 64u; bit++) {
                bool inside = (bit >= start) && (bit < (start + length));
                if (!inside && ((((uint32_t)data[bit / 8u] >> (bit % 8u)) & 1u) == 0u)) {
                    neighbours_kept = false;
                }
            }
            CHECK(neighbours_kept);
        }
    }

    memcpy(before, data, sizeof data);
    CHECK(!can_signal_pack(data, 60u, 8u, 1u));     /* past the last bit */
    CHECK(!can_signal_pack(data, 0u, 0u, 0u));      /* no length */
    CHECK(!can_signal_pack(data, 0u, 33u, 0u));     /* too long */
    CHECK(!can_signal_pack(data, 0u, 4u, 16u));     /* value too big */
    CHECK(!can_signal_unpack(data, 60u, 8u, &value));
    CHECK(memcmp(before, data, sizeof data) == 0);
}

static void test_crc(void)
{
    /* Published check value for CRC-8/SAE-J1850. */
    CHECK(crc8_j1850((const uint8_t *)"123456789", 9u) == 0x4Bu);
}

static void test_engine_message(void)
{
    const engine_status_t in = { .rpm = 3000u, .coolant_c = -40, .speed_dkmh = 1205u, .counter = 9u };
    engine_status_t out = { 0 };
    engine_status_t bad = in;
    can_frame_t frame;
    can_frame_t copy;

    CHECK(engine_msg_encode(&in, &frame));
    CHECK(engine_msg_decode(&frame, &out) == MSG_OK);
    CHECK((out.rpm == in.rpm) && (out.coolant_c == in.coolant_c));
    CHECK((out.speed_dkmh == in.speed_dkmh) && (out.counter == in.counter));

    /* The CRC must catch a flip of any one of the 64 bits. */
    for (uint8_t bit = 0u; bit < 64u; bit++) {
        copy = frame;
        copy.data[bit / 8u] ^= (uint8_t)(1u << (bit % 8u));
        CHECK(engine_msg_decode(&copy, &out) == MSG_BAD_CRC);
    }
    copy = frame;
    copy.id = 0x101u;
    CHECK(engine_msg_decode(&copy, &out) == MSG_WRONG_ID);
    copy = frame;
    copy.dlc = 7u;
    CHECK(engine_msg_decode(&copy, &out) == MSG_WRONG_LENGTH);

    bad.rpm = 16384u;
    CHECK(!engine_msg_encode(&bad, &frame));
    bad = in;
    bad.coolant_c = -41;
    CHECK(!engine_msg_encode(&bad, &frame));
    bad.coolant_c = 216;
    CHECK(!engine_msg_encode(&bad, &frame));
    bad = in;
    bad.counter = 16u;
    CHECK(!engine_msg_encode(&bad, &frame));

    CHECK(engine_msg_missed(3u, 4u) == 0u);
    CHECK(engine_msg_missed(15u, 0u) == 0u);
    CHECK(engine_msg_missed(14u, 1u) == 2u);
}

int main(void)
{
    test_ring_buffer();
    test_signals();
    test_crc();
    test_engine_message();
    printf("%d checks, %d failures\n", checks, failures);
    return (failures == 0) ? 0 : 1;
}
