// Like the build: the generator turns the files into a table, and the compiler makes a small library of it.
#include "live.h"

#include <dirent.h>
#include <dlfcn.h>
#include <spawn.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>

#include "face.h"

extern char **environ;

static void *library;
static uint64_t loaded, last_seen; // states of the files

// Changes when a layout file is saved, added or removed. The order in which a folder is read does not matter.
static uint64_t state_of(const char *folder)
{
    DIR *d = opendir(folder);
    if (!d) return 0;
    uint64_t sum = 0;
    for (struct dirent *f; (f = readdir(d));) {
        size_t n = strlen(f->d_name);
        char path[1024];
        struct stat s;
        if (f->d_name[0] == '.' || n < 6 || strcmp(f->d_name + n - 5, ".toml") != 0) continue;
        if (snprintf(path, sizeof path, "%s/%s", folder, f->d_name) >= (int)sizeof path || stat(path, &s) != 0)
            continue;
        uint64_t h = 14695981039346656037u;
        for (const char *c = path; *c; c++) h = (h ^ (uint8_t)*c) * 1099511628211u;
        const uint64_t parts[] = {(uint64_t)s.st_mtim.tv_sec, (uint64_t)s.st_mtim.tv_nsec, (uint64_t)s.st_size};
        for (int i = 0; i < 3; i++) h = (h ^ parts[i]) * 1099511628211u;
        sum += h;
    }
    closedir(d);
    return sum;
}

static bool run(const char *const *arguments)
{
    pid_t child;
    int status;
    if (posix_spawnp(&child, arguments[0], NULL, NULL, (char *const *)arguments, environ) != 0) {
        fprintf(stderr, "Cannot start %s\n", arguments[0]);
        return false;
    }
    return waitpid(child, &status, 0) == child && WIFEXITED(status) && WEXITSTATUS(status) == 0;
}

static bool built_in(int number)
{
    for (int i = 0; i < faces_built.count; i++)
        if (faces_built.face[i].number == number) return true;
    return false;
}

static bool load(const char *folder)
{
    char temp[] = "/tmp/sedum-faces-XXXXXX", source[64], binary[64];
    if (!mkdtemp(temp)) return perror(temp), false;
    snprintf(source, sizeof source, "%s/faces.c", temp);
    snprintf(binary, sizeof binary, "%s/faces.so", temp); // a new name each time, or dlopen returns the old one
    const char *const generate[] = {LIVE_PYTHON, LIVE_GENERATOR, folder, "--tables", source, NULL};
    const char *const compile[] = {LIVE_COMPILER, "-shared", "-fPIC", "-I", LIVE_INCLUDE, "-o", binary, source, NULL};
    void *fresh = run(generate) && run(compile) ? dlopen(binary, RTLD_NOW | RTLD_LOCAL) : NULL;
    unlink(source);
    unlink(binary);
    rmdir(temp);
    const face_list *list = fresh ? dlsym(fresh, "faces_built") : NULL;
    if (!list) {
        fprintf(stderr, "The faces stay as they were.\n");
        return false;
    }
    faces_use(list);
    if (library) dlclose(library);
    library = fresh;
    printf("Faces loaded.\n");
    for (int i = 0; i < list->count; i++)
        if (!built_in(list->face[i].number))
            printf("Face number %d can be chosen after the next build.\n", list->face[i].number);
    fflush(stdout);
    return true;
}

bool live_faces(const char *folder)
{
    char parts[1024];
    snprintf(parts, sizeof parts, "%s/parts", folder);
    uint64_t seen = state_of(folder) + state_of(parts);
    bool settled = seen == last_seen; // an editor may still be writing
    last_seen = seen;
    if (!seen || !settled || seen == loaded) return false;
    loaded = seen; // a mistake is printed once
    return load(folder);
}

void live_end(void)
{
    faces_use(NULL);
    if (library) dlclose(library);
    library = NULL;
    loaded = last_seen = 0;
}
