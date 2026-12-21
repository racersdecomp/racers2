#include "speedconv.h"
#include "textparse.h"
#include "memmanager.h"
#include "maths.h"

#include <string.h>

// Unit 0x45dc90 - 0x45e010: helpers for reading text configuration files. The unit starts with
// the 2 pi initialiser pair (0x45dc90/0x45dca0) from maths.h. Names are guesses from behaviour.

// cObjectChecker's statics (PS2 Ascii Parser.cpp; unreferenced, see textparse.h).
int cObjectChecker::m_NumStored = 0;
void* cObjectChecker::m_Store[256];
void* cObjectChecker::m_Orig[256];

// Skips to the end of the current line; returns 2 for a comment line, 0 when the line held a name
// character, 1 when it held only blanks and 3 when the end was reached.
// FUNCTION: LEGORACERS2 0x45dcb0
unsigned int cAsciiParser::LineChecker(char*& p_pos, char* p_end)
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
			if (IsValidAscii(c)) {
				hasWord = 1;
			}
			else if (IsWhiteSpace(c)) {
				hasBlank = 1;
			}
			++p_pos;
		}

		if (hasComment) {
			return tLineKindComment;
		}
		if (hasWord) {
			return tLineKindWord;
		}
		if (hasBlank) {
			return tLineKindBlank;
		}
	}
	return tLineKindEnd;
}

// Characters allowed in a word.
// FUNCTION: LEGORACERS2 0x45dda0
int IsValidAscii(char p_c)
{
	if ((p_c >= 'A' && p_c <= 'Z') || (p_c >= 'a' && p_c <= 'z') || (p_c >= '0' && p_c <= '9') ||
		p_c == '.' || p_c == '\\' || p_c == '"' || p_c == '/' || p_c == '-' || p_c == '_' ||
		p_c == '$' || p_c == '?' || p_c == ',' || p_c == '!' || p_c == '\'') {
		return 1;
	}
	return 0;
}

// STAND-IN (op304): PS2 cObjectChecker::BackupObject is dead-stripped there and uncalled here, so /OPT:REF discards it.
// Name and parameters are PS2's, the body is a reconstruction. Its place agrees with the order of PS2's list of
// unreferenced symbols; within that it is fitted to the ICF fold survivors, which is not evidence
// (notes/layout_rules.md section 12).
// Size evidence: none for the size itself; the body has one literal (PS2 has one) and its two 256-entry arrays.
void cObjectChecker::BackupObject(void* p_object, int p_size)
{
	m_Orig[m_NumStored] = p_object;
	m_Store[m_NumStored] = cMemorySystem::GetMemorySys()->GetMemory(p_size, "Object backup");
	memcpy(m_Store[m_NumStored], p_object, p_size);
	m_NumStored++;
}

// FUNCTION: LEGORACERS2 0x45de00
int IsWhiteSpace(char p_c)
{
	if (p_c == ' ' || p_c == '\t') {
		return 1;
	}
	return 0;
}

// The trim loop's blank test goes through an inline wrapper: the original copies the character into
// the wrapper's parameter slot and pushes that dword.
static inline int IsBlankChar(char p_c)
{
	return IsWhiteSpace(p_c);
}

// Reads a word (blanks allowed inside when p_keepBlanks) from the text at p_pos into p_out; a line
// end after the word stops it. With p_comments == 1 lines starting with '#' are skipped.
// The unit is compiled with /Ow.
// FUNCTION: LEGORACERS2 0x45de20
void cAsciiParser::GetNextString(char*& p_pos, char* p_end, char* p_out, int p_keepBlanks, int p_trim, int p_comments)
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
			if (cAsciiParser::LineChecker(p_pos, p_end) == tLineKindEnd) {
				*p_out = 0;
				return;
			}
			continue;
		}
		if (IsWhiteSpace(c)) {
			if (started) {
				if (p_keepBlanks == 0) {
					break;
				}
				p_out[n++] = c;
				p_pos++;
			}
			else {
				p_pos++;
			}
		}
		else if (IsValidAscii(c)) {
			started = 1;
			p_out[n++] = c;
			p_pos++;
		}
		else {
			p_pos++;
		}
	}

	p_out[n] = 0;
	if (p_trim) {
		while (n > 0 && IsBlankChar(p_out[n - 1])) {
			n--;
			p_out[n] = 0;
		}
	}
}

// Prepends p_src to p_dst.
// FUNCTION: LEGORACERS2 0x45df40
void PrependString(char* p_dst, char* p_src)
{
	char buf[256];
	strcpy(buf, p_src);
	strcpy(buf + strlen(p_src), p_dst);
	strcpy(p_dst, buf);
}

// STAND-IN (op304): PS2 cObjectChecker::GetBackup is dead-stripped there and uncalled here, so /OPT:REF discards it.
// Name and parameters are PS2's, the body is a reconstruction. Its place agrees with the order of PS2's list of
// unreferenced symbols; within that it is fitted to the ICF fold survivors, which is not evidence
// (notes/layout_rules.md section 12).
// Size evidence: none for the size itself; the body has its two 256-entry arrays.
void* cObjectChecker::GetBackup(void* p_object)
{
	for (int i = 0; i < m_NumStored; i++) {
		if (m_Orig[i] == p_object) {
			return m_Store[i];
		}
	}

	return 0;
}

// Appends p_src to p_dst.
// FUNCTION: LEGORACERS2 0x45dfd0
void PreCatString(char* p_dst, char* p_src)
{
	strcpy(p_dst + strlen(p_dst), p_src);
}
