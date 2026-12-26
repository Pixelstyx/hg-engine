#ifndef GX_LAYERS_H
#define GX_LAYERS_H

#include "nitro.h"

typedef struct GXBanks {
    int unk_00; // GXVRamBG
    int unk_04; // GXVRamBGExtPltt
    int unk_08; // GXVRamSubBG
    int unk_0C; // GXVRamSubBGExtPltt
    int unk_10; // GXVRamOBJ
    int unk_14; // GXVRamOBJExtPltt
    int unk_18; // GXVRamSubOBJ
    int unk_1C; // GXVRamSubOBJExtPltt
    int unk_20; // GXVRamTex
    int unk_24; // GXVRamTexPltt
} GXBanks;

#endif // GX_LAYERS_H
