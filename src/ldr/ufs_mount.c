#include "ufs_mount.h"
#include "types.h"
#include "mount_helpers.h"
#include "utils.h"

#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
#include <errno.h>
#include <string.h>
#include <time.h>
#include <sys/ioctl.h>
#include <sys/uio.h>
#include <sys/mount.h>
#include <stdio.h>

bool mount_ufs_image(const char* file_path, char* out_mount_point, bool* created) {
    *created = false;
    struct stat st;
    if (stat(file_path, &st) != 0) {
        notify("stat failed: %s", strerror(errno));
        return false;
    }

    time_t now = time(NULL);
    if (difftime(now, st.st_mtime) < 12.0) {
        notify("Image too new (%.0fs) - skipping", difftime(now, st.st_mtime));
        return false;
    }

    if (build_image_mount_point(file_path, "/data/imgmnt/ufsmnt", out_mount_point) != 0)
        return false;

    if (is_mounted_as(out_mount_point, "ufs")) {
        notify("UFS already mounted at %s", out_mount_point);
        return true;
    }

    if (mkdir(out_mount_point, 0777) != 0 && errno != EEXIST) {
        notify("mkdir failed: %s", strerror(errno));
        return false;
    }

    int mdctl = open("/dev/mdctl", O_RDWR);
    if (mdctl < 0) {
        notify("/dev/mdctl open failed: %s", strerror(errno));
        return false;
    }

    struct md_ioctl mdio = {0};
    mdio.md_version    = MDIOVERSION;
    mdio.md_type       = MD_VNODE;
    mdio.md_file       = (char*)file_path;
    mdio.md_mediasize  = st.st_size;
    mdio.md_sectorsize = 512;
    mdio.md_options    = MD_AUTOUNIT | MD_READONLY;

    int ret = ioctl(mdctl, (unsigned long)MDIOCATTACH, &mdio);
    if (ret != 0) {
        mdio.md_options = MD_AUTOUNIT;
        ret = ioctl(mdctl, (unsigned long)MDIOCATTACH, &mdio);
        if (ret != 0) {
            notify("MDIOCATTACH failed: %s (errno %d)", strerror(errno), errno);
            close(mdctl);
            return false;
        }
    }

    char devname[32];
    snprintf(devname, sizeof(devname), "/dev/md%u", mdio.md_unit);

    //notify("UFS attached as %s", devname);

    struct iovec iov[] = {
        IOVEC_ENTRY("fstype"), IOVEC_ENTRY("ufs"),
        IOVEC_ENTRY("fspath"), IOVEC_ENTRY(out_mount_point),
        IOVEC_ENTRY("from"),   IOVEC_ENTRY(devname),
    };

    ret = nmount(iov, IOVEC_SIZE(iov), 0);
    if (ret != 0) {
        //notify("nmount rw failed: %s - falling back to rdonly", strerror(errno));
        ret = nmount(iov, IOVEC_SIZE(iov), MNT_RDONLY);
        if (ret != 0) {
            notify("nmount ufs failed: %s", strerror(errno));
            mdio.md_options = 0;
            if (ioctl(mdctl, (unsigned long)MDIOCDETACH, &mdio) != 0)
                notify("Failed to detach %s: %s", devname, strerror(errno));
            close(mdctl);
            return false;
        }
    }

    close(mdctl);
    *created = true;
    return true;
}

void unmount_ufs(const char* mount_point) {
    if (!mount_point || !*mount_point) return;

    if (unmount_image(mount_point, "ufs") != 0) {
        notify("Failed to unmount %s: %s", mount_point, strerror(errno));
        return;
    }

    if (rmdir(mount_point) != 0 && errno != ENOENT) {
        notify("Failed to remove UFS mount dir %s: %s", mount_point, strerror(errno));
    }
}
