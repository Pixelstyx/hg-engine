#ifndef RENDER_OAM_H
#define RENDER_OAM_H

void OamManager_Create(int, int, int, int, int, int, int, int, int HeapID);
void OamManager_Free(void);
void OamManager_ApplyAndResetBuffers(void);

#endif // RENDER_OAM_H
