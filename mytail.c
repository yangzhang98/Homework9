// mytail.c - print the last n lines of a file
// Usage: mytail -n file    e.g. mytail -5 log.txt
// Idea: instead of reading from the start, lseek to near the end of the file and read backwards block by block,
//       counting newlines. Stop once we have n lines, then print from that spot to the end of the file.
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/stat.h>

#define BLOCK 4096

int main(int argc, char *argv[]) {
    if (argc != 3 || argv[1][0] != '-') {
        fprintf(stderr, "usage: %s -n file\n", argv[0]);
        exit(1);
    }
    int n = atoi(argv[1] + 1);
    if (n <= 0) { fprintf(stderr, "n must be > 0\n"); exit(1); }

    int fd = open(argv[2], O_RDONLY);
    if (fd < 0) { perror("open"); exit(1); }

    struct stat sb;
    if (fstat(fd, &sb) < 0) { perror("fstat"); exit(1); }
    off_t size = sb.st_size;
    if (size == 0) { close(fd); return 0; }

    char buf[BLOCK];
    off_t pos = size;      // start of the current block (moves backwards from the end)
    off_t start = 0;       // where output should start, default is the whole file
    int newlines = 0;
    int found = 0;

    // if the file ends with '\n', that last newline doesn't start a line, so count one extra
    char last;
    lseek(fd, size - 1, SEEK_SET);
    read(fd, &last, 1);
    int target = (last == '\n') ? n + 1 : n;

    while (pos > 0 && !found) {
        off_t chunk = (pos >= BLOCK) ? BLOCK : pos;
        pos -= chunk;
        if (lseek(fd, pos, SEEK_SET) < 0) { perror("lseek"); exit(1); }
        ssize_t r = read(fd, buf, chunk);
        if (r < 0) { perror("read"); exit(1); }

        // search this block backwards for '\n'
        for (ssize_t i = r - 1; i >= 0; i--) {
            if (buf[i] == '\n' && ++newlines == target) {
                start = pos + i + 1;   // the first line to print starts right after the target-th newline
                found = 1;
                break;
            }
        }
    }

    // print from start to the end of the file
    lseek(fd, start, SEEK_SET);
    ssize_t r;
    while ((r = read(fd, buf, BLOCK)) > 0)
        write(STDOUT_FILENO, buf, r);

    close(fd);
    return 0;
}
