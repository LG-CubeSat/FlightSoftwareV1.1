#include "time_sync.h"

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include "pthread.h"
#include "board_registry.h"
#include "csp_commands.h"
#include "obc_relay_protocol.h"
#include "obc_ipc.h"
#include "obc_sleep_until.h"
#include "time.h"
#include "time_health.h"

#define TIME_SYNC_INTERVAL_SEC (300) // 5 min, tune later
#define REQUEST_POLL_TIMEOUT_MS 1000

/* Overridable so an integration test can see multiple broadcast ticks in
   seconds instead of waiting out the real 5 minute interval. Production
   default is untouched unless the env var is set. */
static int get_time_sync_interval_sec(void)
{
    const char *env = getenv("TIME_SYNC_INTERVAL_SEC");
    if (env == NULL) return TIME_SYNC_INTERVAL_SEC;

    int val = atoi(env);
    return (val > 0) ? val : TIME_SYNC_INTERVAL_SEC;
}

static void send_time_sync_to(const board_descriptor_t *board, uint32_t seq)
{
    time_sync_command_t sync = {
        .envelope = { .command_id = CMD_TIME_SYNC, .seq = seq },
        .unix_time_sec = (int64_t)time(NULL)
    };

    relay_request_t req = { 
        .dest_addr = board->csp_address,
        .dest_port = board->command_port,
        .length = sizeof(sync) 
    };

    memcpy(req.payload, &sync, sizeof(sync));
    if (IPC_send(ROLE_COMMANDS, (const uint8_t *)&req, sizeof(req)) < 0) {
        fprintf(stderr, "[TIME SYNC] Failed to hand sync for %s (node %u port %u) to Commands\n",
                board->name, (unsigned)req.dest_addr, (unsigned)req.dest_port);
    }
}

/* Basically sync is a constant periodic thread that updates */
int time_sync_broadcast_thread_init(void)
{
    printf("[TIME SYNC] Attempting to create pthread.\n");
    pthread_t time_sync_broadcast_pthread;
    int ret = pthread_create(&time_sync_broadcast_pthread, NULL, time_sync_broadcast_thread, NULL);
    if (ret != 0) {
        printf("[TIME SYNC] Failed to create pthread.\n");
    } else {
        printf("[TIME SYNC] Successfully created pthread.\n");
    }
    return ret;
}

void *time_sync_broadcast_thread(void *arg)
{
    (void)arg;
    uint32_t seq = 0;
    struct timespec next;
    clock_gettime(CLOCK_MONOTONIC, &next);

    int interval_sec = get_time_sync_interval_sec();
    size_t board_count;
    const board_descriptor_t *boards = board_registry_entries(&board_count);

    for (;;) {
        time_health_broadcast_begin();
        for (size_t i = 0; i < board_count; ++i) {
            if (boards[i].services & BOARD_SERVICE_TIME_SYNC) {
                send_time_sync_to(&boards[i], seq);
                time_health_broadcast_progress();
            }
        }
        time_health_broadcast_end();
        seq++;

        next.tv_sec += interval_sec;
        obc_sleep_until(&next);
    }
    return NULL;
}

/* request is if the boards can't wait, then we can serve immediately.*/
int time_sync_request_thread_init(void)
{
    printf("[REQUEST LISTENER] Attempting to create pthread.\n");
    pthread_t time_sync_request_pthread;
    int ret = pthread_create(&time_sync_request_pthread, NULL, time_sync_request_thread, NULL);

    if (ret != 0) {
        printf("[REQUEST LISTENER] Failed to create pthread.\n");
    } else {
        printf("[REQUEST LISTENER] Successfully created pthread.\n");
    }
    return ret;
}

void *time_sync_request_thread(void *arg)
{
    (void)arg;
    uint32_t seq = 0;

    for (;;) {
        OBC_Roles_t src;
        uint8_t buf[sizeof(time_sync_request_t)];
        int len = IPC_receive_timeout(
            &src,
            buf,
            sizeof(buf),
            REQUEST_POLL_TIMEOUT_MS
        );
        if (len == IPC_TIMEOUT) {
            time_health_request_progress();
            continue;
        }
        if (len < 0) {
            continue;
        }
        if (len != sizeof(time_sync_request_t)) {
            time_health_request_progress();
            continue;
        }
    
        time_sync_request_t req;
        memcpy(&req, buf, sizeof(req));

        const board_descriptor_t *board = board_registry_find(req.requester_addr);
        if (board != NULL && (board->services & BOARD_SERVICE_TIME_SYNC)) {
            send_time_sync_to(board, seq++);
        }
        time_health_request_progress();
    }
    
    return NULL;
}
