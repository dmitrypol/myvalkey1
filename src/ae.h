#pragma once

typedef struct ae_loop ae_loop;
typedef void ae_handler(ae_loop *loop, int fd, void *data);

ae_loop *ae_create(void);
int ae_watch(ae_loop *loop, int fd, ae_handler *handler, void *data);
void ae_run(ae_loop *loop);