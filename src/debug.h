#ifndef DEBUG_H
#define DEBUG_H

// Error / debug message output (0x4ab280 - 0x4ab41f). Messages are appended to the file "DBUG".
// The strings "TempString too small in Fatal()" / "... in MyPrintf()" name FUN_004ab2a0 Fatal and
// FUN_004ab3b0 MyPrintf.

void FUN_004ab2a0(const char* p_format, ...);          // Fatal: log, message box, break
void FUN_004ab310(const char* p_message, int p_fatal); // append a line to "DBUG"
void FUN_004ab370();                                   // truncate "DBUG" once
void FUN_004ab3b0(const char* p_format, ...);          // MyPrintf: log and show

#endif // DEBUG_H
