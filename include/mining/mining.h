#ifndef POKEHEARTGOLD_MINING_H
#define POKEHEARTGOLD_MINING_H

#include "types.h"

#include "pokemon.h"

void __attribute__((section(".init"))) Mining_Init(void);

// These aren't actually used outside the file they're in, but would be if not for linker shenanigans.
void MiningEnv_Init(void *dest, FieldSystem *fieldSystem);
int MiningEnv_Size(void);
void Mining_ProcessMiningSpotInteract(void);
void MiningEnv_Free(void);

#endif // POKEHEARTGOLD_MINING_H
