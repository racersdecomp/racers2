#ifndef TEXTPARSE_H
#define TEXTPARSE_H

// Text configuration file helpers (0x45dcb0 - 0x45dfd0), see textparse.cpp.
int IsValidAscii(char p_c);
int IsWhiteSpace(char p_c);
void PrependString(char* p_dst, char* p_src); // p_dst = p_src + p_dst. UNSURE-NAME
void PreCatString(char* p_dst, char* p_src);

// What cAsciiParser::LineChecker found on the line it skipped (UNSURE-NAME: no PS2 enum).
enum eLineKind {
	tLineKindWord = 0,
	tLineKindBlank = 1,
	tLineKindComment = 2,
	tLineKindEnd = 3
};

// PS2 cAsciiParser: a class of static helpers on PS2.
class cAsciiParser {
public:
	static void GetNextString(char*& p_pos, char* p_end, char* p_out, int p_keepBlanks, int p_trim, int p_comments); // 0x45de20 (PS2 cAsciiParser::GetNextString)
	static unsigned int LineChecker(char*& p_pos, char* p_end); // 0x45dcb0 (PS2 cAsciiParser::LineChecker)
	void PostCatString(char* p_dest, char* p_src); // PS2 (no PC pair: dropped or inlined on PC) (hdr28)
};


#endif // TEXTPARSE_H
