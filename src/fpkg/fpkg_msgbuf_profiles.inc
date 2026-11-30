/* Firmware-specific worker and stock-data selections. */
DECLARE_FPKG_MSGBUF_BLOB(1160);
DECLARE_FPKG_MSGBUF_BLOB(1200);
DECLARE_FPKG_MSGBUF_BLOB(1200_devkit);
DECLARE_FPKG_MSGBUF_BLOB(1300);
DECLARE_FPKG_MSGBUF_BLOB(1360_devkit);
#undef DECLARE_FPKG_MSGBUF_BLOB

static const struct msgbuf_firmware g_msgbuf_profiles[] = {
    FPKG_MSGBUF_PROFILE(1160, 1160, 0x11600000U, 0x880111a8ULL),
    FPKG_MSGBUF_PROFILE(1200, 1200, 0x12000000U, 0x88011860ULL),
    {
        .stub_pa = 0x88011860ULL,
        .blob_start = fpkg_msgbuf_blob_1200_start,
        .blob_end = fpkg_msgbuf_blob_1200_end,
        .stock = fpkg_msgbuf_stock_1200_testkit,
        .firmware = 0x12000000U,
        .target = FPKG_TARGET_TESTKIT,
    },
    {
        .stub_pa = 0x88011c28ULL,
        .blob_start = fpkg_msgbuf_blob_1200_devkit_start,
        .blob_end = fpkg_msgbuf_blob_1200_devkit_end,
        .stock = fpkg_msgbuf_stock_1200_devkit,
        .firmware = 0x12000000U,
        .target = FPKG_TARGET_DEVKIT,
    },
    FPKG_MSGBUF_PROFILE(1202, 1200, 0x12020000U, 0x88011860ULL),
    FPKG_MSGBUF_PROFILE(1220, 1200, 0x12200000U, 0x88011860ULL),
    FPKG_MSGBUF_PROFILE(1240, 1200, 0x12400000U, 0x88011860ULL),
    FPKG_MSGBUF_PROFILE(1260, 1200, 0x12600000U, 0x88011860ULL),
    FPKG_MSGBUF_PROFILE(1270, 1200, 0x12700000U, 0x88011860ULL),
    FPKG_MSGBUF_PROFILE(1300, 1300, 0x13000000U, 0x88011860ULL),
    FPKG_MSGBUF_PROFILE(1320, 1300, 0x13200000U, 0x88011860ULL),
    FPKG_MSGBUF_PROFILE(1340, 1300, 0x13400000U, 0x88011860ULL),
    FPKG_MSGBUF_PROFILE(1342, 1300, 0x13420000U, 0x88011860ULL),
    FPKG_MSGBUF_PROFILE(1360, 1300, 0x13600000U, 0x88011860ULL),
    {
        .stub_pa = 0x88011c28ULL,
        .blob_start = fpkg_msgbuf_blob_1360_devkit_start,
        .blob_end = fpkg_msgbuf_blob_1360_devkit_end,
        .stock = fpkg_msgbuf_stock_1360_devkit,
        .firmware = 0x13600000U,
        .target = FPKG_TARGET_DEVKIT,
    },
    {
        .stub_pa = 0x88011860ULL,
        .blob_start = fpkg_msgbuf_blob_1300_start,
        .blob_end = fpkg_msgbuf_blob_1300_end,
        .stock = fpkg_msgbuf_stock_1360_testkit,
        .firmware = 0x13600000U,
        .target = FPKG_TARGET_TESTKIT,
    },
#if FPKG_ENABLE_FW_14_PLUS
    FPKG_MSGBUF_PROFILE(1400, 1300, 0x14000000U, 0x88011860ULL),
    FPKG_MSGBUF_PROFILE(1410, 1300, 0x14100000U, 0x88011860ULL),
#endif
};

#undef FPKG_MSGBUF_PROFILE
