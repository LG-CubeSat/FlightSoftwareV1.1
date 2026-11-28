#ifndef BOARD_REGISTRY_H
#define BOARD_REGISTRY_H

#include <stddef.h>
#include <stdint.h>

#define BOARD_I2C_ADDRESS_NONE 0U

enum {
    BOARD_SERVICE_COMMAND = 1U << 0,
    BOARD_SERVICE_TELEMETRY = 1U << 1,
    BOARD_SERVICE_TIME_SYNC = 1U << 2, // Accepts CMD_TIME_SYNC from the OBC.
    BOARD_SERVICE_RESET_NOTICE = 1U << 3,
    BOARD_SERVICE_SHUTDOWN = 1U << 4,
};

// CSP peers on the subsystem bus. A reserved peer has no services or I2C address.
typedef struct {
    const char *name;
    uint8_t csp_address;
    uint8_t i2c_address;
    uint8_t command_port;
    uint8_t telemetry_port;
    uint8_t reset_notice_port;
    unsigned int services;
} board_descriptor_t;

const board_descriptor_t *board_registry_entries(size_t *count);
const board_descriptor_t *board_registry_find(uint16_t csp_address);

#endif
