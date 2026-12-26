#ifndef LIST_MENU_2D_H
#define LIST_MENU_2D_H

#include "window.h"

void *LONG_CALL Std_CreateYesNoMenu(void *bgConfig, const WindowTemplate *windowTemplate, u16 tileNum, u8 paletteNum, int heapID);
int LONG_CALL Handle2dMenuInput_DeleteOnFinish(void *menu, int heapID); // struct ListMenu2D
void LONG_CALL Clear2dMenuWindowAndDelete(void *menu, int heapID); // struct ListMenu2D

#endif // LIST_MENU_2D_H
