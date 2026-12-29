#ifndef UNK_02062108_H
#define UNK_02062108_H

#include "types.h"

#include "map_events_internal.h"

BOOL LONG_CALL Movement_IsJumpFar(u32 movement);
u32 LONG_CALL GetWalkSlowMovementInDirection(u32 direction);
void LONG_CALL MapObject_ForceSetHeldMovement(LocalMapObject *object, u32 movement);

#endif // UNK_02062108_H
