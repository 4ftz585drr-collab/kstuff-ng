#include "file_utils.h"

#include <sys/stat.h>
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#define COPY_BUFFER_SIZE 0x800000

static int normalize_directory_path(const char *path, char out[PATH_MAX]) {
    if (!path || !*path) { errno = EINVAL; return -1; }
    size_t length = strlen(path);
    while (length > 1 && path[length - 1] == '/') --length;
    if (length >= PATH_MAX) { errno = ENAMETOOLONG; return -1; }
    memcpy(out, path, length);
    out[length] = '\0';
    return 0;
}

static int close_directory(DIR *dir, int result) {
    int saved_errno = errno;
    if (closedir(dir) != 0 && result == 0) return -1;
    if (result != 0) errno = saved_errno;
    return result;
}

static DIR *open_directory_at(int parent, const char *path) {
    int fd = openat(parent, path, O_RDONLY | O_DIRECTORY | O_NOFOLLOW);
    if (fd < 0) return NULL;
    DIR *dir = fdopendir(fd);
    if (!dir) {
        int saved_errno = errno;
        close(fd);
        errno = saved_errno;
    }
    return dir;
}

int copy_file(const char *src, const char *dst) {
    int result = -1, fd_out = -1;
    char *buffer = NULL;
    struct stat source, target;
    int fd_in = open(src, O_RDONLY | O_NOFOLLOW | O_NONBLOCK);
    if (fd_in < 0) return -1;
    if (fstat(fd_in, &source) != 0) goto out;
    if (!S_ISREG(source.st_mode) || source.st_size < 0) {
        errno = EINVAL;
        goto out;
    }
    buffer = malloc(COPY_BUFFER_SIZE);
    if (!buffer) goto out;
    fd_out = open(dst, O_WRONLY | O_CREAT | O_NOFOLLOW | O_NONBLOCK,
                  (source.st_mode & 0777) | 0600);
    if (fd_out < 0 || fstat(fd_out, &target) != 0) goto out;
    if (!S_ISREG(target.st_mode) ||
        (source.st_dev == target.st_dev && source.st_ino == target.st_ino)) {
        errno = EINVAL;
        goto out;
    }
    if (ftruncate(fd_out, 0) != 0) goto out;

    /* Synchronous I/O keeps ownership of the buffer local, including errors. */
    off_t remaining = source.st_size;
    while (remaining > 0) {
        size_t chunk = remaining < COPY_BUFFER_SIZE
                     ? (size_t)remaining : COPY_BUFFER_SIZE;
        ssize_t count;
        do { count = read(fd_in, buffer, chunk); }
        while (count < 0 && errno == EINTR);
        if (count < 0) goto out;
        if (count == 0) { errno = EIO; goto out; }
        size_t written = 0;
        while (written < (size_t)count) {
            ssize_t n = write(fd_out, buffer + written, (size_t)count - written);
            if (n < 0 && errno == EINTR) continue;
            if (n < 0) goto out;
            if (n == 0) { errno = EIO; goto out; }
            written += (size_t)n;
        }
        remaining -= count;
    }
    result = 0;
out:;
    int saved_errno = errno;
    free(buffer);
    close(fd_in);
    if (fd_out >= 0 && close(fd_out) != 0 && result == 0) return -1;
    if (result != 0) errno = saved_errno;
    return result;
}

static int join_path(char *out, size_t size, const char *dir, const char *name) {
    int n = snprintf(out, size, "%s/%s", dir, name);
    if (n < 0) return -1;
    if ((size_t)n >= size) { errno = ENAMETOOLONG; return -1; }
    return 0;
}

static int copy_directory(const char *src, const char *dst) {
    DIR *dir = open_directory_at(AT_FDCWD, src);
    if (!dir) return -1;
    int result = -1;
    struct stat target;
    if (mkdir(dst, 0755) != 0 && errno != EEXIST) goto out;
    if (lstat(dst, &target) != 0) goto out;
    if (!S_ISDIR(target.st_mode)) { errno = ENOTDIR; goto out; }
    for (;;) {
        errno = 0;
        struct dirent *entry = readdir(dir);
        if (!entry) { result = errno ? -1 : 0; break; }
        if (!strcmp(entry->d_name, ".") || !strcmp(entry->d_name, "..")) continue;
        char source_path[PATH_MAX], target_path[PATH_MAX];
        struct stat st;
        if (join_path(source_path, sizeof(source_path), src, entry->d_name) != 0 ||
            join_path(target_path, sizeof(target_path), dst, entry->d_name) != 0 ||
            fstatat(dirfd(dir), entry->d_name, &st, AT_SYMLINK_NOFOLLOW) != 0)
            break;
        if (S_ISDIR(st.st_mode)) {
            if (copy_directory(source_path, target_path) != 0) break;
        } else if (S_ISREG(st.st_mode)) {
            if (copy_file(source_path, target_path) != 0) break;
        } else {
            errno = ENOTSUP;
            break;
        }
    }
out:
    return close_directory(dir, result);
}

int copy_dir(const char *src, const char *dst) {
    char source_input[PATH_MAX], target_input[PATH_MAX];
    char source_path[PATH_MAX], target_path[PATH_MAX];
    struct stat st;
    if (normalize_directory_path(src, source_input) != 0 ||
        normalize_directory_path(dst, target_input) != 0) return -1;
    if (lstat(source_input, &st) != 0) return -1;
    if (!S_ISDIR(st.st_mode)) { errno = ENOTDIR; return -1; }
    if (!realpath(source_input, source_path)) return -1;
    if (mkdir(target_input, 0755) != 0 && errno != EEXIST) return -1;
    if (lstat(target_input, &st) != 0) return -1;
    if (!S_ISDIR(st.st_mode)) { errno = ENOTDIR; return -1; }
    if (!realpath(target_input, target_path)) return -1;
    size_t length = strlen(source_path);
    if (!strncmp(source_path, target_path, length) &&
        (source_path[length - 1] == '/' || target_path[length] == '/' ||
         target_path[length] == '\0')) {
        errno = EINVAL;
        return -1;
    }
    return copy_directory(source_path, target_path);
}

static int remove_directory_at(int parent, const char *name) {
    DIR *dir = open_directory_at(parent, name);
    if (!dir) return -1;
    int result = -1;
    for (;;) {
        errno = 0;
        struct dirent *entry = readdir(dir);
        if (!entry) { result = errno ? -1 : 0; break; }
        if (!strcmp(entry->d_name, ".") || !strcmp(entry->d_name, "..")) continue;
        struct stat st;
        if (fstatat(dirfd(dir), entry->d_name, &st, AT_SYMLINK_NOFOLLOW) != 0)
            break;
        if (S_ISDIR(st.st_mode)) {
            if (remove_directory_at(dirfd(dir), entry->d_name) != 0) break;
        } else if (unlinkat(dirfd(dir), entry->d_name, 0) != 0) {
            break;
        }
    }
    if (close_directory(dir, result) != 0) return -1;
    return unlinkat(parent, name, AT_REMOVEDIR);
}

int remove_dir(const char *path) {
    char root[PATH_MAX];
    if (normalize_directory_path(path, root) != 0) return -1;
    const char *leaf = strrchr(root, '/');
    leaf = leaf ? leaf + 1 : root;
    if (!*leaf || !strcmp(leaf, ".") || !strcmp(leaf, "..")) {
        errno = EINVAL;
        return -1;
    }
    return remove_directory_at(AT_FDCWD, root);
}
