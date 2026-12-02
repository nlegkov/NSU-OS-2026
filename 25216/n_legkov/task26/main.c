#define _POSIX_C_SOURCE 200809L

#include <stdio.h>
#include <stdlib.h>
#include <sys/wait.h>

int main(void) {
    FILE *pipe = popen("./uppercase", "w");

    if (pipe == NULL) {
        perror("popen");
        return EXIT_FAILURE;
    }

    int failed = fputs("Hello, Unix World!\n", pipe) == EOF;

    if (failed) {
        perror("fputs");
    }

    int status = pclose(pipe);

    if (status == -1) {
        perror("pclose");
        return EXIT_FAILURE;
    }

    if (failed || !WIFEXITED(status) || WEXITSTATUS(status) != 0) {
        return EXIT_FAILURE;
    }

    return EXIT_SUCCESS;
}