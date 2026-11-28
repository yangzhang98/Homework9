// myls.c - simple version of ls, supports -l
// Usage: myls [-l] [directory]
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <dirent.h>
#include <sys/stat.h>
#include <pwd.h>
#include <grp.h>
#include <time.h>
#include <limits.h>

// Turn st_mode into a string like "drwxr-xr-x"
static void mode_to_str(mode_t m, char *s) {
    s[0] = S_ISDIR(m) ? 'd' : S_ISLNK(m) ? 'l' : S_ISCHR(m) ? 'c' :
           S_ISBLK(m) ? 'b' : S_ISFIFO(m) ? 'p' : S_ISSOCK(m) ? 's' : '-';
    const char *rwx = "rwxrwxrwx";
    for (int i = 0; i < 9; i++)
        s[i + 1] = (m & (1 << (8 - i))) ? rwx[i] : '-';
    s[10] = '\0';
}

static void print_long(const char *dir, const char *name) {
    char path[PATH_MAX];
    snprintf(path, sizeof(path), "%s/%s", dir, name);   // readdir only gives the name, so build the full path before calling stat
    struct stat sb;
    if (lstat(path, &sb) == -1) { perror(path); return; }

    char mode[11];
    mode_to_str(sb.st_mode, mode);
    struct passwd *pw = getpwuid(sb.st_uid);
    struct group  *gr = getgrgid(sb.st_gid);
    char tbuf[32];
    strftime(tbuf, sizeof(tbuf), "%b %e %H:%M", localtime(&sb.st_mtime));

    printf("%s %3ld %-8s %-8s %8lld %s %s",
           mode, (long)sb.st_nlink,
           pw ? pw->pw_name : "?", gr ? gr->gr_name : "?",
           (long long)sb.st_size, tbuf, name);
    if (S_ISLNK(sb.st_mode)) {               // for symlinks, also show where it points
        char target[PATH_MAX];
        ssize_t n = readlink(path, target, sizeof(target) - 1);
        if (n >= 0) { target[n] = '\0'; printf(" -> %s", target); }
    }
    printf("\n");
}

int main(int argc, char *argv[]) {
    int longfmt = 0;
    int opt;
    while ((opt = getopt(argc, argv, "l")) != -1) {
        if (opt == 'l') longfmt = 1;
        else { fprintf(stderr, "usage: %s [-l] [dir]\n", argv[0]); exit(1); }
    }

    char cwd[PATH_MAX];
    const char *dir;
    if (optind < argc) dir = argv[optind];
    else {
        if (getcwd(cwd, sizeof(cwd)) == NULL) { perror("getcwd"); exit(1); }
        dir = cwd;
    }

    DIR *dp = opendir(dir);
    if (dp == NULL) { perror(dir); exit(1); }

    struct dirent *d;
    while ((d = readdir(dp)) != NULL) {
        if (d->d_name[0] == '.') continue;   // like ls, hide dotfiles and . .. by default
        if (longfmt) print_long(dir, d->d_name);
        else         printf("%s\n", d->d_name);
    }
    closedir(dp);
    return 0;
}
