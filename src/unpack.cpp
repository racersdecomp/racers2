#include "unpack.h"

// Control bits are consumed LSB first from 32-bit little-endian words.
#define READBITS() (((((src[3] << 8) + src[2]) << 8) + src[1]) << 8) + src[0]

#define NEXTBIT() 	count--; 	bits >>= 1; 	if (!count) { 		count = 32; 		bits = READBITS(); 		src += 4; 	}

// LZ decompressor used for GAMEDATA.GTC chunks. Returns the end of the output.
// FUNCTION: LEGORACERS2 0x4e7bb0
unsigned char* FUN_004e7bb0(unsigned char* src, unsigned char* dst, int p_hasHeader)
{
	unsigned char* ref;
	unsigned int bits;
	unsigned short count;
	unsigned short len;

	if (p_hasHeader) {
		src += *(int*) (src + 0xc) + 0x10;
	}

	bits = READBITS();
	src += 4;
	count = 32;

	for (;;) {
		if (!(bits & 1)) {
			*dst++ = *src++;
		}
		else {
			NEXTBIT();

			if (bits & 1) {
				len = *src++;
				len += *src++ << 8;
				ref = dst + (int) ((len >> 3) | 0xffffe000);
				len &= 7;

				if (len == 0) {
					len = *src++;

					if (len & 0x80) {
						ref -= 0x2000;
					}

					len &= 0x7f;

					if (len == 1) {
						return dst;
					}

					if (len == 0) {
						len = *src++;
						len += *src++ << 8;
					}
					else {
						len += 2;
					}
				}
				else {
					len += 2;
				}

				while (len--) {
					*dst++ = *ref++;
				}
			}
			else {
				ref = dst + (int) (*src++ | 0xffffff00);
				*dst++ = *ref++;
				*dst++ = *ref++;

				NEXTBIT();

				if (bits & 1) {
					*dst++ = *ref++;
					*dst++ = *ref++;
				}

				NEXTBIT();

				if (bits & 1) {
					*dst++ = *ref;
				}
			}
		}

		NEXTBIT();
	}
}
