#include "../include/config.h"
#include "../include/constants/file.h"
#include "../include/heap.h"
#include "../include/mining/mining.h"
#include "../include/overlay.h"
#include "../include/repel.h"
#include "../include/roamer.h"
#include "../include/script.h"
#include "../include/types.h"

#define SCRIPT_NEW_CMD_REPEL_USE 0

#define NUM_NEW_SCRIPT_CMDS (SCRIPT_NEW_CMD_REPEL_USE + 1)

#define SCRIPT_NEW_CMD_START_MINING NUM_NEW_SCRIPT_CMDS

#define SCRIPT_NEW_CMD_MAX 256

BOOL Script_RunNewCmd(SCRIPTCONTEXT *ctx)
{
    u8 sw = ScriptReadByte(ctx);
    u16 UNUSED arg0 = ScriptReadHalfword(ctx);

    switch (sw) {
    case SCRIPT_NEW_CMD_REPEL_USE:;
#ifdef IMPLEMENT_REUSABLE_REPELS
        u16 most_recent_repel = Repel_GetMostRecent();
        SetScriptVar(arg0, most_recent_repel);
        Repel_Use(most_recent_repel, HEAPID_MAIN_HEAP);
#endif
        break;
    case SCRIPT_NEW_CMD_START_MINING:;
        debug_printf("In SCRIPT_NEW_CMD_START_MINING\n");
        void (*internalFunc)(void);
        // These two lines could be moved to map load.
        HandleLoadOverlay(OVERLAY_MINING, 2); // OVERLAY_LOAD_ASYNC
        debug_printf("Mining overlay loaded! Going in...\n");
        internalFunc = (void (*)(void))(0x0221BA00 | 1);
        internalFunc();
        break;
    default:
        break;
    }

    return FALSE;
}

#ifdef EXPAND_ROAMERS
BOOL LONG_CALL ScrCmd_CreateRoamer(SCRIPTCONTEXT *ctx)
{
    u8 roamerNo = ScriptReadByte(ctx);
    Save_CreateRoamerByID(ctx->fsys->savedata, roamerNo);
    return FALSE;
}
#endif // EXPAND_ROAMERS
