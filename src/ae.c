// Event loop: watches file descriptors for readable data using
// kqueue and calls their registered handlers.
#include "ae.h"

#include <stdbool.h>
#include <stdlib.h>
#include <sys/event.h>

#define AE_MAX_FDS 10240
#define AE_MAX_EVENTS 1024

// internal to the file hence typedef here
typedef struct {
    ae_handler *handler;
    void *data;
} ae_event;

struct ae_loop {
    int kernel_q;
    ae_event events[AE_MAX_FDS];
};

static void ae_call_read_handler(ae_loop *loop,
                                 const struct kevent *notification) {
    int fd = (int)notification->ident;
    ae_event *event_record = &loop->events[fd];
    if (event_record->handler != NULL)
        event_record->handler(loop, fd, event_record->data);
}

ae_loop *ae_create_loop(void) {
    ae_loop *loop = calloc(1, sizeof(*loop));
    if (loop == NULL) return NULL;
    loop->kernel_q = kqueue();
    if (loop->kernel_q == -1) {
        free(loop);
        return NULL;
    }
    return loop;
}

int ae_register_read_handler(ae_loop *loop, int fd,
                             ae_handler *handler, void *data) {
    if (fd < 0 || fd >= AE_MAX_FDS) return -1;
    struct kevent registration;
    EV_SET(&registration, fd, EVFILT_READ, EV_ADD, 0, 0, NULL);
    if (kevent(loop->kernel_q, &registration, 1, NULL, 0, NULL) == -1)
        return -1;
    loop->events[fd].handler = handler;
    loop->events[fd].data = data;
    return 0;
}

void ae_run_loop(ae_loop *loop) {
    struct kevent notifications[AE_MAX_EVENTS];
    // Wait for notifications and dispatch them indefinitely.
    while (true) {
        int notification_count = kevent(loop->kernel_q, NULL, 0,
                                       notifications, AE_MAX_EVENTS, NULL);
        for (int notification_index = 0;
             notification_index < notification_count; notification_index++)
            ae_call_read_handler(loop, &notifications[notification_index]);
    }
}
