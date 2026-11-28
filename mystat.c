// mystat.c - simple version of stat: calls stat() on a file/directory and prints its metadata
#include <stdio.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <time.h>
#include <pwd.h>
#include <grp.h>

static const char *file_type(mode_t m) {
    if (S_ISREG(m))  return "regular file";
    if (S_ISDIR(m))  return "directory";
    if (S_ISLNK(m))  return "symbolic link";
    if (S_ISCHR(m))  return "character device";
    if (S_ISBLK(m))  return "block device";
    if (S_ISFIFO(m)) return "FIFO";
    if (S_ISSOCK(m)) return "socket";
    return "unknown";
}

int main(int argc, char *argv[]) {
    if (argc != 2) {
        fprintf(stderr, "usage: %s <file>\n", argv[0]);
        exit(1);
    }
    struct stat sb;
    // lstat: for a symlink, look at the link itself, not the file it points to (same as the real stat command)
    if (lstat(argv[1], &sb) == -1) {
        perror("stat");
        exit(1);
    }
    struct passwd *pw = getpwuid(sb.st_uid);
    struct group  *gr = getgrgid(sb.st_gid);

    printf("  File: %s\n", argv[1]);
    printf("  Type: %s\n", file_type(sb.st_mode));
    printf("  Size: %lld bytes\n", (long long)sb.st_size);
    printf("Blocks: %lld (512-byte units)\n", (long long)sb.st_blocks);
    printf("IO Blk: %ld\n", (long)sb.st_blksize);
    printf(" Inode: %llu\n", (unsigned long long)sb.st_ino);
    printf(" Links: %ld\n", (long)sb.st_nlink);
    printf("Device: %lld\n", (long long)sb.st_dev);
    printf("Access: %04o\n", (unsigned)(sb.st_mode & 07777));
    printf("   Uid: %d (%s)\n", sb.st_uid, pw ? pw->pw_name : "?");
    printf("   Gid: %d (%s)\n", sb.st_gid, gr ? gr->gr_name : "?");
    printf("Access time: %s", ctime(&sb.st_atime));
    printf("Modify time: %s", ctime(&sb.st_mtime));
    printf("Change time: %s", ctime(&sb.st_ctime));
    return 0;
}
