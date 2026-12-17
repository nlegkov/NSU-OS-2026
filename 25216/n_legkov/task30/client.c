#include <sys/socket.h>
#include <stdio.h>
#include <sys/types.h>
#include <sys/un.h>
#include <unistd.h>
#include <string.h>

int main() {
    int fd = socket(AF_UNIX, SOCK_STREAM, 0);

    if (fd == -1) {
        perror("socket");
        return 1;
    }

    struct sockaddr_un addr = {0};

    addr.sun_family = AF_UNIX;
    strcpy(addr.sun_path, "/tmp/mySocket.sock");

    int connect_fail = connect(fd, (struct sockaddr *)&addr, sizeof(addr));
    
    if (connect_fail == -1) {
        perror("connect");
        return -1;
    }

    char text[] = "Hello World\n";

    write(fd, text, strlen(text));

    sleep(3);

    ssize_t write_fail = write(fd, text, strlen(text));

    if (write_fail == -1) {
        perror("write");
        return 1;
    }

    close(fd);

}