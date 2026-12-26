#ifndef TEXT_H
#define TEXT_H

#define TEXT_SPEED_INSTANT    0 // Transfers to VRAM
#define TEXT_SPEED_NOTRANSFER 0xFF // Defers VRAM transfer

#define MAX_TEXT_PRINTERS 8

u8 LONG_CALL TextPrinterCheckActive(u8 printerID);
void LONG_CALL RemoveTextPrinter(u8 printerID);

#endif // TEXT_H
