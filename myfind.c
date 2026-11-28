// myfind.c - 递归遍历目录树，类似 find
// 用法: myfind [dir] [-name PATTERN] [-type f|d|l] [-maxdepth N]
//   不给 dir 就从当前目录 "." 开始
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dirent.h>
#include <sys/stat.h>
#include <fnmatch.h>
#include <limits.h>

static const char *name_pat = NULL;   // -name 通配符，如 "*.c"
static char type_filter = 0;          // -type f/d/l
static int maxdepth = -1;             // -maxdepth，-1 表示不限

static int match(const char *path, const char *name, const struct stat *sb) {
    if (name_pat && fnmatch(name_pat, name, 0) != 0) return 0;
    if (type_filter == 'f' && !S_ISREG(sb->st_mode)) return 0;
    if (type_filter == 'd' && !S_ISDIR(sb->st_mode)) return 0;
    if (type_filter == 'l' && !S_ISLNK(sb->st_mode)) return 0;
    (void)path;
    return 1;
}

static void walk(const char *path, const char *name, int depth) {
    struct stat sb;
    // 用 lstat：遇到符号链接不跟进去，避免链接成环导致死循环
    if (lstat(path, &sb) == -1) { perror(path); return; }

    if (match(path, name, &sb)) printf("%s\n", path);

    if (!S_ISDIR(sb.st_mode)) return;              // 不是目录就到底了
    if (maxdepth >= 0 && depth >= maxdepth) return;

    DIR *dp = opendir(path);
    if (!dp) { perror(path); return; }
    struct dirent *d;
    while ((d = readdir(dp)) != NULL) {
        // 一定要跳过 . 和 ..，不然会无限递归
        if (strcmp(d->d_name, ".") == 0 || strcmp(d->d_name, "..") == 0) continue;
        char child[PATH_MAX];
        snprintf(child, sizeof(child), "%s/%s", path, d->d_name);
        walk(child, d->d_name, depth + 1);
    }
    closedir(dp);
}

int main(int argc, char *argv[]) {
    const char *root = ".";
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "-name") == 0 && i + 1 < argc)          name_pat = argv[++i];
        else if (strcmp(argv[i], "-type") == 0 && i + 1 < argc)     type_filter = argv[++i][0];
        else if (strcmp(argv[i], "-maxdepth") == 0 && i + 1 < argc) maxdepth = atoi(argv[++i]);
        else if (argv[i][0] != '-')                                  root = argv[i];
        else { fprintf(stderr, "usage: %s [dir] [-name PAT] [-type f|d|l] [-maxdepth N]\n", argv[0]); exit(1); }
    }
    walk(root, root, 0);
    return 0;
}
