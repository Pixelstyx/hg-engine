#ifndef SPRITE_RESOURCE_MANAGER_H
#define SPRITE_RESOURCE_MANAGER_H

enum SpriteResourceType {
    SPRITE_RESOURCE_CHAR = 0,
    SPRITE_RESOURCE_PLTT,
    SPRITE_RESOURCE_CELL,
    SPRITE_RESOURCE_ANIM,
    SPRITE_RESOURCE_MULTI_CELL,
    SPRITE_RESOURCE_MULTI_ANIM,
    SPRITE_RESOURCE_MAX,
};

#define MAX_SPRITE_RESOURCE_GEN4 (SPRITE_RESOURCE_ANIM + 1)

void *LONG_CALL Create2DGfxResObjMan(int num, int type, int heapID); // returns GF_2DGfxResMan
void LONG_CALL Destroy2DGfxResObjMan(void *mgr); // GF_2DGfxResMan
void *LONG_CALL AddPlttResObjFromNarc(void *mgr, int narcID, int fileId, BOOL compressed, int id, int vram, int pltt_num, int heapID); // GF_2DGfxResMan, returns SpriteResource
void *LONG_CALL AddCharResObjFromOpenNarc(void *mgr, void *narc, int fileId, BOOL compressed, int id, int vram, int heapID); // GF_2DGfxResMan, NARC, returns SpriteResource
void *LONG_CALL AddPlttResObjFromOpenNarc(void *mgr, void *narc, int fileId, BOOL compressed, int id, int vram, int pltt_num, int heapID); // GF_2DGfxResMan, NARC, returns SpriteResource
void *LONG_CALL AddCellOrAnimResObjFromOpenNarc(void *resMan, void *narc, int fileId, BOOL compressed, int id, int type, int heapID); // GF_2DGfxResMan, NARC, returns SpriteResource

#endif // SPRITE_RESOURCE_MANAGER_H
