#include "ae.h"

#include <stdlib.h>
#include <sys/event.h>

#define AE_MAX_FDS 10240
#define AE_MAX_EVENTS 1024

typedef struct {
    ae_handler *handler;
    void *data;
} ae_event;

struct ae_loop {
    int kq;
    ae_event events[AE_MAX_FDS];
};

ae_loop *ae_create(void) {
    ae_loop *loop = calloc(1, sizeof(*loop));
    if (loop == NULL) return NULL;
    loop->kq = kqueue();
    if (loop->kq == -1) {
        free(loop);
        return NULL;
    }
    return loop;
}

int ae_watch(ae_loop *loop, int fd, ae_handler *handler, void *data) {
    if (fd < 0 || fd >= AE_MAX_FDS) return -1;
    struct kevent ev;
    EV_SET(&ev, fd, EVFILT_READ, EV_ADD, 0, 0, NULL);
    if (kevent(loop->kq, &ev, 1, NULL, 0, NULL) == -1) return -1;
    loop->events[fd].handler = handler;
    loop->events[fd].data = data;
    return 0;
}

static void ae_dispatch(ae_loop *loop, const struct kevent *ev) {
    int fd = (int)ev->ident;
    ae_event *e = &loop->events[fd];
    if (e->handler != NULL) e->handler(loop, fd, e->data);
}

void ae_run(ae_loop *loop) {
    struct kevent fired[AE_MAX_EVENTS];
    for (;;) {
        int n = kevent(loop->kq, NULL, 0, fired, AE_MAX_EVENTS, NULL);
        for (int i = 0; i < n; i++) ae_dispatch(loop, &fired[i]);
    }
}