#ifndef HEAP_H
#define HEAP_H

#include "types.h"

void *LONG_CALL Heap_Alloc(int heapID, u32 size);
BOOL LONG_CALL Heap_Create(int parent, int child, u32 size);
void LONG_CALL Heap_Free(void *ptr);
void LONG_CALL Heap_FreeExplicit(int heapID, void *ptr);
void LONG_CALL Heap_Destroy(int heapID);

#endif // HEAP_H
