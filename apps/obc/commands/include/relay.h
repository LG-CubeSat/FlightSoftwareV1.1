#ifndef OBC_COMMANDS_RELAY_H
#define OBC_COMMANDS_RELAY_H

#include <stdint.h>

// Returns NULL when a command can be routed to this board.
const char *relay_board_command_error(uint8_t address, uint8_t port,
                                     const uint8_t *payload, uint16_t length);

int relay_thread_init(void);

void *relay_thread(void *arg);

#endif // OBC_COMMANDS_RELAY_H
