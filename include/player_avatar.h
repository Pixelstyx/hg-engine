#ifndef PLAYER_AVATAR_H
#define PLAYER_AVATAR_H

#include "types.h"

void *LONG_CALL FieldSystem_GetPlayerAvatar(struct FieldSystem *fieldSystem);
u32 LONG_CALL PlayerAvatar_GetPreviousXCoord(void *avatar);
u32 LONG_CALL PlayerAvatar_GetPreviousZCoord(void *avatar);
u32 LONG_CALL PlayerAvatar_GetFacingDirection(void *avatar);
BOOL LONG_CALL PlayerAvatar_CheckStep(void *avatar);

#endif // PLAYER_AVATAR_H
