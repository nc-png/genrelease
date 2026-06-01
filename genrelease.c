/*
 * genrelease - generate a fake release directory of sparse RAR
 * volumes plus a matching SFV file.
 *
 *   ./genrelease -f <files> -s <size_in_MB>
 *
 * Example:
 *   ./genrelease -f 20 -s 500
 *     -> Please.Nuke.Me.S52E32.20x500M-Sattie/
 *          please.nuke.me.ab02cd45.s52e32.20x500m-sattie.rar
 *          please.nuke.me.ab02cd45.s52e32.20x500m-sattie.r00
 *          ...
 *          please.nuke.me.ab02cd45.s52e32.20x500m-sattie.r18
 *          please.nuke.me.ab02cd45.s52e32.20x500m-sattie.sfv
 *
 * The volumes are sparse files (instant to create, no disk usage). Because
 * every volume is the same length of zero bytes, they all share one CRC32,
 * which we compute exactly once.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <unistd.h>
#include <fcntl.h>
#include <time.h>
#include <errno.h>
#include <sys/stat.h>
#include <sys/types.h>

#include <zlib-ng.h>

static const char ALPHANUM[] = "abcdefghijklmnopqrstuvwxyz0123456789";

static void random_string(char *out, size_t len)
{
    for (size_t i = 0; i < len; i++)
        out[i] = ALPHANUM[rand() % (sizeof(ALPHANUM) - 1)];
    out[len] = '\0';
}

/* CRC32 of `bytes` zero bytes, computed by streaming a zero buffer. */
static uint32_t crc32_of_zeros(size_t bytes)
{
    const size_t CHUNK = 1u << 20; /* 1 MiB */
    unsigned char *zeros = calloc(1, CHUNK);
    if (!zeros) {
        perror("calloc");
        exit(1);
    }

    uint32_t crc = zng_crc32_z(0L, NULL, 0);
    size_t remaining = bytes;
    while (remaining) {
        size_t n = remaining < CHUNK ? remaining : CHUNK;
        crc = zng_crc32_z(crc, zeros, n);
        remaining -= n;
    }

    free(zeros);
    return crc;
}

/* Create a sparse file of `bytes` length at dir/name. Returns 0 on success. */
static int make_sparse(const char *dir, const char *name, off_t bytes)
{
    char path[4096];
    snprintf(path, sizeof(path), "%s/%s", dir, name);

    int fd = open(path, O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if (fd < 0) {
        fprintf(stderr, "open %s: %s\n", path, strerror(errno));
        return -1;
    }
    if (ftruncate(fd, bytes) != 0) {
        fprintf(stderr, "ftruncate %s: %s\n", path, strerror(errno));
        close(fd);
        return -1;
    }
    close(fd);
    return 0;
}

static void usage(const char *argv0)
{
    fprintf(stderr, "Usage: %s -f <files> -s <size_in_MB>\n", argv0);
}

int main(int argc, char **argv)
{
    int files = 0;
    int size_mb = 0;

    int opt;
    while ((opt = getopt(argc, argv, "f:s:")) != -1) {
        switch (opt) {
        case 'f': files   = atoi(optarg); break;
        case 's': size_mb = atoi(optarg); break;
        default:  usage(argv[0]); return 1;
        }
    }

    if (files < 1 || size_mb < 1) {
        usage(argv[0]);
        return 1;
    }

    srand((unsigned)(time(NULL) ^ (getpid() << 16)));

    int season = rand() % 100;   /* 00 - 99 */
    int episode = rand() % 100;  /* 00 - 99 */

    char tag[9];
    random_string(tag, 8);

    /* Directory: Please.Nuke.Me.S52E32.20x500M-Sattie */
    char dir[256];
    snprintf(dir, sizeof(dir), "Please.Nuke.Me.S%02dE%02d.%dx%dM-Sattie",
             season, episode, files, size_mb);

    if (mkdir(dir, 0755) != 0 && errno != EEXIST) {
        fprintf(stderr, "mkdir %s: %s\n", dir, strerror(errno));
        return 1;
    }

    /* Shared filename stem (lowercase):
     * please.nuke.me.ab02cd45.s52e32.20x500m-sattie */
    char stem[256];
    snprintf(stem, sizeof(stem), "please.nuke.me.%s.s%02de%02d.%dx%dm-sattie",
             tag, season, episode, files, size_mb);

    off_t bytes = (off_t)size_mb * 1024 * 1024;

    /* All volumes are identical-length zero files -> one CRC for all. */
    uint32_t crc = crc32_of_zeros((size_t)bytes);

    char sfv_path[4096];
    snprintf(sfv_path, sizeof(sfv_path), "%s/%s.sfv", dir, stem);
    FILE *sfv = fopen(sfv_path, "w");
    if (!sfv) {
        fprintf(stderr, "fopen %s: %s\n", sfv_path, strerror(errno));
        return 1;
    }

    /* First volume is .rar, the remaining files are .r00, .r01, ... */
    for (int i = 0; i < files; i++) {
        char name[300];
        if (i == 0)
            snprintf(name, sizeof(name), "%s.rar", stem);
        else
            snprintf(name, sizeof(name), "%s.r%02d", stem, i - 1);

        if (make_sparse(dir, name, bytes) != 0)
            return 1;

        fprintf(sfv, "%s %08X\n", name, crc);
    }

    fclose(sfv);

    printf("%s\n", dir);
    return 0;
}
