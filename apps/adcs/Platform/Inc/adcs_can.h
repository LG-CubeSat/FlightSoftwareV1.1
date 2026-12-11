#ifndef ADCS_CAN_H
#define ADCS_CAN_H

#include <stdint.h>

typedef struct {
    
    uint32_t id;
    uint8_t length;
    uint8_t data[8];

} adcs_can_frame_t;

typedef enum {

    ADCS_CAN_OK = 0,
    ADCS_CAN_RX_EMPTY = 1,
    ADCS_CAN_TX_FULL = -1,
    ADCS_CAN_INVALID_INPUT = -2,
    ADCS_CAN_HW_ERROR = -3
    
} adcs_can_status_t;

int32_t adcs_can_start(void);
int32_t adcs_can_send(const adcs_can_frame_t *frame);
int32_t adcs_can_try_receive(adcs_can_frame_t *frame_out);

#endif