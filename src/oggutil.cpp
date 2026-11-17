#include "oggutil.h"
#include "maths.h"
#include "sounddevice.h"
#include "soundmanager.h"
#include "stubs.h"

#include "asmmem.h"
#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

// Sound file and DirectSound helpers (0x502cf0 - 0x5033c0, see oggutil.h). The unit starts with the
// maths.h initialiser (0x502cf0 thunk, 0x502d00).

// GLOBAL: LEGORACERS2 0x6fc190
WAVEFORMATEX g_aiffFormat;

// AIFF image (big-endian "FORM" ... "AIFF" with "COMM" and "SSND" chunks): mono 8 or 16-bit only.
// The data pointer is the SSND body itself (its 8-byte offset/block-size header is included, the
// length is reduced by 8), as in the original. The sample rate is taken from the top 16 bits of
// the 80-bit extended mantissa.
// FUNCTION: LEGORACERS2 0x502d10
int FUN_00502d10(int* p_header, WAVEFORMATEX** p_format, void** p_data, int* p_length, int* p_bits)
{
	int* comm = 0;
	int* ssnd = 0;
	int length = 0;
	if (p_format) {
		*p_format = 0;
	}
	if (p_data) {
		*p_data = 0;
	}
	if (p_length) {
		*p_length = 0;
	}
	if (p_bits) {
		*p_bits = 0;
	}

	if (p_header[0] == *(const int*) "FORM" && p_header[2] == *(const int*) "AIFF") {
		int left = FUN_00502f00(p_header[1]) - 4;
		int* chunk = p_header + 3;
		if (left >= 0) {
			while ((left -= 8) >= 0) {
				int size = FUN_00502f00(chunk[1]);
				int* body = chunk + 2;
				if (size < 0 || size > left) {
					break;
				}
				left -= size;
				int* next = (int*) ((char*) body + size);
				if (chunk[0] == *(const int*) "COMM" && (unsigned int) size > 0x11 && !comm) {
					comm = body;
				}
				int id = chunk[0];
				chunk = next;
				if (id == *(const int*) "SSND" && !ssnd) {
					length = size - 8;
					ssnd = body;
				}
			}

			if (comm && ssnd && length > 0) {
				unsigned int rate = (FUN_00502f20(*(unsigned short*) ((char*) comm + 10)) << (*((unsigned char*) comm + 9) & 0x1f)) >> 0xe;
				int bits = FUN_00502f20(*(unsigned short*) ((char*) comm + 6));
				int channels = FUN_00502f20(*(unsigned short*) comm);
				if (channels == 1 && (bits == 8 || bits == 16)) {
					g_aiffFormat.wFormatTag = WAVE_FORMAT_PCM;
					g_aiffFormat.nChannels = 1;
					g_aiffFormat.nAvgBytesPerSec = (int) (bits * rate) / 8;
					g_aiffFormat.wBitsPerSample = (WORD) bits;
					g_aiffFormat.cbSize = 0;
					g_aiffFormat.nBlockAlign = (WORD) (bits / 8);
					g_aiffFormat.nSamplesPerSec = rate;
					if (p_format) {
						*p_format = &g_aiffFormat;
					}
					if (p_data) {
						*p_data = ssnd;
					}
					if (p_length) {
						*p_length = length;
					}
					if (p_bits) {
						*p_bits = bits;
					}
					return 1;
				}
			}
		}
	}
	return 0;
}

// Byte swaps (frameless in the original, ah/al stored straight to a stack union). Not matched:
// plain C produces a zero-extending shape; inline asm forces an ebp frame.
// FUNCTION: LEGORACERS2 0x502f00
unsigned int FUN_00502f00(unsigned int p_value)
{
	union {
		unsigned int m_dword;
		char m_bytes[4];
	} u;
	unsigned short hi = (unsigned short) (p_value >> 16);
	unsigned short lo = (unsigned short) p_value;
	u.m_bytes[0] = (char) (hi >> 8);
	u.m_bytes[1] = (char) hi;
	u.m_bytes[2] = (char) (lo >> 8);
	u.m_bytes[3] = (char) lo;
	return u.m_dword;
}

// FUNCTION: LEGORACERS2 0x502f20
unsigned int FUN_00502f20(unsigned short p_value)
{
	union {
		unsigned int m_dword;
		char m_bytes[4];
	} u;
	u.m_dword = 0;
	u.m_bytes[0] = (char) ((p_value >> 8) & 0xff);
	u.m_bytes[1] = (char) p_value;
	return u.m_dword;
}

// FUNCTION: LEGORACERS2 0x502f40
void FUN_00502f40(void* p_dst, const void* p_src, int p_count, int p_bits)
{
	char* dst = (char*) p_dst;
	const char* src = (const char*) p_src;
	int i;
	switch (p_bits) {
	case 8:
		for (i = 0; i < p_count; i++) {
			dst[i] = src[i] ^ 0x80;
		}
		break;
	case 16:
		for (i = 0; i < p_count; i++) {
			dst[i] = src[i ^ 1];
		}
		break;
	default:
		memcpy(dst, src, p_count);
		break;
	}
}

// FUNCTION: LEGORACERS2 0x502fc0
int FUN_00502fc0(void* p_wav, WAVEFORMATEX** p_a, void** p_b, int* p_c, int* p_d)
{
	int* p_header = (int*) p_wav;
	if (p_a) {
		*p_a = 0;
	}
	if (p_b) {
		*p_b = 0;
	}
	if (p_c) {
		*p_c = 0;
	}
	if (p_d) {
		*p_d = 0;
	}
	const char* riff = "RIFF";
	const char* form = "FORM";
	if (*p_header == *(const int*) riff) {
		return FUN_00503050(p_header, p_a, p_b, p_c, p_d);
	}
	if (*p_header == *(const int*) form) {
		return FUN_00502d10(p_header, p_a, p_b, p_c, p_d);
	}
	return 0;
}

// WAV image ("RIFF" ... "WAVE" with "fmt " and "data" chunks, chunks padded to even sizes). p_bits is
// only cleared: WAV samples are copied as they are.
// FUNCTION: LEGORACERS2 0x503050
int FUN_00503050(int* p_header, WAVEFORMATEX** p_format, void** p_data, int* p_length, int* p_bits)
{
	if (p_format) {
		*p_format = 0;
	}
	if (p_data) {
		*p_data = 0;
	}
	if (p_length) {
		*p_length = 0;
	}
	if (p_bits) {
		*p_bits = 0;
	}

	unsigned int* pdw = (unsigned int*) p_header;
	unsigned int riff = *pdw++;
	unsigned int length = *pdw++;
	unsigned int type = *pdw++;

	if (riff != 0x46464952) { // "RIFF"
		goto exit;
	}
	if (type != 0x45564157) { // "WAVE"
		goto exit;
	}
	if (length == 0) {
		length = 0x20;
	}
	{
		unsigned int* pdwEnd = (unsigned int*) ((unsigned char*) pdw + length - 4);

		while (pdw < pdwEnd) {
			type = (((unsigned short*) pdw)[1] << 16) | ((unsigned short*) pdw)[0];
			pdw++;
			length = (((unsigned short*) pdw)[1] << 16) | ((unsigned short*) pdw)[0];
			pdw++;

			switch (type) {
			case 0x20746d66: // "fmt "
				if (p_format && !*p_format) {
					if (length < 0xe) {
						goto exit;
					}
					*p_format = (WAVEFORMATEX*) pdw;
					if ((!p_data || *p_data) && (!p_length || *p_length)) {
						return 1;
					}
				}
				break;
			case 0x61746164: // "data"
				if ((p_data && !*p_data) || (p_length && !*p_length)) {
					if (p_data) {
						*p_data = pdw;
					}
					if (p_length) {
						*p_length = length;
					}
					if (!p_format || *p_format) {
						return 1;
					}
				}
				break;
			}

			pdw = (unsigned int*) ((unsigned char*) pdw + ((length + 1) & ~1));
		}
	}

exit:
	return 0;
}

// FUNCTION: LEGORACERS2 0x503180
const char* FUN_00503180(int p_code)
{
	switch (p_code) {
	case 0x88780032:
		return "This function is not valid for the current state of this object.";
	case 0x80070005:
		return "Access is denied";
	case 0x80004005:
		return "An undetermined error occurred inside the DirectSound subsystem.";
	case 0x80004001:
		return "The function called is not supported at this time.";
	case 0x80004002:
		return "The requested COM interface is not available.";
	case 0x80040110:
		return "The object does not support aggregation.";
	case 0x8007000e:
		return "The DirectSound subsystem could not allocate sufficient memory to complete the caller's request.";
	case 0x80070057:
		return "An invalid parameter was passed to the returning function.";
	case 0x8878000a:
		return "The request failed because resources, such as a priority level, were already in use by another caller.";
	case 0x8878001e:
		return "The control (volume, pan, and so forth) requested by the caller is not available.";
	case 0x88780082:
		return "The object is already initialized.";
	case 0x88780064:
		return "The specified wave format is not supported.";
	case 0x88780078:
		return "No sound driver is available for use.";
	case 0x88780046:
		return "The caller does not have the priority level required for the function to succeed.";
	case 0x88780096:
		return "The buffer memory has been lost and must be restored.";
	case 0x887800aa:
		return "The IDirectSound::Initialize method has not been called or has not been called successfully before other methods were called.";
	case 0x887800a0:
		return "Another application has a higher priority level, preventing this call from succeeding";
	case 0:
		return "The request completed successfully.";
	case 0x0878000a:
		return "The function completed successfully, but we had to substitute the 3D algorithm";
	default:
		return "Unknown DirectSound error";
	}
}

// FUNCTION: LEGORACERS2 0x5032f0
void FUN_005032f0(int p_code, const char* p_fmt, ...)
{
	char buffer[512];
	va_list args;
	va_start(args, p_fmt);
	vsprintf(buffer, p_fmt, args);
	FUN_004ab3b0("%s:0x%08x:%s", buffer, p_code, FUN_00503180(p_code));
}

// FUNCTION: LEGORACERS2 0x503340
float FUN_00503340(float p_volume)
{
	if (p_volume <= 0.1f) {
		return 0.0f;
	}
	if (p_volume >= 0.95f) {
		return 1.0f;
	}
	return (float) log10(p_volume * 10.0f);
}

// FUNCTION: LEGORACERS2 0x503390
void FUN_00503390(void* p_dst, const void* p_src, int p_size)
{
	COPY_VARS(p_dst, p_src, p_size, copy);
}

// FUNCTION: LEGORACERS2 0x5033c0
void FUN_005033c0(void* p_dst, int p_size)
{
	__asm mov edx, p_size __asm mov eax, 0 __asm mov ecx, edx __asm mov edi, p_dst __asm shr ecx, 2
	__asm jecxz fill_bytes __asm rep stosd __asm fill_bytes: __asm mov ecx, edx __asm and ecx, 3
	__asm je fill_done __asm rep stosb __asm fill_done:
}
