#ifndef MOUNT_HELPERS_H
#define MOUNT_HELPERS_H

int remount_system_ex(void);
int mount_nullfs(const char *src, const char *dst);
int is_mounted(const char *path);
int is_mounted_as(const char *path, const char *fstype);
int unmount_image(const char *path, const char *fstype);
int build_image_mount_point(const char *file_path, const char *base, char *out);

#endif
