#ifndef SPRITE_TRANSFER_H
#define SPRITE_TRANSFER_H

BOOL LONG_CALL SpriteTransfer_CreateCharTransferTask(void *charResObj); // SpriteResource
BOOL LONG_CALL SpriteTransfer_CreatePlttTransferTask(void *plttResObj); // SpriteResource
void LONG_CALL SpriteTransfer_DeleteCharTransferTask(void *charResObj); // SpriteResource
void LONG_CALL SpriteTransfer_DeletePlttTransferTask(void *plttResObj); // SpriteResource

#endif // SPRITE_TRANSFER_H
