#include "storage.h"

#include <errno.h>
#include <stdio.h>
#include <sys/stat.h>

static const char *folder;

bool storage_open(const char *path)
{
    folder = path;
    return mkdir(path, 0755) == 0 || errno == EEXIST;
}

static FILE *file(const char *name, const char *mode)
{
    char path[1024];
    snprintf(path, sizeof path, "%s/%s", folder, name);
    return fopen(path, mode);
}

bool storage_read(const char *name, void *buf, size_t max, size_t *size)
{
    FILE *f = file(name, "rb");
    if (!f) return false;
    *size = fread(buf, 1, max, f);
    fclose(f);
    return true;
}

void storage_write(const char *name, const void *buf, size_t size)
{
    FILE *f = file(name, "wb");
    if (!f || fwrite(buf, 1, size, f) != size) perror("sedum-sim: cannot store settings");
    if (f) fclose(f);
}
