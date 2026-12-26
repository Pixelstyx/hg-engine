#ifndef BG_WINDOW_H
#define BG_WINDOW_H

#include "types.h"

enum BgScreenSize {
    BG_SCREEN_SIZE_128x128 = 0,
    BG_SCREEN_SIZE_256x256,
    BG_SCREEN_SIZE_256x512,
    BG_SCREEN_SIZE_512x256,
    BG_SCREEN_SIZE_512x512,
    BG_SCREEN_SIZE_1024x1024,
};

enum BgColorMode {
    BG_COLOR_MODE_4BPP = 0,
    BG_COLOR_MODE_8BPP,
};

typedef struct BgTemplate {
    u32 x;
    u32 y;
    u32 bufferSize;
    u32 baseTile;
    u8 size;
    u8 colorMode;
    u8 screenBase;
    u8 charBase;
    u8 bgExtPltt;
    u8 priority;
    u8 areaOver;
    u8 dummy;
    u32 mosaic;
} BgTemplate;

#define TILEMAP_PALETTE_SHIFT(i) (i << 12)

enum GFPalLoadLocation {
    GF_PAL_LOCATION_MAIN_BG = 0,
    GF_PAL_LOCATION_MAIN_OBJ,
    GF_PAL_LOCATION_MAIN_BGEXT,
    GF_PAL_LOCATION_MAIN_OBJEXT,
    GF_PAL_LOCATION_SUB_BG,
    GF_PAL_LOCATION_SUB_OBJ,
    GF_PAL_LOCATION_SUB_BGEXT,
    GF_PAL_LOCATION_SUB_OBJEXT,
};

enum GFPalSlotOffset {
    GF_PAL_SLOT_0_OFFSET = 0x00,
    GF_PAL_SLOT_1_OFFSET = 0x20,
    GF_PAL_SLOT_2_OFFSET = 0x40,
    GF_PAL_SLOT_3_OFFSET = 0x60,
    GF_PAL_SLOT_4_OFFSET = 0x80,
    GF_PAL_SLOT_5_OFFSET = 0xA0,
    GF_PAL_SLOT_6_OFFSET = 0xC0,
    GF_PAL_SLOT_7_OFFSET = 0xE0,
    GF_PAL_SLOT_8_OFFSET = 0x100,
    GF_PAL_SLOT_9_OFFSET = 0x120,
    GF_PAL_SLOT_10_OFFSET = 0x140,
    GF_PAL_SLOT_11_OFFSET = 0x160,
    GF_PAL_SLOT_12_OFFSET = 0x180,
    GF_PAL_SLOT_13_OFFSET = 0x1A0,
    GF_PAL_SLOT_14_OFFSET = 0X1C0,
    GF_PAL_SLOT_15_OFFSET = 0X1E0
};

enum BgPosAdjustOp {
    // Text layers
    BG_POS_OP_SET_X = 0,
    BG_POS_OP_ADD_X,
    BG_POS_OP_SUB_X,
    BG_POS_OP_SET_Y,
    BG_POS_OP_ADD_Y,
    BG_POS_OP_SUB_Y,

    // Affine layers
    BG_POS_OP_SET_ROT = 0,
    BG_POS_OP_ADD_ROT,
    BG_POS_OP_SUB_ROT,
    BG_POS_OP_SET_XSCALE,
    BG_POS_OP_ADD_XSCALE,
    BG_POS_OP_SUB_XSCALE,
    BG_POS_OP_SET_YSCALE,
    BG_POS_OP_ADD_YSCALE,
    BG_POS_OP_SUB_YSCALE,
    BG_POS_OP_SET_CENTERX,
    BG_POS_OP_ADD_CENTERX,
    BG_POS_OP_SUB_CENTERX,
    BG_POS_OP_SET_CENTERY,
    BG_POS_OP_ADD_CENTERY,
    BG_POS_OP_SUB_CENTERY,
};

typedef struct GraphicsModes {
    int dispMode; // GXDispMode
    int bgMode; // GXBGMode
    int subMode; // GXBGMode
    int _2d3dMode; // GXBG0As
} GraphicsModes;

void LONG_CALL FreeBgTilemapBuffer(void *bgConfig, u8 bgId); // BgConfig
void *LONG_CALL GetBgTilemapBuffer(void *bgConfig, u8 bgId); // BgConfig
void LONG_CALL BgCommitTilemapBufferToVram(void *bgConfig, u8 bgId); // BgConfig
void LONG_CALL BgSetPosTextAndCommit(void *bgConfig, u8 bgId, enum BgPosAdjustOp op, int val); // BgConfig
void LONG_CALL DoScheduledBgGpuUpdates(void *bgConfig); // BgConfig

#endif // BG_WINDOW_H
