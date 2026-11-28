#include "relay.h"

#include <stdio.h>
#include <stdint.h>
#include <string.h>

#include <csp/csp.h>
#include "pthread.h"
#include "board_registry.h"
#include "csp_commands.h"
#include "obc_ipc.h"
#include "obc_relay_protocol.h"
#include "commands_health.h"

#define RELAY_POLL_TIMEOUT_MS 1000

const char *relay_board_command_error(uint8_t address, uint8_t port,
                                     const uint8_t *payload, uint16_t length)
{
    const board_descriptor_t *board = board_registry_find(address);
    if (board == NULL || !(board->services & BOARD_SERVICE_COMMAND) || port != board->command_port) {
        return "destination has no command route on this port";
    }
    if (payload == NULL || length < sizeof(command_envelope_t) || length > CSP_BUFFER_SIZE) {
        return "invalid command payload length";
    }

    command_envelope_t command;
    memcpy(&command, payload, sizeof(command));
    if (command.command_id == CMD_TIME_SYNC &&
        (!(board->services & BOARD_SERVICE_TIME_SYNC) || length != sizeof(time_sync_command_t))) {
        return "unsupported or malformed time sync command";
    }
    if (command.command_id == CMD_SHUTDOWN &&
        (!(board->services & BOARD_SERVICE_SHUTDOWN) || length != sizeof(command_envelope_t))) {
        return "unsupported or malformed shutdown command";
    }
    return NULL;
}

int relay_thread_init()
{
    printf("[RELAY THREAD] Attempting Init.\n");

    pthread_t relay_pthread;
    
    int ret = pthread_create(&relay_pthread, NULL, relay_thread, NULL);
    if (ret != 0) {
        fprintf(stderr, "[RELAY THREAD] Failed to initialize: %d\n", ret);
    } else {
        printf("[RELAY THREAD] Successfully initialized.\n");
    }
    return ret;
}

void *relay_thread(void *arg) 
{
    (void)arg;
    
    for (;;) {
        OBC_Roles_t src;
        uint8_t buf[sizeof(relay_request_t)];
        int len = IPC_receive_timeout(
            &src,
            buf,
            sizeof(buf),
            RELAY_POLL_TIMEOUT_MS
        );
        if (len == IPC_TIMEOUT) {
            commands_health_relay_progress();
            continue;
        }
        if (len < 0) {
            continue;
        }
        if (len != sizeof(relay_request_t)) {
            commands_health_relay_progress();
            continue;
        }
        
        relay_request_t req;
        memcpy(&req, buf, sizeof(req));
        const char *error = "length exceeds relay payload capacity";
        if (req.length <= sizeof(req.payload)) {
            error = relay_board_command_error(req.dest_addr, req.dest_port, req.payload, req.length);
        }
        if (error != NULL) {
            fprintf(stderr, "[RELAY] Rejecting node %u port %u: %s\n",
                    (unsigned)req.dest_addr, (unsigned)req.dest_port, error);
            commands_health_relay_progress();
            continue;
        }

        printf("[RELAY] DEBUG: got request from role %d -> addr=%d port=%d length=%d\n",
               src, req.dest_addr, req.dest_port, req.length);
        fflush(stdout);

        // prio norm indicates medium priority level
        csp_conn_t *conn = csp_connect(CSP_PRIO_NORM, req.dest_addr, req.dest_port, 1000, CSP_O_NONE);
        if (conn == NULL) {
            fprintf(stderr, "[RELAY] Connect to addr=%d port=%d failed\n", req.dest_addr, req.dest_port);
            commands_health_relay_progress();
            continue;
        }
        printf("[RELAY] DEBUG: connected, sending now\n");
        fflush(stdout);

        csp_packet_t *packet = csp_buffer_get(0);
        if (packet == NULL) {
            fprintf(stderr, "[RELAY] out of packet buffers\n");
            csp_close(conn);
            commands_health_relay_progress();
            continue;
        }
        memcpy(packet->data, req.payload, req.length);
        packet->length = req.length;
        csp_send(conn, packet);
        csp_close(conn);
        commands_health_relay_progress();
    }
    return NULL;
}
