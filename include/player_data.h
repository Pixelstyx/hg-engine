#ifndef PLAYER_DATA_H
#define PLAYER_DATA_H

#include "save.h"

void *LONG_CALL Save_PlayerData_GetOptionsAddr(SaveData *saveData); // returns struct Options
u32 LONG_CALL PlayerProfile_GetTrainerID(void *profile); // PlayerProfile
u32 LONG_CALL PlayerProfile_AddMoney(void *profile, u32 amount); // PlayerProfile

#endif // PLAYER_DATA_H
