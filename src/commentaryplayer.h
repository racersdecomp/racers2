#ifndef COMMENTARYPLAYER_H
#define COMMENTARYPLAYER_H

#include <windows.h>
#include <mmsystem.h>
#include <dsound.h>

// Vendored Xiph headers (third_party/xiph, libogg 1.0rc2 / libvorbis 1.0rc1).
#include <ogg/ogg.h>
#include <vorbis/codec.h>

// Speech commentary player: streams an Ogg Vorbis file through a DirectSound buffer (0x42f8 bytes,
// 0x4f2110 - 0x4f2ec0), cPS2SoundInterface::m_commentaryPlayer. Reads go through the async read table in
// commentaryplayer.cpp; decoding is the stock libvorbis decoder (decoder_example.c pattern).
// The Ogg/Vorbis state starts at 0x2028; ogg_stream_state holds 64-bit fields, so the class is
// 8-byte aligned (0x2028 + sizeof(ogg_sync_state) 0x1c is padded to 0x2048).
// Name from the file and the owner's m_commentaryPlayer; PS2 has no counterpart (cPS2SoundInterface::StreamingSFX*). UNSURE-NAME
// SIZE 0x42f8
class cCommentaryPlayer {
public:
	cCommentaryPlayer(int p_file, LPDIRECTSOUND p_dsound, int p_rate, int p_channels); // 0x4f2110
	~cCommentaryPlayer();                                                              // 0x4f2250

	void FUN_004f2270();                 // top up the DirectSound buffer
	void FUN_004f2450(int p_a, int p_b); // play a sample
	void FUN_004f24e0();                 // stop
	void FUN_004f2560(float p_volume);   // set volume (PS2 StreamingSFXVol(float) forwards it)
	int FUN_004f2590();                  // busy
	void FUN_004f2740();                 // read the Vorbis headers
	void FUN_004f2990();                 // release the Vorbis state
	int FUN_004f29f0(char* p_dest, int p_size); // decode into p_dest, returns bytes (-1 at the end)
	void FUN_004f2ea0();                 // stop and release the buffer
	void FUN_004f2ec0(LPDIRECTSOUND p_dsound, int p_rate, int p_channels); // recreate the buffer

	int m_unk0x00;                // 0x00 vorbis state ready
	int m_unk0x04;                // 0x04 playing
	int m_unk0x08;                // 0x08 start offset
	int m_unk0x0c;                // 0x0c length
	LPDIRECTSOUNDBUFFER m_buffer; // 0x10
	int m_unk0x14;                // 0x14 busy
	HANDLE m_file;                // 0x18
	int m_unk0x1c;                // 0x1c file position
	int m_unk0x20;                // 0x20
	int m_unk0x24;                // 0x24
	char m_staging[0x2000];       // 0x28 decoded PCM for the DirectSound buffer
	ogg_sync_state m_sync;        // 0x2028
	ogg_stream_state m_stream;    // 0x2048
	ogg_page m_page;              // 0x21b0
	ogg_packet m_packet;          // 0x21c0
	vorbis_info m_info;           // 0x21e0
	vorbis_comment m_comment;     // 0x2200
	vorbis_dsp_state m_dsp;       // 0x2210
	vorbis_block m_block;         // 0x2280
	char* m_readBuffer;           // 0x22f0 ogg_sync_buffer result
	short m_pcm[0x1000];          // 0x22f4 interleaved 16-bit samples of one pcmout call
	int m_unk0x42f4;              // 0x42f4 most samples per channel converted at once
};

#endif // COMMENTARYPLAYER_H
