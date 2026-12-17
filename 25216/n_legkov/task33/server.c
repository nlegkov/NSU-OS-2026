#include <errno.h>
#include <stdlib.h>
#include <sys/poll.h>
#include <sys/socket.h>
#include <stdio.h>
#include <unistd.h>
#include <string.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <netdb.h>

//./server & sleep 1; ./client; wait

#define MAX_CLIENT 510
#define BUF_SIZE 4096

struct buffer {
    char data[BUF_SIZE];
    size_t len;
    size_t offset;
};

struct connection {
    struct buffer to_server;
    struct buffer to_client;
};

int connect_to_server(struct addrinfo *result) {
    for (struct addrinfo *p = result; p != NULL; p = p->ai_next) {

        int fd = socket(p->ai_family,
                        p->ai_socktype,
                        p->ai_protocol);

        if (fd == -1)
            continue;

        if (connect(fd, p->ai_addr, p->ai_addrlen) == 0)
            return fd;

        close(fd);
    }

    return -1;
}

static struct connection connections[MAX_CLIENT];

void remove_connection(struct pollfd *fds, int *count, int i) {
    int last = *count - 1;

    close(fds[i * 2 + 1].fd);
    close(fds[i * 2 + 2].fd);

    fds[i * 2 + 1] = fds[last * 2 + 1];
    fds[i * 2 + 2] = fds[last * 2 + 2];

    connections[i] = connections[last];

    fds[last * 2 + 1].fd = -1;
    fds[last * 2 + 2].fd = -1;

    connections[last] = (struct connection){0};

    (*count)--;
}

int main(int argc, char *argv[]) {
    if (argc != 4) {
        fprintf(stderr, "Usage: %s <port> <host> <target_port>\n",
                argv[0]);
        return 1;
    }

    int port = atoi(argv[1]);
    const char *host = argv[2];
    const char *target_port = argv[3];

    int fd = socket(AF_INET, SOCK_STREAM, 0);

    if (fd == -1) {
        perror("socket");
        return 1;
    }

    struct sockaddr_in addr = {0};

    addr.sin_family = AF_INET;
    addr.sin_port = htons(port);
    addr.sin_addr.s_addr = htonl(INADDR_ANY);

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
        return 1;
    }

    struct addrinfo hints = {0};

    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_STREAM;

    struct addrinfo *result;

    int err = getaddrinfo(host, target_port, &hints, &result);

    if (err != 0) {
        fprintf(stderr, "getaddrinfo: %s\n", gai_strerror(err));
        close(fd);
        return 1;
    }

    int count_coonect = 0;

    struct pollfd fds[MAX_CLIENT * 2 + 1] = {0};

    fds[0].fd = fd;
    fds[0].events = POLLIN;

    while (1) {

        for (int i = 0; i < count_coonect; i++) {
            int c = i * 2 + 1;
            int s = i * 2 + 2;

            fds[c].events = 0;
            fds[s].events = 0;

            if (connections[i].to_server.len == 0) {
                fds[c].events |= POLLIN;
            }
            else {
                fds[s].events |= POLLOUT;
            }

            if (connections[i].to_client.len == 0) {
                fds[s].events |= POLLIN;
            }
            else {
                fds[c].events |= POLLOUT;
            }
        }

        fds[0].events = count_coonect < MAX_CLIENT ? POLLIN : 0;

        int ready = poll(fds, 1 + count_coonect * 2, -1);

        if (ready == -1) {
            if (errno == EINTR) {
                continue;
            }

            perror("poll");
            break;
        }

        for (int i = 0; i < count_coonect; i++) {
            int client_ind = i * 2 + 1;
            int server_ind = i * 2 + 2;

            if ((fds[client_ind].revents & (POLLERR | POLLNVAL)) ||
                (fds[server_ind].revents & (POLLERR | POLLNVAL))) {
                remove_connection(fds, &count_coonect, i);
                i--;
                continue;
            }

            if ((fds[client_ind].revents & (POLLIN | POLLHUP)) &&
                connections[i].to_server.len == 0) {
                struct buffer *b = &connections[i].to_server;

                ssize_t n = read(fds[client_ind].fd, b->data, BUF_SIZE);

                if (n > 0) {
                    b->len = n;
                    b->offset = 0;
                }
                else if (n == 0 ||
                        (errno != EINTR &&
                        errno != EAGAIN &&
                        errno != EWOULDBLOCK)) {
                    remove_connection(fds, &count_coonect, i);
                    i--;
                    continue;
                }
            }

            if (fds[server_ind].revents & POLLOUT) {
                struct buffer *b = &connections[i].to_server;

                ssize_t n = send(fds[server_ind].fd,
                                b->data + b->offset,
                                b->len,
                                MSG_DONTWAIT | MSG_NOSIGNAL);

                if (n > 0) {
                    b->offset += n;
                    b->len -= n;
                }
                else if (n == 0 ||
                        (errno != EINTR &&
                        errno != EAGAIN &&
                        errno != EWOULDBLOCK)) {
                    remove_connection(fds, &count_coonect, i);
                    i--;
                    continue;
                }
            }

            if ((fds[server_ind].revents & (POLLIN | POLLHUP)) &&
                connections[i].to_client.len == 0) {
                struct buffer *b = &connections[i].to_client;

                ssize_t n = read(fds[server_ind].fd, b->data, BUF_SIZE);

                if (n > 0) {
                    b->len = n;
                    b->offset = 0;
                }
                else if (n == 0 ||
                        (errno != EINTR &&
                        errno != EAGAIN &&
                        errno != EWOULDBLOCK)) {
                    remove_connection(fds, &count_coonect, i);
                    i--;
                    continue;
                }
            }

            if (fds[client_ind].revents & POLLOUT) {
                struct buffer *b = &connections[i].to_client;

                ssize_t n = send(fds[client_ind].fd,
                                b->data + b->offset,
                                b->len,
                                MSG_DONTWAIT | MSG_NOSIGNAL);

                if (n > 0) {
                    b->offset += n;
                    b->len -= n;
                } 
                else if (n == 0 ||
                        (errno != EINTR &&
                        errno != EAGAIN &&
                        errno != EWOULDBLOCK)) {
                    remove_connection(fds, &count_coonect, i);
                    i--;
                    continue;
                }
            }
        } 
        
        if (fds[0].revents & (POLLERR | POLLHUP | POLLNVAL)) {
            fprintf(stderr, "Listening socket error\n");
            break;
        }

        if (fds[0].revents & POLLIN) {
            int client_fd = accept(fd, NULL, NULL);

            if (client_fd == -1) {
                if (errno == EINTR || errno == ECONNABORTED) {
                    continue;
                }
                
                perror("accept");
                break;
            }

            if (count_coonect >= MAX_CLIENT) {
                close(client_fd);
                continue;
            }

            int server_fd = connect_to_server(result);

            if (server_fd == -1) {
                perror("socket");
                close(client_fd);
                continue;
            }

            fds[count_coonect * 2 + 1].fd = client_fd;
            fds[count_coonect * 2 + 2].fd = server_fd;

            count_coonect++;
        }
    }

    while (count_coonect > 0) {
        remove_connection(fds, &count_coonect, count_coonect - 1);
    }

    close(fd);
    freeaddrinfo(result);

    return 1;
}