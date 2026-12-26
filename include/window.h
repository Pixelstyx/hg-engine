#ifndef WINDOW_H
#define WINDOW_H

#include "types.h"

#include "message.h"

#define YES_NO_MENU_TILE_W     6
#define YES_NO_MENU_TILE_H     4
#define YES_NO_MENU_TILE_COUNT (YES_NO_MENU_TILE_W * YES_NO_MENU_TILE_H)

typedef struct Window {
    void * /* BgConfig **/ bgConfig;
    u8 bgId;
    u8 tilemapLeft;
    u8 tilemapTop;
    u8 width;
    u8 height;
    u8 paletteNum;
    u16 baseTile : 15;
    u16 colorMode : 1;
    void *pixelBuffer;
} Window; // size 0x10

typedef struct WindowTemplate {
    u8 bgId;
    u8 left;
    u8 top;
    u8 width;
    u8 height;
    u8 palette;
    u16 baseTile;
} WindowTemplate;

void LONG_CALL TalkWinGraphicSet(void *ini, u8 frmnum, u16 cgx, u8 pal, u8 win_num, u32 heap);
u8 LONG_CALL GF_BGL_BmpWinGet_Frame(Window *win);
u8 LONG_CALL CONFIG_GetWindowType(const void *cfg);
void LONG_CALL FieldTalkWinClear(Window *win);
void LONG_CALL BmpTalkWinWrite(Window *win, u8 trans_sw, u16 win_cgx, u8 pal);
void LONG_CALL MSG_PrintInit(void);
void LONG_CALL SystemFontPaletteLoad(u32 type, u32 offs, u32 heap);
void LONG_CALL FillWindowPixelBuffer(void *, u8);
void LONG_CALL CopyWindowToVram(void *);
void LONG_CALL DrawFrameAndWindow2(void *window, BOOL dont_copy_to_vram, u16 baseTile, u8 palette_num);
void LONG_CALL AddWindowParameterized(void *bgConfig, void *window, u8 bgId, u8 x, u8 y, u8 width, u8 height, u8 paletteNum, u16 baseTile);
void LONG_CALL ConvertNumToString(void *, u32 msg_id, u32 num, u8 keta, u8 type);
void LONG_CALL StringPut(void *wk, void *win, u32 col, u32 mode);
void LONG_CALL LoadRectToBgTilemapRect(void *bgConfig, u8 bgId, const void *buffer, u8 destX, u8 destY, u8 width, u8 height);
void LONG_CALL FillBgTilemapRect(void *bgConfig, u8 bgId, u16 fillValue, u8 x, u8 y, u8 width, u8 height, u8 mode);
u32 LONG_CALL FontID_String_GetCenterAlignmentX(u8 fontId, String *string, u32 letterSpacing, u32 windowWidth);
u8 LONG_CALL GetWindowWidth(Window *window);
void LONG_CALL ScheduleWindowCopyToVram(Window *window);
void LONG_CALL SetBgPriority(u8 bgId, u16 priority);

void LONG_CALL InitWindow(Window *window);
BOOL LONG_CALL WindowIsInUse(const Window *window);
void LONG_CALL AddWindowParameterized(void *bgConfig, void *window, u8 bgId, u8 x, u8 y, u8 width, u8 height, u8 paletteNum, u16 baseTile);

void LONG_CALL Window_DrawMessageBoxWithScrollCursor(Window *window, BOOL skipTransfer, u16 tile, u8 palette);
void LONG_CALL ClearWindowTilemapAndCopyToVram(Window *window);
void LONG_CALL ClearWindowTilemapAndScheduleTransfer(Window *window);

#endif
