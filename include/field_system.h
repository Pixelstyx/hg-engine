#ifndef FIELD_SYSTEM_H
#define FIELD_SYSTEM_H

#include "save.h"
#include "task.h"

BOOL LONG_CALL FieldSystem_HasParentProcess(FieldSystem *fieldSystem);
void LONG_CALL FieldSystem_FlagNotRunningFieldMap(FieldSystem *fieldSystem);
void LONG_CALL FieldSystem_PauseProcessing(void);
void LONG_CALL FieldSystem_ResumeProcessing(void);
SaveData *LONG_CALL FieldSystem_GetSaveData(FieldSystem *fieldSystem);
void LONG_CALL FieldSystem_LoadFieldOverlay(FieldSystem *fieldSystem);

#endif // FIELD_SYSTEM_H
