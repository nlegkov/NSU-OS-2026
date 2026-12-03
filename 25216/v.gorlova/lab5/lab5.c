#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <fcntl.h>

#define MAX_LINES  1000
#define BUF_SIZE  1024

int main(int argc, char *argv[]){
    int fileDescriptor, lineCounter = 0, lineNumber, capacity = MAX_LINES;
    char buffer[BUF_SIZE];
    ssize_t n, remaining, chunk, got;
    off_t position, lineStart = 0, total = 0;
    off_t *offsets, *lengths, *tmp;
    if (argc != 2) {
        fprintf(stderr, "Необходимо ввести: %s <файл>\n", argv[0]);
        exit(1);
    }

    offsets = malloc(capacity * sizeof(off_t));
    lengths = malloc(capacity * sizeof(off_t));
    if (offsets == NULL || lengths == NULL) {
        perror("malloc");
        exit(1);
    }

    fileDescriptor = open(argv[1], O_RDONLY);
    if (fileDescriptor == -1) {
        perror("open");
        exit(1);
    }

    position = lseek(fileDescriptor, 0, 1);
    n = read(fileDescriptor, buffer, sizeof(buffer));
    if (n < 0) { 
        perror("read");
        exit(1); 
    }
    while (n != 0) {
        for (int i = 0; i < n; i++) {
            if (buffer[i] == '\n') {
                offsets[lineCounter] = lineStart;
                lengths[lineCounter] = position + i - lineStart;
                lineCounter++;
                if (lineCounter == capacity) {
                    capacity *= 2;
                    tmp = realloc(offsets, capacity * sizeof(off_t));
                    if (tmp == NULL) { perror("realloc"); exit(1); }
                    offsets = tmp;
                    tmp = realloc(lengths, capacity * sizeof(off_t));
                    if (tmp == NULL) { perror("realloc"); exit(1); }
                    lengths = tmp;
                }
                lineStart = position + i + 1;
            }
        }
        total += n;
        position = lseek(fileDescriptor, 0, 1);
        n = read(fileDescriptor, buffer, sizeof(buffer));
        if (n < 0) { 
            perror("read");
            exit(1); 
        }
    }

    if (lineStart < total) {
        offsets[lineCounter] = lineStart;
        lengths[lineCounter] = total - lineStart;
        lineCounter++;
    }

    printf("\t\tТаблица отступов и длин\n");
    for (int i = 0; i < lineCounter; i++) {
        printf("\tСтрока %d: отступ=%ld, длина=%ld\n",
               i + 1, (long)offsets[i], (long)lengths[i]);
    }
    printf("Всего строк: %d\n\n", lineCounter);

    printf("Номер строки (0 — выход): ");
    fflush(stdout);
    while (scanf("%d", &lineNumber) == 1 && lineNumber != 0) {

        if (lineNumber < 1 || lineNumber > lineCounter) {
            printf("Строки с номером %d нет (в файле от 1 до %d строк)\n",
                   lineNumber, lineCounter);
            continue;
        }

        if (lseek(fileDescriptor, offsets[lineNumber - 1], 0) == -1) {
            perror("lseek");
            continue;
        }

        remaining = lengths[lineNumber - 1];
        while (remaining > 0) {
            chunk = remaining < (ssize_t)(sizeof(buffer) - 1)
                    ? remaining : (ssize_t)(sizeof(buffer) - 1);
            got = read(fileDescriptor, buffer, chunk);
            buffer[got] = '\0';
            printf("%s", buffer);
            remaining -= got;
        }
        printf("\n");
        
        printf("Номер строки (0 — выход): ");
        fflush(stdout);
    }
    free(offsets);
    free(lengths);
    close(fileDescriptor);
    return 0;
}