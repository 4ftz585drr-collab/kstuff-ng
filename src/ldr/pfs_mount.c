#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#include <errno.h>
#include <stdbool.h>
#include <stdint.h> 

#include "types.h"
#include "mount_helpers.h"
#include "pfs_mount.h"


bool mount_pfs_image(const char* file_path, char* out_mount_point, bool* created) {
    *created = false;
    if (build_image_mount_point(file_path, "/data/imgmnt/pfsmnt", out_mount_point) != 0)
        return false;

    if (is_mounted_as(out_mount_point, "pfs"))
        return true;

    if (mkdir(out_mount_point, 0777) && errno != EEXIST) {
        notify("mkdir failed: %s", strerror(errno));
        return false;
    }

    //notify("Mounting PFS: %s → %s", file_path, out_mount_point);

    MountSaveDataOpt opt;
    sceFsInitMountSaveDataOpt(&opt);
    opt.budgetid = "system";

    uint8_t key[0x20] = {0};

    int ret = sceFsMountSaveData(&opt, file_path, out_mount_point, key);
    if (ret < 0) {
        notify("PFS mount failed: 0x%08x", ret);
        rmdir(out_mount_point);
        return false;
    }

    *created = true;
    return true;
}

void unmount_pfs(const char* mount_point) {
    if (!mount_point || !*mount_point) return;
    if (unmount_image(mount_point, "pfs") == 0)
        rmdir(mount_point);
}
