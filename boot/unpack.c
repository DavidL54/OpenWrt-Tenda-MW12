/* Restore selected gzip-packed files before OpenWrt init. No flash access. */
#define _POSIX_C_SOURCE 200809L
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#include <zlib.h>

static void fail(const char *what) { perror(what); exit(1); }

int main(int argc, char **argv)
{
    char line[PATH_MAX + 80], path[PATH_MAX], packed[PATH_MAX], tmp[PATH_MAX];
    unsigned char buf[32768];
    FILE *manifest;
    if (argc != 2) return 2;
    manifest = fopen(argv[1], "r");
    if (!manifest) fail("open manifest");
    while (fgets(line, sizeof(line), manifest)) {
        unsigned mode;
        unsigned long expected, total = 0;
        char extra;
        int fd, n, written;
        gzFile input;
        if (sscanf(line, "%o %lu %4095s %c", &mode, &expected, path, &extra) != 3 ||
            mode > 0777 || !expected || path[0] == '/' ||
            strstr(path, "..") || strchr(path, '\\') ||
            strlen(path) + 8 >= sizeof(packed)) {
            fprintf(stderr, "Invalid packed file manifest\n"); return 1;
        }
        size_t pathlen = strlen(path);
        memcpy(packed, path, pathlen);
        memcpy(packed + pathlen, ".gz", 4);
        memcpy(tmp, path, pathlen);
        memcpy(tmp + pathlen, ".new", 5);
        if (access(path, F_OK) == 0) { errno = EEXIST; fail(path); }
        input = gzopen(packed, "rb");
        if (!input) fail(packed);
        fd = open(tmp, O_WRONLY | O_CREAT | O_EXCL | O_NOFOLLOW, 0600);
        if (fd < 0) fail(tmp);
        while ((n = gzread(input, buf, sizeof(buf))) > 0) {
            total += (unsigned long)n;
            if (total > expected) { fprintf(stderr, "Oversized packed file\n"); return 1; }
            for (int off = 0; off < n; off += written) {
                written = write(fd, buf + off, n - off);
                if (written <= 0) fail("write unpacked file");
            }
        }
        if (n < 0 || total != expected || !gzeof(input) || gzclose(input) != Z_OK) {
            fprintf(stderr, "Packed file corrupt: %s\n", path); return 1;
        }
        if (fchmod(fd, mode) || close(fd) || rename(tmp, path) || unlink(packed))
            fail("install unpacked file");
    }
    if (ferror(manifest) || fclose(manifest)) fail("read manifest");
    return 0;
}
