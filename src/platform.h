#ifndef PLATFORM_H
#define PLATFORM_H

// Platform helpers (0x4e7ac0 - 0x4e7baf): FPU control, message box, break, aligned allocation.

void FUN_004e7b10();                                            // FPU: init, 24-bit precision
void FUN_004e7b30();                                            // save FPU control word
void FUN_004e7b40();                                            // restore FPU control word
void FUN_004e7b50(const char* p_message);                       // "Error" message box
void FUN_004e7b80();                                            // int 3
void* FUN_004e7b90(unsigned int p_size, unsigned int p_align); // GlobalAlloc, aligned

extern unsigned short g_fpuControlWord;
extern int g_messageBoxOk;

#endif // PLATFORM_H
