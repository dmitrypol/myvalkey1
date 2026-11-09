// Networking helpers: create TCP listening sockets, accept clients,
// and set sockets to nonblocking mode.
#include "anet.h"

#include <fcntl.h>
#include <netinet/in.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

// make socket nonblocking
int anet_set_nonblocking(int fd) {
    // file control
    int status_flags = fcntl(fd, F_GETFL);
    if (status_flags == -1) return -1;
    // sets FD to nonblocking and returns 0
    return fcntl(fd, F_SETFL, status_flags | O_NONBLOCK);
}

// create listening socket on specified port, backlog is size of how many
// connections can wait in line
int anet_create_tcp_listener(int port, int backlog) {
    int fd = socket(AF_INET, SOCK_STREAM, 0);
    // socket creation failed
    if (fd == -1) return -1;
    int reuse_address_enabled = 1;
    // create IPv4 socket address, hold family port and IP for the socket
    struct sockaddr_in listen_address;
    memset(&listen_address, 0, sizeof(listen_address));
    listen_address.sin_family = AF_INET;
    // host to network short
    listen_address.sin_port = htons(port);
    // host to network long
    listen_address.sin_addr.s_addr = htonl(INADDR_ANY);
    if (setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &reuse_address_enabled,
                   sizeof(reuse_address_enabled)) == -1) goto cleanup;
    if (bind(fd, (struct sockaddr *)&listen_address,
             sizeof(listen_address)) == -1) goto cleanup;
    if (listen(fd, backlog) == -1) goto cleanup;
    if (anet_set_nonblocking(fd) == -1) goto cleanup;
    return fd;
cleanup:
    close(fd);
    return -1;
}

int anet_accept_client(int listen_fd) {
    int fd = accept(listen_fd, NULL, NULL);
    if (fd == -1) return -1;
    if (anet_set_nonblocking(fd) == -1) {
        close(fd);
        return -1;
    }
    return fd;
}
