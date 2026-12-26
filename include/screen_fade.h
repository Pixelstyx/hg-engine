#ifndef SCREEN_FADE_H
#define SCREEN_FADE_H

enum FadeMode {
    FADE_BOTH_SCREENS = 0,
    FADE_MAIN_THEN_SUB,
    FADE_SUB_THEN_MAIN,
    FADE_MAIN_ONLY,
    FADE_SUB_ONLY,
};

enum FadeType {
    FADE_TYPE_BRIGHTNESS_OUT = 0,
    FADE_TYPE_BRIGHTNESS_IN,
    FADE_TYPE_DOWNWARD_OUT,
    FADE_TYPE_DOWNWARD_IN,
    FADE_TYPE_UPWARD_OUT,
    FADE_TYPE_UNK_5, // Used in intro movie scene 5.
    FADE_TYPE_UNK_6,
    FADE_TYPE_UNK_7,
    FADE_TYPE_CIRCLE_OUT = 16,
    FADE_TYPE_CIRCLE_IN,
    FADE_TYPE_CAMERA_SHUTTER_CLOSE, // Used for camera shutter out.
    FADE_TYPE_CAMERA_SHUTTER_OPEN, // Used for camera shutter in.
    FADE_TYPE_UNK_20 = 20, // Used in Voltorb Flip.
    FADE_TYPE_UNK_21,
    FADE_TYPE_UNK_43 = 43,
};

void LONG_CALL BeginNormalPaletteFade(enum FadeMode fadeMode, enum FadeType typeMain, enum FadeType typeSub, u16 color, int steps, int framesPerStep, int heapID);
BOOL LONG_CALL IsPaletteFadeFinished(void);
void LONG_CALL ResetVisibleHardwareWindows(int screen); // PMLCDTarget
void LONG_CALL SetMasterBrightnessNeutral(int screen); // PMLCDTarget

#endif // SCREEN_FADE_H
