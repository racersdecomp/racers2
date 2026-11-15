#ifndef DEBUG_H
#define DEBUG_H

// Error / debug message output (0x4ab280 - 0x4ab41f). Messages are appended to the file "DBUG".
// The strings "TempString too small in Fatal()" / "... in MyPrintf()" name FUN_004ab2a0 Fatal and
// FUN_004ab3b0 MyPrintf.

void FUN_004ab2a0(const char* p_format, ...);          // Fatal: log, message box, break

// Assertion macro of the game code, reconstructed from Dust Puffs.cpp (0x470740). The original
// passes __LINE__ and __FILE__ (its own path, "C:\Dev\Lego Racers 2\Game Code\...") to Fatal:
//   push msg; push __FILE__; push __LINE__; push fmt; call FUN_004ab2a0; add esp, 0x10
// Our paths differ from the original's, so call sites pass the original line and file
// explicitly through LR2_ASSERT_AT.
#define LR2_ASSERT_FORMAT "Line : %d\nFile : \"%s\"\nERROR : \"%s\"\n\n"
#define LR2_ASSERT_AT(p_line, p_file, p_cond, p_msg) \
	if (!(p_cond)) \
		FUN_004ab2a0(LR2_ASSERT_FORMAT, p_line, p_file, p_msg)
#define LR2_ASSERT(p_cond, p_msg) LR2_ASSERT_AT(__LINE__, __FILE__, p_cond, p_msg)

void FUN_004ab310(const char* p_message, int p_fatal); // append a line to "DBUG"
void FUN_004ab370();                                   // truncate "DBUG" once
void FUN_004ab3b0(const char* p_format, ...);          // MyPrintf: log and show

#endif // DEBUG_H
