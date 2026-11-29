#ifndef TEXTPARSE_H
#define TEXTPARSE_H

// Text configuration file helpers (0x45dcb0 - 0x45dfd0), see textparse.cpp.
unsigned int FUN_0045dcb0(char*& p_pos, char* p_end);
int FUN_0045dda0(char p_c);
int FUN_0045de00(char p_c);
void FUN_0045de20(char*& p_pos, char* p_end, char* p_out, int p_keepBlanks, int p_trim, int p_comments);
void FUN_0045df40(char* p_dst, char* p_src);
void FUN_0045dfd0(char* p_dst, char* p_src);

#endif // TEXTPARSE_H
