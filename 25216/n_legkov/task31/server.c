#include <asm-generic/errno-base.h>
#include <errno.h>
#include <stdlib.h>
#include <sys/socket.h>
#include <stdio.h>
#include <sys/un.h>
#include <unistd.h>
#include <ctype.h>
#include <string.h>
#include <poll.h>

#define MAX_CLIENT 17

//./server & sleep 1; ./client; wait

int main() {
    int fd = socket(AF_UNIX, SOCK_STREAM, 0);

    if (fd == -1) {
        perror("socket");
        return 1;
    }

    struct sockaddr_un addr = {0};

    addr.sun_family = AF_UNIX;
    strcpy(addr.sun_path, "/tmp/mySocket.sock");

    int bind_fail = bind(fd, (struct sockaddr *)&addr, sizeof(addr));

    if (bind_fail == -1) {
        perror("bind");
        close(fd);
        return 1;
    }

    int listen_fail = listen(fd, MAX_CLIENT);

    if (listen_fail == -1) {
        perror("listen");
        close(fd);
        unlink(addr.sun_path);
        return 1;
    }

    struct pollfd pfd[MAX_CLIENT + 1];
    int count_fd = 1;

    pfd[0].fd = fd;
    pfd[0].events = POLLIN;
    pfd[0].revents = 0;

    while(1) {
        int ready = poll(pfd, count_fd, -1);

        if (ready == -1) {
            if (errno == EINTR) {
                continue;
            }

            perror("poll");
            break;
        }

        for (int i = 0; i < count_fd; i++) {
            if (i != 0 && (pfd[i].revents & (POLLERR | POLLNVAL))) {
                close(pfd[i].fd);

                pfd[i] = pfd[count_fd - 1];
                count_fd--;
                i--;

                continue;
            }

            if (pfd[i].revents & (POLLIN | POLLHUP)) {
                if (i == 0) {
                    int client_fd = accept(fd, NULL, NULL);

                    if (client_fd == -1) {
                        perror("accept");
                        continue;
                    }

                    if (count_fd == MAX_CLIENT + 1) {
                        close(client_fd);
                        continue;
                    }

                    pfd[count_fd].fd = client_fd;
                    pfd[count_fd].events = POLLIN;
                    pfd[count_fd].revents = 0;

                    count_fd++;
                }

                else {
                    char buf[1024];

                    ssize_t n = read(pfd[i].fd, buf, sizeof(buf));

                    if (n > 0) {
                        for (ssize_t j = 0; j < n; j++) {
                            buf[j] = toupper((unsigned char)buf[j]);
                        }

                        write(STDOUT_FILENO, buf, n);
                    }

                    if (n <= 0) {
                        if (n == -1 && errno == EINTR) {
                            perror("read");
                        }

                        close(pfd[i].fd);
                        pfd[i] = pfd[count_fd - 1];
                        count_fd--;
                        i--;
                    }
                }
            }
        }

        
    }

    for(int i = 0; i < count_fd; i++) {
        close(pfd[i].fd);
    }

    unlink(addr.sun_path);

    return 1;

}