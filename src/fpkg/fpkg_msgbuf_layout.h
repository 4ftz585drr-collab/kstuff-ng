#ifndef FPKG_MSGBUF_LAYOUT_H
#define FPKG_MSGBUF_LAYOUT_H
#include "fpkg_bootstrap_layout.h"

/* GET_MSGBUF uses the MP4 DMA aperture only to upload executable code. */
#define FPKG_MSGBUF_PREFIX_SIZE 0x28
#define FPKG_MSGBUF_BLOB_SIZE 0x7e0
#define FPKG_MSGBUF_STOCK_SIZE (FPKG_MSGBUF_PREFIX_SIZE + FPKG_MSGBUF_BLOB_SIZE)
#define FPKG_MSGBUF_RECORD_COUNT FPKG_BOOTSTRAP_COUNT
#define FPKG_MSGBUF_GUARD_COUNT FPKG_BOOTSTRAP_GUARDS
#define FPKG_MSGBUF_PLAINTEXT_END FPKG_BOOTSTRAP_PLAINTEXT_END
#define FPKG_MSGBUF_CAVES_END FPKG_BOOTSTRAP_CAVES_END
#define FPKG_MSGBUF_INTERNAL_END FPKG_BOOTSTRAP_INTERNAL_END
#define A53_DMA_BASE_PA 0x78000000
#define MSGBUF_DMA_SOURCE_PA 0x78004000
#define A53_DMA_AUX_SOURCE_PA 0x78005000
#define MSGBUF_CODE_ONLY_FIRMWARE(firmware) \
    ((firmware) == 0x11600000U || \
     ((firmware) >= 0x13000000U && (firmware) <= 0x13600000U) || \
     (firmware) == 0x14000000U || (firmware) == 0x14100000U)

/* The 0x68-byte DECI response prefix is shared by the 11.60+ paths. */
#define MSGBUF_DECI_PREFIX_SIZE 0x68
#define MSGBUF_ALIGNED_BT_BODY_SIZE 0x20

/* 11.60+ stages the same worker in the free tail of the dev-loader text
 * page. The next mapped segment begins at 0x123000/0x124000 respectively. */
#define MSGBUF_NEW_WORKER_VA_1160 0x122608
#define MSGBUF_NEW_WORKER_VA_1200 0x123608
/* Devkit 13.60 text extends through 0x12459c; leave a DMA prefix margin. */
#define MSGBUF_NEW_WORKER_VA_1360_DEVKIT 0x124688
#define MSGBUF_NEW_DISPATCH_VA_1160 0x11e2a8
#define MSGBUF_NEW_DISPATCH_VA_1200 0x11f2b0
#define MSGBUF_NEW_MAX_LANDING_SPAN 0x9e0
#define MSGBUF_NEW_DATA_VA_1160 0x11e000
#define MSGBUF_NEW_DATA_VA_1200 0x11f000
#define MSGBUF_NEW_DATA_SIZE 0x2300
/* Publish the command type, size, and handler of GET_BACKTRACE. Stock SDBG
 * dispatch looks up the type at entry+8 and calls the handler at entry+0x18;
 * its first word is not needed before the worker restores the full window.
 * The response header and bounded suffix are saved beside the worker. */
#define MSGBUF_NEW_TABLE_PUBLISH_OFF_1160 0x258U
#define MSGBUF_NEW_TABLE_PUBLISH_OFF_1200 0x260U
#define MSGBUF_NEW_TABLE_PUBLISH_SIZE_1160 0x18U
#define MSGBUF_NEW_TABLE_PUBLISH_SIZE_1200 0x18U
#define MSGBUF_NEW_TABLE_SNAPSHOT_PREFIX 0x90U
#define MSGBUF_NEW_TABLE_SNAPSHOT_SIZE 0x290U
#define MSGBUF_NEW_TABLE_READ_LANDING_OFF 0x500U
/* Begin the body at the GET_BACKTRACE table entry. */
#define MSGBUF_NEW_TABLE_BODY_SIZE 0x70
/* The observed GET_MSGBUF suffix ends at body+0xb6. Stop before the next
 * DECI protocol descriptor at body+0xb8. */
#define MSGBUF_NEW_MAX_TEXT_SIZE 0xb7
#define MSGBUF_NEW_HOOK_STOCK_SIZE 0x120

/* 11.60 and 13.00-14.10 have a four-byte-aligned GET_BACKTRACE entry.
 * 12.x starts on an eight-byte boundary and uses no branch padding.
 * Pinned stock data covers the larger span for every code hook. */
#define MSGBUF_SHARED_BT_HOOK_VA 0x1115f4
#define MSGBUF_SHARED_BT_HOOK_PA (MSGBUF_SHARED_BT_HOOK_VA + 0x87f00000)
#define MSGBUF_SHARED_BT_PREFIX_SIZE 0x6c
#define MSGBUF_SHARED_BT_PAD_SIZE 4
#define MSGBUF_SHARED_BT_PINNED_SIZE 0x180
#define MSGBUF_SHARED_BT_BODY_SIZE \
    (MSGBUF_ALIGNED_BT_BODY_SIZE + MSGBUF_SHARED_BT_PAD_SIZE)
/* Reserve the same bounded executable landing for each firmware variant. */
#define MSGBUF_SHARED_BT_BLOB_SIZE FPKG_BOOTSTRAP_WORKER_SIZE
#define MSGBUF_SHARED_BT_UPLOAD_SIZE MSGBUF_SHARED_BT_BLOB_SIZE
#define MSGBUF_SHARED_BT_MAX_TEXT_SIZE 0x117
/* Pinned GET_BACKTRACE stock spans end exactly at GET_MSGBUF. The 12.x
 * handler starts four bytes earlier; 11.60+ keeps its branch installed. */
#define MSGBUF_SHARED_BT_HOOK_STOCK_SIZE 0x1e0
#define MSGBUF_1200_BT_HOOK_STOCK_SIZE 0x1dc

#endif
