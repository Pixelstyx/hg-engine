#ifndef OBJ_CHAR_TRANSFER_H
#define OBJ_CHAR_TRANSFER_H

typedef struct ObjCharTransferTemplate {
    int maxTasks;
    int sizeMain;
    int sizeSub;
    int heapID;
} ObjCharTransferTemplate;

void LONG_CALL ObjCharTransfer_InitEx(ObjCharTransferTemplate *template, GXOBJVRamModeChar modeMain, GXOBJVRamModeChar modeSub);
void LONG_CALL ObjCharTransfer_Destroy(void);
void LONG_CALL ObjCharTransfer_ClearBuffers(void);

#endif // OBJ_CHAR_TRANSFER_H
