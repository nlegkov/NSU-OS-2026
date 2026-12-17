#include <sys/socket.h>
#include <stdio.h>
#include <sys/un.h>
#include <unistd.h>
#include <ctype.h>
#include <string.h>
#include <netinet/in.h>
#include <arpa/inet.h>

//./server & sleep 1; ./client; wait

int main(int port, char) {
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

    int listen_fail = listen(fd, 1);

    if (listen_fail == -1) {
        perror("listen");
        close(fd);
        unlink(addr.sun_path);
        return 1;
    }

    int client_fd = accept(fd, NULL, NULL);

    if (client_fd == -1) {
        perror("accept");
        close(fd);
        unlink(addr.sun_path);
        return 1;
    }

    char buf[1024];

    ssize_t n;

    while((n = read(client_fd, buf, sizeof(buf))) > 0) {
        for (ssize_t i = 0; i < n; i++) {
            buf[i] = toupper((unsigned char)buf[i]);
        }

        write(STDOUT_FILENO, buf, n);
    }

    if (n == -1) {
        perror("read");
    }

    close(client_fd);
    close(fd);
    unlink(addr.sun_path);

    return n == -1 ? 1 : 0;

}