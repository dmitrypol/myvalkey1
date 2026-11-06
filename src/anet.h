#pragma once

int anet_tcp_server(int port, int backlog);
int anet_accept(int listen_fd);
int anet_set_nonblock(int fd);