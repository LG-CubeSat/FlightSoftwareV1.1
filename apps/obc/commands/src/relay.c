#include "relay.h"

#include <stdio.h>
#include <stdint.h>
#include <string.h>

#include <csp/csp.h>
#include "pthread.h"
#include "obc_ipc.h"
#include "obc_relay_protocol.h"
#include "commands_health.h"
#include "eps_command_client.h"
#include "obc_radio_protocol.h"
#include "radio_uplink.h"

#define RELAY_POLL_TIMEOUT_MS 1000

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
        _Alignas(obc_radio_message_t) uint8_t buf[OBC_IPC_MAX_PAYLOAD];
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
        if (src == ROLE_RADIO && len >= (int)OBC_RADIO_HEADER_SIZE) {
            const obc_radio_message_t *message = (const obc_radio_message_t *)buf;
            if (message->kind == OBC_RADIO_UPLINK &&
                message->length <= OBC_RADIO_MAX_DATA &&
                len == (int)(OBC_RADIO_HEADER_SIZE + message->length))
                commands_handle_radio_uplink(message->payload, message->length);
            commands_health_relay_progress();
            continue;
        }
        if (len != sizeof(relay_request_t)) {
            commands_health_relay_progress();
            continue;
        }
        
        relay_request_t req;
        memcpy(&req, buf, sizeof(req));

        if (req.dest_addr == EPS_ADDRESS && req.dest_port == EPS_CMD_PORT) {
            eps_command_result_t result = EPS_COMMAND_INVALID_REQUEST;
            if (req.length <= sizeof(req.payload)) {
                result = eps_command_send(req.payload, req.length);
            }
            eps_relay_reply_t reply = {
                .magic = EPS_RELAY_REPLY_MAGIC,
                .result = (int8_t)result
            };
            if (req.length >= sizeof(command_envelope_t) &&
                req.length <= sizeof(req.payload)) {
                command_envelope_t command;
                memcpy(&command, req.payload, sizeof(command));
                reply.command_id = command.command_id;
                reply.sequence = command.seq;
            }
            printf("[RELAY] EPS command=%u sequence=%lu: %s\n",
                   (unsigned)reply.command_id, (unsigned long)reply.sequence,
                   eps_command_result_name(result));
            fflush(stdout);
            if (IPC_send(src, (const uint8_t *)&reply, sizeof(reply)) < 0) {
                fprintf(stderr, "[RELAY] Failed to return EPS result to role %d\n", src);
            }
            commands_health_relay_progress();
            continue;
        }

        if (req.length > sizeof(req.payload) || req.length > CSP_BUFFER_SIZE) {
            fprintf(stderr, "[RELAY] Oversized command rejected\n");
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
