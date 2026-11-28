// mytail.c - 打印文件最后 n 行
// 用法: mytail -n file    例如: mytail -5 log.txt
// 思路：不从头读，而是 lseek 到文件末尾附近，一块一块往前读，
//       数换行符，数够 n 行就停，然后从那个位置往后输出到文件末尾。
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
    off_t pos = size;      // 当前块的起点（从末尾开始往前挪）
    off_t start = 0;       // 最终要从哪里开始输出，默认整个文件
    int newlines = 0;
    int found = 0;

    // 如果文件以 '\n' 结尾，最后那个换行不算"一行的开始"，需要多数一个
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

        // 在这一块里从后往前找 '\n'
        for (ssize_t i = r - 1; i >= 0; i--) {
            if (buf[i] == '\n' && ++newlines == target) {
                start = pos + i + 1;   // 第 target 个换行之后就是要输出的第一行
                found = 1;
                break;
            }
        }
    }

    // 从 start 一直输出到文件末尾
    lseek(fd, start, SEEK_SET);
    ssize_t r;
    while ((r = read(fd, buf, BLOCK)) > 0)
        write(STDOUT_FILENO, buf, r);

    close(fd);
    return 0;
}
