#include <stdio.h>
#include <ctype.h>

int main(void) {
    int c;

    while ((c = getchar()) != EOF) {
        if (putchar(toupper(c)) == EOF) {
            return 1;
        }
    }

    return ferror(stdin) || fflush(stdout) == EOF;
}