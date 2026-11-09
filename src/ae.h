#pragma once

typedef struct ae_loop ae_loop;
typedef void ae_handler(ae_loop *loop, int fd, void *data);

ae_loop *ae_create_loop(void);
int ae_register_read_handler(ae_loop *loop, int fd,
                             ae_handler *handler, void *data);
void ae_run_loop(ae_loop *loop);