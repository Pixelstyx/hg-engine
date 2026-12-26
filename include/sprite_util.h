#ifndef SPRITE_UTIL_H
#define SPRITE_UTIL_H

#include "types.h"

// In lieu of the SDK, we can cheat the size of this struct since we don't need to alter any of it directly.
typedef struct G2dRenderer {
    u8 fakeSize[0x128];
    // NNSG2dRendererInstance rendererInstance;
    // NNSG2dRenderSurface renderSurface[2]; // main, sub
} G2dRenderer;

void LONG_CALL CreateSpriteResourcesHeader(void *hdr, int charId, int plttId, int cellId, int cellAnmId, int multiCellId, int multiCellAnmId, int transfer, int priority, void *charMan, void *plttMan, void *cellMan, void *cellAnmMan, void *multiCellMan, void *multiCellAnmMan); // GF_2DGfxResMan, returns SpriteResourcesHeader
void *LONG_CALL G2dRenderer_Init(int numSprites, G2dRenderer *renderer, int heapID); // returns SpriteList
void LONG_CALL G2dRenderer_SetSubSurfaceCoords(G2dRenderer *renderer, fx32 x, fx32 y);

#endif // SPRITE_UTIL_H
