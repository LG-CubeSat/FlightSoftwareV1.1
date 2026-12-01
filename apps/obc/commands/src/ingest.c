#include "ingest.h"

#include <stdio.h>
#include <csp/csp.h>
#include <string.h>
#include <time.h>
#include <stdint.h>
#include <pthread.h>

#include "board_registry.h"
#include "csp_commands.h"
#include "commands_health.h"
#include "obc_telemetry_protocol.h"

#define INGEST_POLL_TIMEOUT_MS 1000

typedef enum {
    INGEST_FORWARD_RAW,
    INGEST_FORWARD_TELEMETRY
} ingest_forward_type_t;

typedef struct {
    OBC_Roles_t owner;
    ingest_forward_type_t forward_type;
    const char *name;
} ingest_route_t;

static const ingest_route_t telemetry_route = {
    ROLE_DATA, INGEST_FORWARD_TELEMETRY, "board telemetry"
};
static const ingest_route_t reset_notice_route = {
    ROLE_FDIR, INGEST_FORWARD_RAW, "board reset notice"
};
static const ingest_route_t time_request_route = {
    ROLE_TIME, INGEST_FORWARD_RAW, "time sync request"
};

static const ingest_route_t *find_route(const board_descriptor_t *board, uint8_t port)
{
    if (board == NULL) {
        return NULL;
    }
    if ((board->services & BOARD_SERVICE_TIME_SYNC) && port == TIME_SYNC_REQUEST_PORT) {
        return &time_request_route;
    }
    if ((board->services & BOARD_SERVICE_TELEMETRY) && port == board->telemetry_port) {
        return &telemetry_route;
    }
    if ((board->services & BOARD_SERVICE_RESET_NOTICE) && port == board->reset_notice_port) {
        return &reset_notice_route;
    }
    return NULL;
}

static int payload_is_valid(OBC_Roles_t owner, uint8_t source_node, const csp_packet_t *packet)
{
    switch (owner) {
        case ROLE_DATA:
            return packet->length <= OBC_TELEMETRY_MAX_PAYLOAD;
        case ROLE_FDIR: {
            board_reset_notice_t notice;
            if (packet->length != sizeof(notice)) {
                return 0;
            }
            memcpy(&notice, packet->data, sizeof(notice));
            return notice.board_addr == source_node;
        }
        case ROLE_TIME: {
            time_sync_request_t request;
            if (packet->length != sizeof(request)) {
                return 0;
            }
            memcpy(&request, packet->data, sizeof(request));
            return request.requester_addr == source_node;
        }
        default:
            return 0;
    }
}

int ingest_thread_init()
{
    printf("[INGEST THREAD] Attempting Init.\n");
    pthread_t ingest_pthread;
    int ret = pthread_create(&ingest_pthread, NULL, ingest_thread, NULL);
    
    if (ret != 0) {
        fprintf(stderr, "[INGEST THREAD] Thread failed to create: %d\n", ret);
    } else {
        printf("[INGEST THREAD] Init Successful.\n");
    }
    return ret;
}

static int forward_telemetry(
    uint8_t source_node,
    uint8_t destination_port,
    const csp_packet_t *packet
) {
    struct timespec received_at;
    if (clock_gettime(CLOCK_REALTIME, &received_at) != 0) {
        perror("[INGEST] clock_gettime");
        return -1;
    }

    obc_telemetry_record_t record = {
        .source_node = source_node,
        .source_port = destination_port,
        .received_unix_us =
            (uint64_t)received_at.tv_sec * UINT64_C(1000000) +
            (uint64_t)received_at.tv_nsec / UINT64_C(1000),
        .payload_length = packet->length
    };

    memcpy(
        record.payload,
        packet->data,
        packet->length
    );

    uint8_t encoded[OBC_IPC_MAX_PAYLOAD];
    size_t encoded_size = 0;

    obc_telemetry_status_t status = obc_telemetry_encode(
        &record,
        encoded,
        sizeof(encoded),
        &encoded_size
    );

    if (status != OBC_TELEMETRY_OK) {
        fprintf(stderr,
        "[INGEST] telemetry encoding failed: %d\n", status);
        return -1;
    }

    return IPC_send(
        ROLE_DATA,
        encoded,
        (uint16_t)encoded_size
    );
}

void *ingest_thread(void *arg)
{
    (void)arg;
    
    csp_socket_t sock = {0};
    csp_bind(&sock, CSP_ANY);
    csp_listen(&sock, 5);

    for (;;) {
        csp_conn_t *conn = csp_accept(&sock, INGEST_POLL_TIMEOUT_MS);
        if (conn == NULL) {
            commands_health_ingest_progress();
            continue;
        }

        uint8_t dport = csp_conn_dport(conn);
        int source_node = csp_conn_src(conn);
        const board_descriptor_t *board = NULL;
        if (source_node >= 0 && source_node <= UINT8_MAX) {
            board = board_registry_find((uint16_t)source_node);
        }
        const ingest_route_t *route = find_route(board, dport);

        csp_packet_t *packet;
        while ((packet = csp_read(conn, 50)) != NULL) {
            if (route == NULL) {
                fprintf(stderr, "[INGEST] no route for node %d port %u, dropping\n",
                        source_node, (unsigned)dport);
            } else if (!payload_is_valid(route->owner, board->csp_address, packet)) {
                fprintf(stderr, "[INGEST] invalid %s payload from node %d (%u bytes), dropping\n",
                        route->name, source_node, (unsigned)packet->length);
            } else {
                printf("[INGEST] %s: %d bytes -> role %d\n", route->name, packet->length, route->owner);
                fflush(stdout);
                
                int forward_result;

                if (route->forward_type == INGEST_FORWARD_TELEMETRY) {
                    forward_result = forward_telemetry(
                        board->csp_address,
                        dport,
                        packet
                    );
                } else {
                    forward_result = IPC_send(
                        route->owner,
                        packet->data,
                        packet->length
                    );
                }

                if (forward_result < 0) {
                    fprintf(
                        stderr,
                        "[INGEST] forward to role %d failed\n",
                        route->owner
                    );
                }
            }
            csp_buffer_free(packet);
            commands_health_ingest_progress();
        }
        csp_close(conn);
        commands_health_ingest_progress();
    }

    return NULL;
}
