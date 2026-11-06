#include "anet.h"

#include <fcntl.h>
#include <netinet/in.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

int anet_set_nonblock(int fd) {
    int status_flags = fcntl(fd, F_GETFL);
    if (status_flags == -1) return -1;
    return fcntl(fd, F_SETFL, status_flags | O_NONBLOCK);
}

// create listening socket on specified port, backlog is size of queue for connection attempts
int anet_tcp_server(int port, int backlog) {
    int fd = socket(AF_INET, SOCK_STREAM, 0);
    if (fd == -1) return -1;
    int reuse_address_enabled = 1;
    struct sockaddr_in listen_address;
    memset(&listen_address, 0, sizeof(listen_address));
    listen_address.sin_family = AF_INET;
    listen_address.sin_port = htons(port);
    listen_address.sin_addr.s_addr = htonl(INADDR_ANY);
    if (setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &reuse_address_enabled,
                   sizeof(reuse_address_enabled)) == -1 ||
        bind(fd, (struct sockaddr *)&listen_address,
             sizeof(listen_address)) == -1 ||
        listen(fd, backlog) == -1 || anet_set_nonblock(fd) == -1) {
        close(fd);
        return -1;
        }
    return fd;
}

int anet_accept(int listen_fd) {
    int fd = accept(listen_fd, NULL, NULL);
    if (fd == -1) return -1;
    if (anet_set_nonblock(fd) == -1) {
        close(fd);
        return -1;
    }
    return fd;
}
