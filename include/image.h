#ifndef IMAGE_H
#define IMAGE_H

#include <stdbool.h>
#include <stddef.h>

bool is_pfs_image(const char *name);
bool is_pfsc_image(const char *name);
bool is_ufs_image(const char *name);
bool is_exfat_image(const char *name);

/* 1: regular image found; 0: no match (errno=0) or error (errno set).
 * On failure out_path is empty and all type flags are false. */
int find_image_in_dir(const char *dir, char *out_path, size_t out_sz,
                      bool *is_ufs_out, bool *is_pfs_out, bool* is_pfsc_out, bool *is_exfat_out);

#endif
