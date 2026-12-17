#include <sys/socket.h>
#include <stdio.h>
#include <sys/types.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <string.h>

int main() {
    int fd = socket(AF_INET, SOCK_STREAM, 0);

    if (fd == -1) {
        perror("socket");
        return 1;
    }

    struct sockaddr_in addr = {0};

    addr.sin_family = AF_INET;
    addr.sin_port = htons(8080);
    addr.sin_addr.s_addr = inet_addr("127.0.0.1");

    int connect_fail = connect(fd, (struct sockaddr *)&addr, sizeof(addr));
    
    if (connect_fail == -1) {
        perror("connect");
        return -1;
    }

    char text[] = "Hello World\n";

    ssize_t write_fail = write(fd, text, strlen(text));

    if (write_fail == -1) {
        perror("write");
        return 1;
    }

    char buf[4096];

    ssize_t n = read(fd, buf, sizeof(buf));

    if (n > 0) {
        fwrite(buf, 1, n, stdout);
    }
    else if (n == -1) {
        perror("read");
    }

    close(fd);

    close(fd);

}