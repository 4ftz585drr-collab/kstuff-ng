#ifndef UTILS_H
#define UTILS_H

#include "types.h"
#include "file_utils.h"

void notify(const char *fmt, ...);
int is_appmeta_file(const char *name);

int sceKernelSendNotificationRequest(int, notify_request_t*, size_t, int);

#endif
