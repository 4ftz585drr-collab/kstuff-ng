#include "exfat_mount.h"
#include "mount_helpers.h"
#include "utils.h"

#include <fcntl.h>
#include <sys/ioctl.h>
#include <sys/mount.h>
#include <sys/stat.h>
#include <sys/uio.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>
#include <time.h>
#include <stdio.h>
#include <stdint.h>

bool mount_exfat_image(const char *file_path, char *out_mount_point, bool *created) {
    *created = false;
    struct stat st;
    if (stat(file_path, &st) != 0) {
        notify("stat failed: %s", strerror(errno));
        return false;
    }

    if (build_image_mount_point(file_path, "/data/imgmnt/exfatmnt", out_mount_point) != 0)
        return false;

    if (is_mounted_as(out_mount_point, "exfatfs")) {
        notify("EXFAT already mounted at %s", out_mount_point);
        return true;
    }

    if (mkdir(out_mount_point, 0777) != 0 && errno != EEXIST) {
        notify("mkdir failed: %s", strerror(errno));
        return false;
    }
	
    // MD attach
    int md_fd=open("/dev/mdctl",O_RDWR);
    if(md_fd>=0){
        struct md_ioctl mdio={0};
        mdio.md_version=MDIOVERSION;
        mdio.md_type=MD_VNODE;
        mdio.md_file=(char*)file_path;
        mdio.md_mediasize=st.st_size;
        mdio.md_sectorsize=512;
        mdio.md_options=MD_AUTOUNIT|MD_READONLY;

        if(ioctl(md_fd,(unsigned long)MDIOCATTACH,&mdio)==0){
            char devname[64]; snprintf(devname,sizeof(devname),"/dev/md%u",mdio.md_unit);
            struct iovec iov[]={
                IOVEC_ENTRY("fstype"),    IOVEC_ENTRY("exfatfs"),
                IOVEC_ENTRY("from"),      IOVEC_ENTRY(devname),
                IOVEC_ENTRY("fspath"),    IOVEC_ENTRY(out_mount_point),
                IOVEC_ENTRY("large"),     IOVEC_ENTRY("yes"),
                IOVEC_ENTRY("timezone"),  IOVEC_ENTRY("static"),
                IOVEC_ENTRY("async"),     IOVEC_ENTRY(NULL),
                IOVEC_ENTRY("noatime"),   IOVEC_ENTRY(NULL),
                IOVEC_ENTRY("ignoreacl"), IOVEC_ENTRY(NULL),
            };
            if(nmount(iov,IOVEC_SIZE(iov),MNT_RDONLY)==0){
                close(md_fd);
                *created = true;
                //notify("exFAT mounted via MD OK → %s",out_mount_point);
                return true;
            }
            mdio.md_options = 0;
            int detached = ioctl(md_fd, (unsigned long)MDIOCDETACH, &mdio);
            close(md_fd);
            if (detached != 0) {
                notify("Failed to detach %s after mount failure", devname);
                return false;
            }
        } else close(md_fd);
    }

    // LVD fallback
    int lvd_fd=open("/dev/lvdctl",O_RDWR);
    if(lvd_fd>=0){
        lvd_kernel_layer_t layer={0};
        layer.source_type=1; 
		layer.entry_flags=0x1;
        layer.path=file_path; 
		layer.offset=0;
        layer.size=(uint64_t)st.st_size;

        lvd_ioctl_attach_t req={0};
        req.io_version=1;
		req.device_id=-1;
        req.sector_size_0=512u;
		req.sector_size_1=req.sector_size_0;
        req.image_type=7;
		req.layer_count=1;
        req.device_size=(uint64_t)st.st_size;
        req.layers_ptr=&layer;

        if(ioctl(lvd_fd,SCE_LVD_IOC_ATTACH,&req)==0 && req.device_id>=0){
            char devname[64]; snprintf(devname,sizeof(devname),"/dev/lvd%d",req.device_id);
            struct iovec iov[]={
                IOVEC_ENTRY("fstype"),    IOVEC_ENTRY("exfatfs"),
                IOVEC_ENTRY("from"),      IOVEC_ENTRY(devname),
                IOVEC_ENTRY("fspath"),    IOVEC_ENTRY(out_mount_point),
                IOVEC_ENTRY("large"),     IOVEC_ENTRY("yes"),
                IOVEC_ENTRY("timezone"),  IOVEC_ENTRY("static"),
                IOVEC_ENTRY("async"),     IOVEC_ENTRY(NULL),
                IOVEC_ENTRY("noatime"),   IOVEC_ENTRY(NULL),
                IOVEC_ENTRY("ignoreacl"), IOVEC_ENTRY(NULL),
            };
            if(nmount(iov,IOVEC_SIZE(iov),MNT_RDONLY)==0){
                close(lvd_fd);
                *created = true;
                //notify("exFAT mounted via LVD OK → %s",out_mount_point);
                return true;
            }
            lvd_ioctl_detach_t detach = {0};
            detach.device_id = req.device_id;
            if (ioctl(lvd_fd, SCE_LVD_IOC_DETACH, &detach) != 0)
                notify("Failed to detach %s after mount failure", devname);
            close(lvd_fd);
        } else close(lvd_fd);
    }

    notify("exFAT mount failed completely");
    return false;
}

void unmount_exfat(const char* mount_point) {
    if (!mount_point || !*mount_point) return;

    if (unmount_image(mount_point, "exfatfs") != 0) {
        notify("Failed to unmount exFAT %s: %s", mount_point, strerror(errno));
        return;
    }

    if (rmdir(mount_point) != 0 && errno != ENOENT) {
        notify("Failed to remove exFAT mount dir %s: %s", mount_point, strerror(errno));
    }
}
