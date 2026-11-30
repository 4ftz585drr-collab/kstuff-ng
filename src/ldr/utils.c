#include "utils.h"
#include "types.h"

#include <stdarg.h>
#include <string.h>
#include <strings.h>
#include <stdio.h>

void notify(const char* fmt, ...) {
    notify_request_t req = {};
    va_list args;
    va_start(args, fmt);
    vsnprintf(req.message, sizeof(req.message) - 1, fmt, args);
    va_end(args);
    sceKernelSendNotificationRequest(0, &req, sizeof(req), 0);

    va_list args2;
    va_start(args2, fmt);
    vprintf(fmt, args2);
    printf("\n");
    va_end(args2);
    fflush(stdout);
}

int is_appmeta_file(const char* name) {
    if (!strcasecmp(name, "param.json") || !strcasecmp(name, "param.sfo")) return 1;
    const char* ext = strrchr(name, '.');
    if (!ext) return 0;
    return !strcasecmp(ext, ".png") || !strcasecmp(ext, ".dds") || !strcasecmp(ext, ".at9");
}
