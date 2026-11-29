#include "speedconv.h"
#include "textparse.h"
#include "maths.h"

#include <string.h>

// Unit 0x45dc90 - 0x45e010: helpers for reading text configuration files. The unit starts with
// the 2 pi initialiser pair (0x45dc90/0x45dca0) from maths.h. Names are guesses from behaviour.

// Skips to the end of the current line; returns 2 for a comment line, 0 when the line held a name
// character, 1 when it held only blanks and 3 when the end was reached.
// FUNCTION: LEGORACERS2 0x45dcb0
unsigned int FUN_0045dcb0(char*& p_pos, char* p_end)
{
	int hasWord = 0;
	int hasBlank = 0;
	int hasComment = 0;
	int first = 1;

	if (p_pos < p_end) {
		while (p_pos < p_end) {
			char c = *p_pos;
			if (c == '\r') {
				char* pos = p_pos;
				if (pos[1] == '\n') {
					p_pos = pos + 2;
				}
				else {
					p_pos = pos + 1;
				}
				break;
			}
			if (c == '\n') {
				p_pos = p_pos + 1;
				break;
			}
			if (first) {
				if (c == '#') {
					hasComment = 1;
				}
				first = 0;
			}
			if (FUN_0045dda0(c)) {
				hasWord = 1;
			}
			else if (FUN_0045de00(c)) {
				hasBlank = 1;
			}
			++p_pos;
		}

		if (hasComment) {
			return 2;
		}
		if (hasWord) {
			return 0;
		}
		if (hasBlank) {
			return 1;
		}
	}
	return 3;
}

// Characters allowed in a word.
// FUNCTION: LEGORACERS2 0x45dda0
int FUN_0045dda0(char p_c)
{
	if ((p_c >= 'A' && p_c <= 'Z') || (p_c >= 'a' && p_c <= 'z') || (p_c >= '0' && p_c <= '9') ||
		p_c == '.' || p_c == '\\' || p_c == '"' || p_c == '/' || p_c == '-' || p_c == '_' ||
		p_c == '$' || p_c == '?' || p_c == ',' || p_c == '!' || p_c == '\'') {
		return 1;
	}
	return 0;
}

// FUNCTION: LEGORACERS2 0x45de00
int FUN_0045de00(char p_c)
{
	if (p_c == ' ' || p_c == '\t') {
		return 1;
	}
	return 0;
}

// The trim loop's blank test goes through an inline wrapper: the original copies the character into
// the wrapper's parameter slot and pushes that dword.
static inline int FUN_inline_IsBlank(char p_c)
{
	return FUN_0045de00(p_c);
}

// Reads a word (blanks allowed inside when p_keepBlanks) from the text at p_pos into p_out; a line
// end after the word stops it. With p_comments == 1 lines starting with '#' are skipped.
// The unit is compiled with /Ow (cmake/lr2_flags.cmake LR2_UNIT_OPTS, flg1): with it this function keeps the
// shape without a duplicated n++ copy (84.55 -> 92.73); open: which p_pos increment is the inc [mem] (flg1 notes).
// FUNCTION: LEGORACERS2 0x45de20
void FUN_0045de20(char*& p_pos, char* p_end, char* p_out, int p_keepBlanks, int p_trim, int p_comments)
{
	int n = 0;
	int started = 0;

	while (1) {
		if (p_pos > p_end) {
			break;
		}
		char c = *p_pos;
		if (c == '\r') {
			char* pos = p_pos;
			if (pos[1] == '\n') {
				p_pos = pos + 2;
				if (n != 0) {
					break;
				}
				continue;
			}
			p_pos = pos + 1;
			if (n != 0) {
				break;
			}
			continue;
		}
		if (c == '\n') {
			p_pos = p_pos + 1;
			if (n != 0) {
				break;
			}
			continue;
		}
		if (c == '#' && p_comments == 1) {
			if (FUN_0045dcb0(p_pos, p_end) == 3) {
				*p_out = 0;
				return;
			}
			continue;
		}
		if (FUN_0045de00(c)) {
			if (started) {
				if (p_keepBlanks == 0) {
					break;
				}
				p_out[n++] = c;
				p_pos = p_pos + 1;
				continue;
			}
		}
		else if (FUN_0045dda0(c)) {
			started = 1;
			p_out[n++] = c;
			p_pos = p_pos + 1;
			continue;
		}
		p_pos = p_pos + 1;
	}

	p_out[n] = 0;
	if (p_trim) {
		int len = n;  // match-only: SPLIT lever (PRI-S1), lowers n's register priority
		while (len > 0 && FUN_inline_IsBlank(p_out[len - 1])) {
			len--;
			p_out[len] = 0;
		}
	}
}

// Prepends p_src to p_dst.
// FUNCTION: LEGORACERS2 0x45df40
void FUN_0045df40(char* p_dst, char* p_src)
{
	char buf[256];
	strcpy(buf, p_src);
	strcpy(buf + strlen(p_src), p_dst);
	strcpy(p_dst, buf);
}

// Appends p_src to p_dst.
// FUNCTION: LEGORACERS2 0x45dfd0
void FUN_0045dfd0(char* p_dst, char* p_src)
{
	strcpy(p_dst + strlen(p_dst), p_src);
}
