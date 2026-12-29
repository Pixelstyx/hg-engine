#ifndef FOLLOW_MON_H
#define FOLLOW_MON_H

#include "types.h"

#include "map_events_internal.h"

void LONG_CALL sub_02069E28(LocalMapObject *mapObject, u8 facingDirection);
void LONG_CALL sub_02069E50(LocalMapObject *mapObject, u8 movement);
u8 LONG_CALL sub_02069EC0(LocalMapObject *mapObject);

#endif // FOLLOW_MON_H
