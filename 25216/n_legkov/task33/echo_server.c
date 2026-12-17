/* Тестовый TCP-сервер. Возвращает полученные данные одному клиенту за раз.
 * gcc -std=gnu99 -Wall -Wextra echo_server.c -o echo_server -lsocket -lnsl
 */
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <errno.h>
#include <signal.h>
#include <stdio.h>
#include <unistd.h>

static void echo_client(int fd) {
    char buf[4096];
    for (;;) {
        ssize_t n = read(fd, buf, sizeof(buf));
        if (n == 0)
            return;
        if (n < 0) {
            if (errno == EINTR)
                continue;
            perror("read");
            return;
        }
        fwrite(buf, 1, (size_t)n, stdout);
        fflush(stdout);
        size_t sent = 0;
        while (sent < (size_t)n) {
            ssize_t k = write(fd, buf + sent, (size_t)n - sent);
            if (k < 0 && errno == EINTR)
                continue;
            if (k <= 0) {
                if (k < 0)
                    perror("write");
                return;
            }
            sent += (size_t)k;
        }
    }
}

int main(void) {
    signal(SIGPIPE, SIG_IGN);
    int listener = socket(AF_INET, SOCK_STREAM, 0);
    if (listener < 0) {
        perror("socket");
        return 1;
    }
    int on = 1;
    setsockopt(listener, SOL_SOCKET, SO_REUSEADDR, &on, sizeof(on));
    struct sockaddr_in addr = {0};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(9000);
    addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    if (bind(listener, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
        perror("bind");
        close(listener);
        return 1;
    }
    if (listen(listener, 16) < 0) {
        perror("listen");
        close(listener);
        return 1;
    }
    fprintf(stderr, "Listening on 127.0.0.1:9000\n");
    for (;;) {
        int fd = accept(listener, NULL, NULL);
        if (fd < 0) {
            if (errno == EINTR || errno == ECONNABORTED || errno == EPROTO)
                continue;
            perror("accept");
            close(listener);
            return 1;
        }
        echo_client(fd);
        close(fd);
    }
}
