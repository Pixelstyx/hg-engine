#include "debug.h"
#include "types.h"

#include "mining/text_printer.h"

#include "constants/buttons.h"
#include "constants/file.h"

#include "graphics.h"
#include "heap.h"
#include "message.h"
#include "party_menu.h"
#include "player_data.h"
#include "save.h"
#include "sound.h"
#include "system.h"
#include "task.h"
#include "text.h"

enum EraseMessageBoxType {
    CLEAR_MESSAGE_BOX = 0,
    CLEAR_WINDOW,
    CLEAR_WINDOW_SCHEDULE,
};

static void MiningTextPrinter_EraseMessageBox(MiningTextPrinter *textPrinter, enum EraseMessageBoxType type);

MiningTextPrinter *MiningTextPrinter_New(int bankID, int heapID, void *bgConfig, int renderDelay, int stringSize)
{
#ifdef DEBUG_MINING
    debug_printf("MiningTextPrinter_New:\n");
#endif // DEBUG_MINING
    int size = stringSize;
    MiningTextPrinter *textPrinter = Heap_Alloc(heapID, sizeof(MiningTextPrinter));
#ifdef DEBUG_MINING
    debug_printf("[MiningTextPrinter_New] Allocation of text printer to mining heap successful.\n");
#endif // DEBUG_MINING
    memset(textPrinter, 0, sizeof(MiningTextPrinter)); // Originally MI_CpuClear8
#ifdef DEBUG_MINING
    debug_printf("[MiningTextPrinter_New] MiningTextPrinter memset successful.\n");
#endif // DEBUG_MINING

    if (size == 0) {
        size = 230;
    }

    textPrinter->mainString = String_New(size, heapID);
    textPrinter->formatString = String_New(size, heapID);
    textPrinter->template = MessageFormat_New(heapID);
    textPrinter->bankID = bankID;
    textPrinter->msgLoader = NewMsgDataFromNarc(MSGDATA_LOAD_LAZY, ARC_MSG_DATA, bankID, heapID);
#ifdef DEBUG_MINING
    debug_printf("[MiningTextPrinter_New] Mining message data loaded.\n");
#endif // DEBUG_MINING
    textPrinter->heapID = heapID;
    textPrinter->bgConfig = bgConfig;

    InitWindow(&textPrinter->window);
#ifdef DEBUG_MINING
    debug_printf("[MiningTextPrinter_New] Text window initialized.\n");
#endif // DEBUG_MINING

    textPrinter->messageBoxActive = FALSE;
    textPrinter->formattingNeeded = FALSE;
    textPrinter->sysTask = NULL;
    textPrinter->renderDelay = renderDelay;
    textPrinter->windowBaseTile = MINING_TEXT_BASE_TILE_MESSAGE_WINDOW;
    textPrinter->messageBoxTile = BASE_TILE_SCROLLING_MESSAGE_BOX;

    return textPrinter;
}

void MiningTextPrinter_Free(MiningTextPrinter *textPrinter)
{
    String_Delete(textPrinter->mainString);
    String_Delete(textPrinter->formatString);
    MessageFormat_Delete(textPrinter->template);
    DestroyMsgData(textPrinter->msgLoader);
    sys_FreeMemoryEz(textPrinter);
}

void MiningTextPrinter_SetBackground(MiningTextPrinter *textPrinter, void *bgConfig, u16 messageBoxTile, u16 windowBaseTile)
{
    textPrinter->bgConfig = bgConfig;
    textPrinter->messageBoxTile = messageBoxTile;
    textPrinter->windowBaseTile = windowBaseTile;
}

static void MiningTextPrinter_EraseMessageBoxOnAPressTask(UNUSED SysTask *sysTask, void *data)
{
    MiningTextPrinter *textPrinter = data;

    if (textPrinter->printerID < MAX_TEXT_PRINTERS) {
        if (TextPrinterCheckActive(textPrinter->printerID)) {
            return;
        }
    }

    if (gSystem.newKeys & PAD_BUTTON_A) {
        MiningTextPrinter_EraseMessageBoxWindow(textPrinter);
    }
}

static String *MiningTextPrinter_GetString(MiningTextPrinter *textPrinter)
{
    String *string = textPrinter->mainString;

    if (textPrinter->formattingNeeded) {
        StringExpandPlaceholders(textPrinter->template, textPrinter->formatString, textPrinter->mainString);
        string = textPrinter->formatString;
        textPrinter->formattingNeeded = FALSE;
    }

    return string;
}

static int MiningTextPrinter_AddPrinter(MiningTextPrinter *textPrinter, BOOL sysTaskManaged, MiningTextPrinterCallback callback, int callbackParam)
{
    MiningTextPrinter_EraseMessageBox(textPrinter, CLEAR_MESSAGE_BOX);
    MiningTextPrinter_RemovePrinter(textPrinter);

    if (!WindowIsInUse(&textPrinter->window)) {
        AddWindowParameterized(textPrinter->bgConfig, &textPrinter->window, BG_LAYER_MAIN_3, 2, 19, 27, 4, 12, textPrinter->windowBaseTile);
    }

    FillWindowPixelBuffer(&textPrinter->window, 15);
    BmpTalkWinWrite(&textPrinter->window, TRUE, textPrinter->messageBoxTile, 10);

    if (sysTaskManaged) {
        textPrinter->sysTask = CreateSysTask(MiningTextPrinter_EraseMessageBoxOnAPressTask, textPrinter, 100);
    }

    textPrinter->messageBoxActive = TRUE;

    String *string = MiningTextPrinter_GetString(textPrinter);

    textPrinter->printerID = AddTextPrinterParameterized(&textPrinter->window, 1, string, 0, 0, textPrinter->renderDelay, NULL); // FONT_MESSAGE
    textPrinter->callback = callback;
    textPrinter->callbackParam = callbackParam;

    return textPrinter->printerID;
}

int MiningTextPrinter_PrintText(MiningTextPrinter *textPrinter, int entryID, BOOL sysTaskManaged, MiningTextPrinterCallback callback)
{
#ifdef DEBUG_MINING
    debug_printf("MiningTextPrinter_PrintText:\n");
#endif // DEBUG_MINING
    ReadMsgDataIntoString(textPrinter->msgLoader, entryID, textPrinter->mainString);
    int printerID = MiningTextPrinter_AddPrinter(textPrinter, sysTaskManaged, callback, 0);
#ifdef DEBUG_MINING
    debug_printf("[MiningTextPrinter_PrintText] Text printed.\n");
#endif // DEBUG_MINING
    return printerID;
}

int MiningTextPrinter_PrintTextInstant(MiningTextPrinter *textPrinter, int entryID, BOOL sysTaskManaged, MiningTextPrinterCallback callback)
{
    int renderDelayBackup = textPrinter->renderDelay;
    textPrinter->renderDelay = TEXT_SPEED_INSTANT;

    int printerID = MiningTextPrinter_PrintText(textPrinter, entryID, sysTaskManaged, callback);
    textPrinter->printerID = MAX_TEXT_PRINTERS;
    textPrinter->renderDelay = renderDelayBackup;

    return printerID;
}

static void MiningTextPrinter_EraseMessageBox(MiningTextPrinter *textPrinter, enum EraseMessageBoxType type)
{
    if (textPrinter->messageBoxActive) {
        textPrinter->messageBoxActive = FALSE;

        if (textPrinter->printerID < MAX_TEXT_PRINTERS && TextPrinterCheckActive(textPrinter->printerID)) {
            RemoveTextPrinter(textPrinter->printerID);
        }

        switch (type) {
        case CLEAR_MESSAGE_BOX:
            ClearFrameAndWindow2(&textPrinter->window, TRUE);
            break;
        case CLEAR_WINDOW:
            ClearFrameAndWindow2(&textPrinter->window, TRUE);
            ClearWindowTilemapAndCopyToVram(&textPrinter->window);
            RemoveWindow(&textPrinter->window);
            break;
        case CLEAR_WINDOW_SCHEDULE:
            ClearFrameAndWindow2(&textPrinter->window, TRUE);
            ClearWindowTilemapAndScheduleTransfer(&textPrinter->window);
            RemoveWindow(&textPrinter->window);
            break;
        }

        textPrinter->printerID = MAX_TEXT_PRINTERS;

        if (textPrinter->sysTask != NULL) {
            DestroySysTask(textPrinter->sysTask);
            textPrinter->sysTask = NULL;
        }

        if (textPrinter->callback) {
            textPrinter->callback(textPrinter->callbackParam);
        }
    }
}

void MiningTextPrinter_EraseMessageBoxWindow(MiningTextPrinter *textPrinter)
{
    MiningTextPrinter_EraseMessageBox(textPrinter, CLEAR_WINDOW_SCHEDULE);
}

void MiningTextPrinter_SetUndergroundItemNameWithArticle(MiningTextPrinter *textPrinter, int item)
{
    // StringTemplate_SetUndergroundItemNameWithArticle
    MsgData *msgData = NewMsgDataFromNarc(MSGDATA_LOAD_LAZY, ARC_MSG_DATA, MSG_DATA_MINING_ITEM_NAME_ARTICLE, textPrinter->template->heapId);
    if (msgData) {
        ReadMsgDataIntoString(msgData, item, textPrinter->template->buffer);
        SetStringAsPlaceholder(textPrinter->template, 2, textPrinter->template->buffer, NULL);
        DestroyMsgData(msgData);
    }

    textPrinter->formattingNeeded = TRUE;
}

void MiningTextPrinter_SetSingleDigitNumber(MiningTextPrinter *textPrinter, int index, int num)
{
    BufferIntegerAsString(textPrinter->template, index, num, 1, 0, 1);
    textPrinter->formattingNeeded = TRUE;
}

void MiningTextPrinter_SetTwoDigitNumberWithIndex(MiningTextPrinter *textPrinter, int index, int num)
{
    BufferIntegerAsString(textPrinter->template, index, num, 2, 0, 1); // PRINTING_MODE_LEFT_ALIGN, CHARSET_MODE_EN
    textPrinter->formattingNeeded = TRUE;
}

void MiningTextPrinter_SetNumber(MiningTextPrinter *textPrinter, int num)
{
    BufferIntegerAsString(textPrinter->template, 6, num, 6, 0, 1); // PRINTING_MODE_LEFT_ALIGN, CHARSET_MODE_EN
    textPrinter->formattingNeeded = TRUE;
}

void MiningTextPrinter_CapitalizeArgAtIndex(MiningTextPrinter *textPrinter, int index)
{
    MessageFormat_UpperFirstChar(textPrinter->template, index);
}

void MiningTextPrinter_RemovePrinter(MiningTextPrinter *textPrinter)
{
    if (textPrinter->printerID < MAX_TEXT_PRINTERS) {
        if (TextPrinterCheckActive(textPrinter->printerID)) {
            RemoveTextPrinter(textPrinter->printerID);
            textPrinter->printerID = MAX_TEXT_PRINTERS;
        }
    }
}
