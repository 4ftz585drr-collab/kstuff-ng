#include "image.h"
#include <stdio.h> 
#include <string.h>
#include <dirent.h>
#include <strings.h>
#include <errno.h>
#include <fcntl.h>
#include <sys/stat.h>

bool is_ufs_image(const char* name) {
    const char* dot = strrchr(name, '.');
    if (!dot) return false;
    return !strcasecmp(dot, ".ffpkg") || !strcasecmp(dot, ".ufs");
}

bool is_pfs_image(const char* name) {
    const char* dot = strrchr(name, '.');
    if (!dot) return false;
    return !strcasecmp(dot, ".pfs");
}

bool is_pfsc_image(const char* name) {
    const char* dot = strrchr(name, '.');
    if (!dot) return false;
    return !strcasecmp(dot, ".ffpfsc");
}

bool is_exfat_image(const char* name) {
    const char* dot = strrchr(name, '.');
    if (!dot) return false;
    return !strcasecmp(dot, ".exfat") || !strcasecmp(dot, ".img");
}

int find_image_in_dir(const char* dir, char* out, size_t out_sz,
                             bool* is_ufs_out, bool* is_pfs_out, bool* is_pfsc_out, bool* is_exfat_out) {
    if (out && out_sz) out[0] = '\0';
    if (is_ufs_out) *is_ufs_out = false;
    if (is_pfs_out) *is_pfs_out = false;
    if (is_pfsc_out) *is_pfsc_out = false;
    if (is_exfat_out) *is_exfat_out = false;
    if (!dir || !out || !out_sz || !is_ufs_out || !is_pfs_out ||
        !is_pfsc_out || !is_exfat_out) {
        errno = EINVAL;
        return 0;
    }
    DIR* d = opendir(dir);
    if (!d) return 0;
    int result = 0, saved_errno = 0;
    bool ufs = false, pfs = false, pfsc = false, exfat = false;
    for (;;) {
        errno = 0;
        struct dirent* e = readdir(d);
        if (!e) { saved_errno = errno; break; }
        if (e->d_name[0] == '.') continue;
        ufs = is_ufs_image(e->d_name);
        pfs = is_pfs_image(e->d_name);
        pfsc = is_pfsc_image(e->d_name);
        exfat = is_exfat_image(e->d_name);
        if (!ufs && !pfs && !pfsc && !exfat) continue;
        struct stat st;
        if (fstatat(dirfd(d), e->d_name, &st, AT_SYMLINK_NOFOLLOW) != 0) {
            saved_errno = errno;
            break;
        }
        if (!S_ISREG(st.st_mode)) continue;
        int n = snprintf(out, out_sz, "%s/%s", dir, e->d_name);
        if (n < 0 || (size_t)n >= out_sz) {
            saved_errno = n < 0 ? EIO : ENAMETOOLONG;
            break;
        }
        result = 1;
        break;
    }
    if (closedir(d) != 0 && !saved_errno) {
        saved_errno = errno;
        result = 0;
    }
    if (result) {
        *is_ufs_out = ufs;
        *is_pfs_out = pfs;
        *is_pfsc_out = pfsc;
        *is_exfat_out = exfat;
    } else {
        out[0] = '\0';
    }
    errno = saved_errno;
    return result;
}
