/*
 * Minimal single-threaded TCP server built on kqueue (macOS/BSD).
 *
 * Listens on SERVER_PORT, accepts any number of clients, and replies
 * "+PONG\r\n" (a RESP simple string) to every read, regardless of what
 * the client sent. Intended as the skeleton for a Valkey-like server.
 */
#include <errno.h>
#include <fcntl.h>
#include <netinet/in.h>
#include <signal.h>
#include <stdio.h>
#include <string.h>
#include <sys/event.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <unistd.h>

#define SERVER_PORT 6379             /* Default Valkey/Redis port */
#define SERVER_BACKLOG 511           /* Pending-connection queue for listen() */
#define SERVER_MAX_EVENTS 1024       /* Max events fetched per kevent() call */
#define SERVER_READ_BUF_BYTES 16384  /* Stack buffer size for client reads */

/* Put fd into non-blocking mode. Returns 0 on success, -1 on failure. */
static int set_nonblock(int fd) {
    int flags = fcntl(fd, F_GETFL);
    if (flags == -1) return -1;
    return fcntl(fd, F_SETFL, flags | O_NONBLOCK);
}

/*
 * Create a non-blocking IPv4 TCP socket listening on all interfaces at
 * the given port. Returns the listening fd, or -1 on failure (errno set).
 */
static int tcp_server(int port) {
    int fd = socket(AF_INET, SOCK_STREAM, 0);
    if (fd == -1) return -1;
    int yes = 1;
    struct sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_port = htons(port);
    addr.sin_addr.s_addr = htonl(INADDR_ANY);
    /* SO_REUSEADDR lets us rebind quickly after a restart (TIME_WAIT). */
    if (setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof(yes)) == -1 ||
        bind(fd, (struct sockaddr *)&addr, sizeof(addr)) == -1 ||
        listen(fd, SERVER_BACKLOG) == -1 || set_nonblock(fd) == -1) {
        close(fd);
        return -1;
    }
    return fd;
}

/*
 * Register fd with the kqueue for read-readiness notifications.
 * If registration fails the fd is closed, since it would never be serviced.
 */
static void watch_fd(int kq, int fd) {
    struct kevent ev;
    EV_SET(&ev, fd, EVFILT_READ, EV_ADD, 0, 0, NULL);
    if (kevent(kq, &ev, 1, NULL, 0, NULL) == -1) close(fd);
}

/*
 * Accept all pending connections on the listening socket. Loops until
 * accept() fails (normally EAGAIN, meaning the backlog is drained).
 * Each client is made non-blocking and added to the kqueue.
 */
static void accept_clients(int kq, int listen_fd) {
    int cfd;
    while ((cfd = accept(listen_fd, NULL, NULL)) != -1) {
        if (set_nonblock(cfd) == -1) {
            close(cfd);
            continue;
        }
        watch_fd(kq, cfd);
    }
}

/*
 * Handle a readable client socket: read whatever is available and reply
 * with +PONG. The request contents are not parsed yet. Closing the fd
 * also removes it from the kqueue automatically.
 */
static void read_client(int fd) {
    char buf[SERVER_READ_BUF_BYTES];
    ssize_t n = read(fd, buf, sizeof(buf));
    /* Spurious wakeup: no data actually available, try again later. */
    if (n == -1 && (errno == EAGAIN || errno == EWOULDBLOCK)) return;
    /* n == 0: client closed the connection; n < 0: real read error. */
    if (n <= 0) {
        close(fd);
        return;
    }
    static const char pong[] = "+PONG\r\n";
    /* sizeof - 1 excludes the trailing NUL. Short writes are ignored. */
    if (write(fd, pong, sizeof(pong) - 1) == -1) close(fd);
}

/*
 * Main loop: block until any watched fd is readable, then dispatch.
 * Events on the listening socket mean new connections; anything else
 * is a client with data (or EOF) to read. Never returns.
 */
static void event_loop(int kq, int listen_fd) {
    struct kevent events[SERVER_MAX_EVENTS];
    for (;;) {
        /* NULL timeout: wait indefinitely. Returns -1 on error (e.g. EINTR),
         * in which case the inner loop is skipped and we wait again. */
        int n = kevent(kq, NULL, 0, events, SERVER_MAX_EVENTS, NULL);
        for (int i = 0; i < n; i++) {
            int fd = (int)events[i].ident;
            if (fd == listen_fd) accept_clients(kq, listen_fd);
            else read_client(fd);
        }
    }
}

int main(void) {
    /* Writing to a closed socket would otherwise kill the process;
     * ignoring SIGPIPE makes write() return -1 with EPIPE instead. */
    signal(SIGPIPE, SIG_IGN);
    int listen_fd = tcp_server(SERVER_PORT);
    int kq = kqueue();
    if (listen_fd == -1 || kq == -1) {
        perror("startup");
        return 1;
    }
    watch_fd(kq, listen_fd);
    printf("Listening on port %d\n", SERVER_PORT);
    event_loop(kq, listen_fd);
    return 0;
}
