#ifndef OGGUTIL_H
#define OGGUTIL_H

#include <windows.h>
#include <mmsystem.h>

// Sound file and DirectSound helpers (0x502cf0 - 0x5033c0): AIFF (FORM) and WAV (RIFF) image
// parsers with their dispatcher, sample copies, byte swaps, DirectSound error strings and the
// volume / memory helpers. The Ogg Vorbis library that follows it (from 0x5033f0) is the vendored
// Xiph code in third_party/xiph. Declarations used elsewhere live in sounddevice.h
// (0x502fc0, 0x502f40, 0x5032f0) and soundmanager.h (0x503340, 0x503390, 0x5033c0).

int FUN_00502d10(int* p_header, WAVEFORMATEX** p_format, void** p_data, int* p_length, int* p_bits); // AIFF
unsigned int FUN_00502f00(unsigned int p_value);   // 32-bit big-endian to native
unsigned int FUN_00502f20(unsigned short p_value); // 16-bit big-endian to native
int FUN_00503050(int* p_header, WAVEFORMATEX** p_format, void** p_data, int* p_length, int* p_bits); // WAV
const char* FUN_00503180(int p_code); // DirectSound HRESULT to text

#endif // OGGUTIL_H
