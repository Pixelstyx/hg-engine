#ifndef BRIGHTNESS_H
#define BRIGHTNESS_H

#include "nitro.h"

void LONG_CALL StartBrightnessTransition(u16 stepCount, s16 targetBrightness, s16 startBrightness, GXBlendPlaneMask surfaceMask, u32 screenMask);

#endif // BRIGHTNESS_H
