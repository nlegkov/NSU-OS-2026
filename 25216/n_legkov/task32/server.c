#include <errno.h>
#include <sys/socket.h>
#include <stdio.h>
#include <sys/un.h>
#include <unistd.h>
#include <ctype.h>
#include <string.h>
#include <fcntl.h>
#include <sys/file.h>
#include <signal.h>

#define MAX_CLIENT 17

const char *path_socket = "/tmp/mySocket.sock";

//./server & sleep 1; ./client & ./client & ./client &

int setup_async(int fd) {
    if (fcntl(fd, F_SETOWN, getpid()) == -1) {
        perror("fcntl F_SETOWN");
        return -1;
    }

    int flags = fcntl(fd, F_GETFL);

    if (flags == -1) {
        perror("fcntl F_GETFL");
        return -1;
    }

    if (fcntl(fd, F_SETFL,
              flags | O_NONBLOCK | FASYNC) == -1) {
        perror("fcntl F_SETFL");
        return -1;
    }

    return 0;
}

int main() {
    int fd = socket(AF_UNIX, SOCK_STREAM, 0);

    if (fd == -1) {
        perror("socket");
        return 1;
    }

    struct sockaddr_un addr = {0};

    addr.sun_family = AF_UNIX;
    strcpy(addr.sun_path, path_socket);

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

    int lfd[MAX_CLIENT + 1];
    int count_fd = 1;

    lfd[0] = fd;
    
    int sig;

    sigset_t set;
    sigemptyset(&set);
    sigaddset(&set, SIGIO);
    sigaddset(&set, SIGINT);

    sigprocmask(SIG_BLOCK, &set, NULL);
    
    if (setup_async(fd) == -1) {
        return 1;
    }
    
    while(1) {
        int activity = 0;
    
        for (int i = 0; i < count_fd; i++) {

            if (i == 0) {
                int client_fd = accept(fd, NULL, NULL);

                if (client_fd == -1) {
                    if (errno != EAGAIN && errno != EWOULDBLOCK) {
                        perror("accept");
                    }

                    continue;
                }

                activity = 1;

                if (count_fd == MAX_CLIENT + 1) {
                    close(client_fd);
                    continue;
                }

                if (setup_async(client_fd) == -1) {
                    close(client_fd);
                    continue;
                }

                lfd[count_fd++] = client_fd;
            }

            else {
                char buf[1024];

                ssize_t n = read(lfd[i], buf, sizeof(buf));

                if (n > 0) {
                    for (ssize_t j = 0; j < n; j++) {
                        buf[j] = toupper((unsigned char)buf[j]);
                    }

                    write(STDOUT_FILENO, buf, n);
                    activity = 1;
                }

                if (n <= 0) {
                    if (n == -1 && errno == EINTR) {
                        i--;
                        continue;
                    }

                    if (n == -1 && (errno == EAGAIN || errno == EWOULDBLOCK)) {
                        continue;
                    }

                    if (n == -1) {
                        perror("read");
                    }

                    close(lfd[i]);
                    lfd[i] = lfd[count_fd-- - 1];
                    i--;
                }
            }
        }   

        if (!activity) {
            sigwait(&set, &sig);

            if (sig == SIGINT) {
                break;
            }
        }
    }

    for(int i = 0; i < count_fd; i++) {
        close(lfd[i]);
    }

    unlink(addr.sun_path);

    return 1;

}