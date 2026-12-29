#include "types.h"

#include "field/overlay_01_022053EC.h"

#include "follow_mon.h"
#include "map_events_internal.h"
#include "map_object.h"
#include "player_avatar.h"
#include "unk_0205FD20.h"
#include "unk_02062108.h"

typedef struct {
    u8 unk0;
    u8 unk1;
    u8 unk2;
    u8 unk3;
    s16 x;
    s16 z;
    u16 unk8;
    u16 unkA_0 : 1;
    u16 unkA_1 : 2;
    u16 unkA_3 : 13;
} UnkStruct_020658D4;

u32 LONG_CALL sub_02065D78(LocalMapObject *mapObject);
BOOL LONG_CALL sub_02065DF4(LocalMapObject *mapObject, UnkStruct_020658D4 *unkStruct);
u32 LONG_CALL sub_02066444(u32 movement);

BOOL LONG_CALL sub_02065DF4(LocalMapObject *mapObject, UnkStruct_020658D4 *unkStruct)
{
    u8 var0;

    void *playerAvatar = FieldSystem_GetPlayerAvatar(MapObject_GetFieldSystem(mapObject)); // PlayerAvatar
    u32 x = MapObject_GetCurrentX(mapObject); // MapObject_GetXCoord
    u32 z = MapObject_GetCurrentY(mapObject); // MapObject_GetZCoord
    u32 playerPreviousX = PlayerAvatar_GetPreviousXCoord(playerAvatar);
    u32 playerPreviousZ = PlayerAvatar_GetPreviousZCoord(playerAvatar);

    if (x != playerPreviousX || z != playerPreviousZ) {
        u32 movement = sub_02065D78(mapObject);
        /*
                u32 direction = GetDirectionBetweenPoints(x, z, playerPreviousX, playerPreviousZ);
        */
        u32 unkDirection = sub_02069EC0(mapObject);
        BOOL isJumpFar = Movement_IsJumpFar(movement);
        var0 = 1;
        u32 alteredMovement;
        /*
                if (unkDirection != DIR_NORTH) {
        */
        if (isJumpFar) {
            alteredMovement = GetAcceleratedMovementInDirection(unkDirection, GetWalkSlowMovementInDirection(unkDirection));
            unkStruct->unkA_1 = sub_02066444(alteredMovement);
            sub_02069E50(mapObject, alteredMovement);
            var0 = 2;
            unkStruct->unk2 = 0;
            unkStruct->unk3 = 0;
            sub_02069E28(mapObject, PlayerAvatar_GetFacingDirection(playerAvatar));
        } else if (!PlayerAvatar_CheckStep(playerAvatar)) {
            return FALSE;
        } else {
            alteredMovement = GetAcceleratedMovementInDirection(unkDirection, movement);
            unkStruct->unkA_1 = sub_02066444(alteredMovement);
            sub_02069E50(mapObject, alteredMovement);
            var0 = 2;
            unkStruct->unk2 = 0;
            unkStruct->unk3 = 0;
            sub_02069E28(mapObject, 0); // DIR_NORTH
        }
        /*
                } else if (isJumpFar) {
                    alteredMovement = GetWalkSlowMovementInDirection(direction);
                    sub_02069E28(mapObject, PlayerAvatar_GetFacingDirection(playerAvatar));
                } else {
                    alteredMovement = MovementCommand_TurnCommandTowardsDirection(direction, movement);
                }
        */

        MapObject_ForceSetHeldMovement(mapObject, alteredMovement);
        unkStruct->unk0 = var0;
        return TRUE;
    }

    return FALSE;
}
