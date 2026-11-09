#pragma once

int anet_set_nonblocking(int fd);
int anet_create_tcp_listener(int port, int backlog);
int anet_accept_client(int listen_fd);