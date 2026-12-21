#ifndef OGGUTIL_H
#define OGGUTIL_H

#include <windows.h>
#include <mmsystem.h>

// Sound file and DirectSound helpers (0x502cf0 - 0x5033c0): AIFF and WAV image parsers, byte swaps
// and DirectSound error text. Other helpers of the unit are declared in Sound Device.h and
// PC Sound Engine.h.

int ParseAiff(int* p_header, WAVEFORMATEX** p_format, void** p_data, int* p_length, int* p_bits); // AIFF
unsigned int SwapBigEndian32(unsigned int p_value);   // 32-bit big-endian to native
unsigned int SwapBigEndian16(unsigned short p_value); // 16-bit big-endian to native
int ParseWav(int* p_header, WAVEFORMATEX** p_format, void** p_data, int* p_length, int* p_bits); // WAV
const char* DirectSoundErrorText(int p_code); // DirectSound HRESULT to text

#endif // OGGUTIL_H
