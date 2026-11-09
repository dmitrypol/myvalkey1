#include <errno.h>
#include <signal.h>
#include <stdio.h>
#include <unistd.h>

#include "ae.h"
#include "anet.h"

#define SERVER_PORT 6379
#define SERVER_BACKLOG 511
#define SERVER_READ_BUF_BYTES 16384

static void read_client(ae_loop *loop, int client_fd, void *data) {
    (void)loop;
    (void)data;
    char buf[SERVER_READ_BUF_BYTES];
    ssize_t bytes_read = read(client_fd, buf, sizeof(buf));
    if (bytes_read == -1 && (errno == EAGAIN || errno == EWOULDBLOCK)) return;
    static const char pong[] = "+PONG\r\n";
    if (bytes_read <= 0 || write(client_fd, pong, sizeof(pong) - 1) == -1)
        close(client_fd);
}

static void accept_clients(ae_loop *loop, int listen_fd, void *data) {
    (void)data;
    int client_fd;
    while ((client_fd = anet_accept_client(listen_fd)) != -1) {
        if (ae_register_read_handler(loop, client_fd, read_client, NULL) == -1)
            close(client_fd);
    }
}

int main(void) {
    // ignore sigpipe if client drops connection server is writing
    signal(SIGPIPE, SIG_IGN);
    ae_loop *loop = ae_create_loop();
    int listen_fd = anet_create_tcp_listener(SERVER_PORT, SERVER_BACKLOG);
    if (loop == NULL || listen_fd == -1 ||
        ae_register_read_handler(loop, listen_fd, accept_clients, NULL) == -1) {
        // add "startup" to whatever error is reported
        perror("startup");
        // 1 means failure
        return 1;
        }
    // startup completed
    printf("Listening on port %d\n", SERVER_PORT);
    ae_run_loop(loop);
    // this line will never execute as loop runs forever
    return 0;
}
