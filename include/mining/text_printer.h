#ifndef POKEHEARTGOLD_MINING_TEXT_PRINTER_H
#define POKEHEARTGOLD_MINING_TEXT_PRINTER_H

#include "types.h"

#include "message.h"
#include "task.h"
#include "window.h"

typedef void (*MiningTextPrinterCallback)(int);

typedef struct MiningTextPrinter {
    String *mainString;
    String *formatString;
    Window window;
    void *bgConfig;
    MiningTextPrinterCallback callback;
    SysTask *sysTask;
    void *msgLoader; // MessageLoader
    MessageFormat *template;
    int bankID;
    int printerID;
    int heapID; // enum HeapID
    int renderDelay;
    int callbackParam;
    u16 windowBaseTile;
    u16 messageBoxTile;
    BOOL messageBoxActive : 1;
    BOOL formattingNeeded : 1;
} MiningTextPrinter;

// TODO: Move to render_window.h
#define MESSAGE_BOX_TILE_W     6
#define MESSAGE_BOX_TILE_H     3
#define MESSAGE_BOX_TILE_COUNT (MESSAGE_BOX_TILE_W * MESSAGE_BOX_TILE_H)

#define MESSAGE_WINDOW_TILE_W     27
#define MESSAGE_WINDOW_TILE_H     4
#define MESSAGE_WINDOW_TILE_COUNT (MESSAGE_WINDOW_TILE_W * MESSAGE_WINDOW_TILE_H)

#define SCROLLING_CURSOR_FRAME_TILE_W     2
#define SCROLLING_CURSOR_FRAME_TILE_H     2
#define SCROLLING_CURSOR_FRAME_TILE_COUNT (SCROLLING_CURSOR_FRAME_TILE_W * SCROLLING_CURSOR_FRAME_TILE_H)
#define SCROLLING_CURSOR_FRAME_COUNT      3
#define SCROLLING_CURSOR_TILE_COUNT       (SCROLLING_CURSOR_FRAME_TILE_COUNT * SCROLLING_CURSOR_FRAME_COUNT)
#define SCROLLING_MESSAGE_BOX_TILE_COUNT  (MESSAGE_BOX_TILE_COUNT + SCROLLING_CURSOR_TILE_COUNT)

// TODO: Move to constants/field_base_tiles.h
#define BASE_TILE_SCROLLING_MESSAGE_BOX (1024 - SCROLLING_MESSAGE_BOX_TILE_COUNT)

#define MINING_TEXT_BASE_TILE_MESSAGE_WINDOW (BASE_TILE_SCROLLING_MESSAGE_BOX - 73 - MESSAGE_WINDOW_TILE_COUNT)

#define TEXT_BANK_MINING 854

MiningTextPrinter *MiningTextPrinter_New(int bankID, int heapID, void *bgConfig, int renderDelay, int stringSize);
void MiningTextPrinter_Free(MiningTextPrinter *textPrinter);
void MiningTextPrinter_SetBackground(MiningTextPrinter *textPrinter, void *bgConfig, u16 messageBoxBaseTile, u16 windowBaseTile);
int MiningTextPrinter_PrintText(MiningTextPrinter *textPrinter, int entryID, BOOL sysTaskManaged, MiningTextPrinterCallback callback);
int MiningTextPrinter_PrintTextInstant(MiningTextPrinter *textPrinter, int entryID, BOOL sysTaskManaged, MiningTextPrinterCallback callback);
void MiningTextPrinter_EraseMessageBoxWindow(MiningTextPrinter *textPrinter);
void MiningTextPrinter_SetUndergroundItemNameWithArticle(MiningTextPrinter *textPrinter, int item);
void MiningTextPrinter_SetSingleDigitNumber(MiningTextPrinter *textPrinter, int index, int num);
void MiningTextPrinter_SetTwoDigitNumberWithIndex(MiningTextPrinter *textPrinter, int index, int num);
void MiningTextPrinter_SetNumber(MiningTextPrinter *textPrinter, int num);
void MiningTextPrinter_CapitalizeArgAtIndex(MiningTextPrinter *textPrinter, int index);
void MiningTextPrinter_RemovePrinter(MiningTextPrinter *textPrinter);

#endif // POKEHEARTGOLD_MINING_TEXT_PRINTER_H
