#ifndef GRAPHICS_H
#define GRAPHICS_H

#include "bg_window.h"
#include "pokepic.h" // Only for NNSG2dPaletteData, which should not be in there.

typedef enum BgLayer {
    BG_LAYER_MAIN_0 = 0,
    BG_LAYER_MAIN_1,
    BG_LAYER_MAIN_2,
    BG_LAYER_MAIN_3,
    BG_LAYER_SUB_0,
    BG_LAYER_SUB_1,
    BG_LAYER_SUB_2,
    BG_LAYER_SUB_3,

    BG_LAYER_MAX,
} BgLayer;

u32 LONG_CALL GfGfxLoader_LoadCharDataFromOpenNarc(void *narc, s32 memberNo, void *bgConfig, BgLayer layer, u32 tileStart, u32 szByte, BOOL isCompressed, int heapID); // NARC, BgConfig
void LONG_CALL GfGfxLoader_LoadScrnDataFromOpenNarc(void *narc, s32 memberNo, void *bgConfig, BgLayer layer, u32 tileStart, u32 szByte, BOOL isCompressed, int heapID); // NARC, BgConfig
void LONG_CALL GfGfxLoader_GXLoadPalFromOpenNarc(void *narc, s32 memberNo, enum GFPalLoadLocation location, enum GFPalSlotOffset palSlotOffset, u32 szByte, int heapID);
void *LONG_CALL GfGfxLoader_GetPlttDataFromOpenNarc(void *narc, s32 memberNo, NNSG2dPaletteData **ppPlttData, int heapID);
void LONG_CALL GfGfx_EngineATogglePlanes(u8 planeMask, u8 enable);
void LONG_CALL GfGfx_EngineBTogglePlanes(u8 planeMask, u8 enable);

// SDK Funcs
void LONG_CALL NNS_G2dInitOamManagerModule();
void GX_LoadBGPltt(const void *pSrc, u32 offset, u32 szByte);

#endif // GRAPHICS_H
