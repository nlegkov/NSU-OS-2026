#define _POSIX_C_SOURCE 200809L

#include <stdio.h>
#include <sys/wait.h>

int main(int argc, char *argv[]) {
    if (argc != 2) {
        fprintf(stderr, "Usage: %s filename\n", argv[0]);
        return 1;
    }

    FILE *file = fopen(argv[1], "r");
    if (file == NULL) {
        perror("fopen");
        return 1;
    }

    FILE *pipe = popen("wc -l", "w");
    if (pipe == NULL) {
        perror("popen");
        fclose(file);
        return 1;
    }

    int c;
    int empty = 1;
    int failed = 0;

    while ((c = fgetc(file)) != EOF) {
        if (c == '\n' && empty) {
            if (fputc('\n', pipe) == EOF) {
                perror("fputc");
                failed = 1;
                break;
            }
        }

        if (c == '\n') {
            empty = 1;
        } else {
            empty = 0;
        }
    }

    if (ferror(file)) {
        perror("fgetc");
        failed = 1;
    }

    if (fclose(file) == EOF) {
        perror("fclose");
        failed = 1;
    }

    int status = pclose(pipe);
    if (status == -1) {
        perror("pclose");
        return 1;
    }

    if (failed || !WIFEXITED(status) || WEXITSTATUS(status) != 0) {
        return 1;
    }

    return 0;
}


