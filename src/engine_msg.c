#include "engine_msg.h"
#include "can_signal.h"

/* Signal layout: start bit, length in bits. Bits 40-47 and 52-55 are unused. */
#define RPM_START      0u
#define RPM_LEN       16u   /* 0.25 rpm per bit */
#define COOLANT_START 16u
#define COOLANT_LEN    8u   /* 1 degree C per bit, offset -40 */
#define SPEED_START   24u
#define SPEED_LEN     16u   /* 0.1 km/h per bit */
#define COUNTER_START 48u
#define COUNTER_LEN    4u
#define CRC_BYTE       7u   /* CRC over bytes 0 to 6 */

#define COOLANT_OFFSET 40

bool engine_msg_encode(const engine_status_t *status, can_frame_t *frame)
{
    if ((status->rpm > 16383u) || (status->coolant_c < -COOLANT_OFFSET) ||
        (status->coolant_c > (255 - COOLANT_OFFSET)) || (status->counter > 15u)) {
        return false;
    }

    frame->id = ENGINE_MSG_ID;
    frame->dlc = CAN_MAX_DLC;
    for (uint8_t i = 0u; i < CAN_MAX_DLC; i++) {
        frame->data[i] = 0u;
    }

    if (!can_signal_pack(frame->data, RPM_START, RPM_LEN, (uint32_t)status->rpm * 4u) ||
        !can_signal_pack(frame->data, COOLANT_START, COOLANT_LEN,
                         (uint32_t)(status->coolant_c + COOLANT_OFFSET)) ||
        !can_signal_pack(frame->data, SPEED_START, SPEED_LEN, status->speed_dkmh) ||
        !can_signal_pack(frame->data, COUNTER_START, COUNTER_LEN, status->counter)) {
        return false;
    }
    frame->data[CRC_BYTE] = crc8_j1850(frame->data, CRC_BYTE);
    return true;
}

msg_result_t engine_msg_decode(const can_frame_t *frame, engine_status_t *status)
{
    uint32_t rpm = 0u;
    uint32_t coolant = 0u;
    uint32_t speed = 0u;
    uint32_t counter = 0u;

    if (frame->id != ENGINE_MSG_ID) {
        return MSG_WRONG_ID;
    }
    if (frame->dlc != CAN_MAX_DLC) {
        return MSG_WRONG_LENGTH;
    }
    if (crc8_j1850(frame->data, CRC_BYTE) != frame->data[CRC_BYTE]) {
        return MSG_BAD_CRC;
    }

    /* These cannot fail: every start and length above is a valid constant. */
    (void)can_signal_unpack(frame->data, RPM_START, RPM_LEN, &rpm);
    (void)can_signal_unpack(frame->data, COOLANT_START, COOLANT_LEN, &coolant);
    (void)can_signal_unpack(frame->data, SPEED_START, SPEED_LEN, &speed);
    (void)can_signal_unpack(frame->data, COUNTER_START, COUNTER_LEN, &counter);

    status->rpm = (uint16_t)(rpm / 4u);
    status->coolant_c = (int16_t)((int32_t)coolant - COOLANT_OFFSET);
    status->speed_dkmh = (uint16_t)speed;
    status->counter = (uint8_t)counter;
    return MSG_OK;
}

uint8_t engine_msg_missed(uint8_t previous, uint8_t current)
{
    return (uint8_t)((current - previous - 1u) & 0x0Fu);
}
