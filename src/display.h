#ifndef DISPLAY_H
#define DISPLAY_H

#include <d3d8.h>

// Direct3D 8 display / renderer. One instance lives at 0x58b140 (constructed by the static
// initialiser 0x4ab450 -> 0x4ab9e0, destroyed by 0x4ab470). The constructor first sets the
// abstract base vtable 0x535728 (103 slots, mostly _purecall) and then this class's vtable
// 0x535554 (also 103 slots; Ghidra splits it at 0x5355e8). Methods live in 0x4ab860 - 0x4ae9xx
// (this unit) and 0x4d9xxx - 0x4e2xxx (other units). All names are guesses unless noted.

// Display options (allocated with new, 0x3c bytes, by cDisplay::Init). The names of 0x18 - 0x34
// follow the registry values read by 0x49a820 from "Software\Attention To Detail\Rendering
// Options" ("Dithering", "AntiAliasing", "WriteOnlyVBs", "LargeVBs", "HardwareTransformAndLighting",
// "NVidia", "VSync", "TripleBuffer"), which are stored in the reverse order of their strings, and
// the way Init uses each field (D3DRS_DITHERENABLE, multisample, D3DUSAGE_WRITEONLY, ...).
// SIZE 0x3c
struct sDisplayOptions {
	int m_width;        // 0x00
	int m_height;       // 0x04
	int m_bpp;          // 0x08
	int m_fullscreen;   // 0x0c
	int m_unk0x10;      // 0x10
	float m_aspect;     // 0x14 height / width
	int m_dithering;    // 0x18
	int m_antiAliasing; // 0x1c
	int m_writeOnlyVBs; // 0x20
	int m_largeVBs;     // 0x24
	int m_hardwareTnL;  // 0x28
	int m_nvidia;       // 0x2c
	int m_vsync;        // 0x30
	int m_tripleBuffer; // 0x34
	int m_device;       // 0x38 adapter index from "/device"
};

// One Direct3D adapter that passed the capability checks of cDisplay::EnumAdapters.
// SIZE 0x4d8
struct sAdapterInfo {
	UINT m_adapter;            // 0x000
	char m_driver[0x200];      // 0x004 D3DADAPTER_IDENTIFIER8::Driver
	char m_description[0x200]; // 0x204 D3DADAPTER_IDENTIFIER8::Description
	D3DCAPS8 m_caps;           // 0x404
};

struct sRect {
	int m_left;   // 0x00
	int m_top;    // 0x04
	int m_right;  // 0x08
	int m_bottom; // 0x0c
};

// Source description of a texture upload (only the bytes the texture code reads are known).
struct sTextureSource {
	char m_unk0x00[4];
	void* m_data;               // 0x04 pixels
	short m_width;              // 0x08
	short m_height;             // 0x0a
	unsigned char m_bpp;        // 0x0c 8, 16, 24 or 32
	unsigned char m_levels;     // 0x0d mip level count
	unsigned short m_unk0x0e;   // 0x0e bit 11 (0x800 of the high byte, read as byte 0x0f bit 3): has alpha
};

// Entry of cDisplay's table at 0x23960 (0x40 of them, count at 0x2395c), 0x28 bytes. The name is a guess.
class cTextureEntrySub {
public:
	void FUN_004ae660(int p_format); // fills the channel masks for a D3DFORMAT

	char m_unk0x00[0x20];
};

struct sTextureEntry {
	int m_unk0x00;              // 0x00 format
	int m_unk0x04;              // 0x04
	cTextureEntrySub m_sub;     // 0x08
};

// Texture slot; cDisplay has 800 of them at 0x38d8 (constructor 0x4abe50).
// VTABLE: LEGORACERS2 0x5358e4
// SIZE 0xa0
class cTexture {
public:
	virtual void VTable0x00();
	virtual void VTable0x04();
	virtual void VTable0x08();
	virtual void VTable0x0c();
	virtual void VTable0x10();
	virtual void VTable0x14();
	virtual int VTable0x18(); // 0x4abe80
	virtual void VTable0x1c();
	virtual void VTable0x20();
	virtual void VTable0x24();

	void FUN_004da020();
	int FUN_004da490(void** p_bits, int p_unused, int* p_pitch);
	void FUN_004da500(int p_unused);
	void FUN_004da540(int p_unused);
	void FUN_004db920(const sTextureSource* p_source, int p_totalPhys);
	void FUN_004dbfb0(int p_index);

	unsigned short m_unk0x04;             // 0x04
	unsigned short m_flags;               // 0x06 bit 0: in use
	char m_unk0x08[0x88 - 0x08];          // 0x08
	short m_width;                        // 0x88
	short m_height;                       // 0x8a
	char m_unk0x8c[2];                    // 0x8c
	short m_unk0x8e;                      // 0x8e
	unsigned short m_unk0x90;             // 0x90 bits 9-15: mip level count
	char m_unk0x92[2];                    // 0x92
	IDirect3DBaseTexture8* m_d3dTextures[2]; // 0x94 (0x98 is the one tested by 0x4da020)
	unsigned int m_d3dFlags;              // 0x9c bit 3: cube texture, bit 4, bit 5, bits 6-7 bpp code
};

// 5000 of these at cDisplay+0x28768 (constructor 0x4abde0).
// VTABLE: LEGORACERS2 0x535488
// SIZE 0x50
class cUnk0x28768 {
public:
	virtual void VTable0x00(); // 0x4e9540

	char m_unk0x04[0x30 - 0x04]; // 0x04
	int m_unk0x30;               // 0x30
	char m_unk0x34[0x4c - 0x34]; // 0x34
	unsigned int m_flags;        // 0x4c bit 1 is cleared when the device is lost
};

struct sUnk0x8b3e8Flags {
	unsigned int m_bit0 : 1;
	unsigned int m_bit1 : 1;
	unsigned int m_bit2 : 1;
};

// 0x80 of these at cDisplay+0x8a1e8, 0x24 bytes each.
class cUnk0x8a1e8 {
public:
	void FUN_004ea340();
	int FUN_004ea130();
	void FUN_004ea180();

	char m_unk0x00[4];
	unsigned int m_flags; // 0x04 bit 0: in use
	char m_unk0x08[0x24 - 0x08];
};

// 5000 of these at cDisplay+0x8b3e8 (constructor 0x4abe30).
// VTABLE: LEGORACERS2 0x535538
// SIZE 0x30
class cUnk0x8b3e8 {
public:
	virtual void VTable0x00(); // 0x4ab860
	void FUN_004e9f20();
	int FUN_004e9ef0();
	void FUN_004e9f40();

	char m_unk0x04[0x2c - 0x04]; // 0x04
	union {
		sUnk0x8b3e8Flags m_flags; // 0x2c
		unsigned int m_flags_raw;
	};
};

struct sVec3;

// One of the 32 Direct3D light slots of cDisplay (at 0xc6290). m_flags: bit 0 in use, bit 1
// requested on, bit 2 set when uploaded, bit 3 enabled on the device.
// SIZE 0x70
struct sLightSlot {
	void FUN_004bf680(int p_enable);
	void FUN_inline_SwitchOn(); // defined with the code that uses it (lightdata.cpp)

	unsigned short m_flags; // 0x00
	unsigned short m_id;    // 0x02 index passed to SetLight / LightEnable
	float m_range;          // 0x04
	D3DLIGHT8 m_light;      // 0x08
};

// Sub-object at cDisplay+0x245e8.
class cUnk0x245e8 {
public:
	void FUN_004dd240(int p_value);

	int m_unk0x00; // 0x00
};

// VTABLE: LEGORACERS2 0x535554
class cDisplay {
public:
	virtual int Init();                                                 // 0x000: 0x4ac130
	virtual void Shutdown();                                            // 0x004: 0x4ad060
	virtual int VTable0x008(int p_mode);                                // 0x008: 0x4dbab0
	virtual void VTable0x00c();                                         // 0x00c: 0x4dd130
	virtual void VTable0x010();                                         // 0x010: 0x4dd230
	virtual void VTable0x014();                                         // 0x014: 0x4038d0
	virtual void VTable0x018();                                         // 0x018: 0x4038d0
	virtual void VTable0x01c(int);                                      // 0x01c: 0x4ae5c0
	virtual void VTable0x020(int);                                      // 0x020: 0x4dc9b0
	virtual void VTable0x024();                                         // 0x024: 0x4dfb20
	virtual void VTable0x028();                                         // 0x028: 0x4de2e0
	virtual void VTable0x02c();                                         // 0x02c: 0x4ddf30
	virtual void VTable0x030();                                         // 0x030: 0x4de080
	virtual void VTable0x034();                                         // 0x034: 0x4de110
	virtual void VTable0x038();                                         // 0x038: 0x4de160
	virtual void VTable0x03c();                                         // 0x03c: 0x4bf150
	virtual void* VTable0x040();                                        // 0x040: 0x4abef0
	virtual void* VTable0x044(int, int, int, int);                      // 0x044: 0x4e94b0
	virtual void VTable0x048();                                         // 0x048: 0x4e9db0
	virtual void VTable0x04c();                                         // 0x04c: 0x4dd460
	virtual void VTable0x050();                                         // 0x050: 0x4dd900
	virtual void VTable0x054();                                         // 0x054: 0x4dd9f0
	virtual void VTable0x058();                                         // 0x058: 0x4ddb30
	virtual void VTable0x05c();                                         // 0x05c: 0x4ddb70
	virtual void VTable0x060();                                         // 0x060: 0x4ddc00
	virtual void VTable0x064();                                         // 0x064: 0x4ddce0
	virtual void VTable0x068();                                         // 0x068: 0x4abf00
	virtual void VTable0x06c();                                         // 0x06c: 0x4e1f20
	virtual void VTable0x070();                                         // 0x070: 0x4e1f50
	virtual void VTable0x074();                                         // 0x074: 0x4e1f80
	virtual void VTable0x078();                                         // 0x078: 0x406cd0
	virtual int GetUnk0x24570();                                        // 0x07c: 0x4ac030
	virtual void VTable0x080(void*);                                    // 0x080: 0x4e24f0
	virtual void VTable0x084();                                         // 0x084: 0x4de460
	virtual void VTable0x088();                                         // 0x088: 0x4dee20
	virtual void VTable0x08c();                                         // 0x08c: 0x4dee90
	virtual void VTable0x090();                                         // 0x090: 0x4deed0
	virtual void VTable0x094();                                         // 0x094: 0x4deff0
	virtual void VTable0x098(int);                                      // 0x098: 0x4dc7f0
	virtual void VTable0x09c();                                         // 0x09c: 0x4dc8c0
	virtual void VTable0x0a0();                                         // 0x0a0: 0x4dc900
	virtual void VTable0x0a4();                                         // 0x0a4: 0x4dc960
	virtual void VTable0x0a8();                                         // 0x0a8: 0x4dc990
	virtual int VTable0x0ac(int, int, int);                             // 0x0ac: 0x4abdd0
	virtual int VTable0x0b0(int, int, int, int);                        // 0x0b0: 0x4ae360
	virtual void VTable0x0b4(int, sRect);                               // 0x0b4: 0x4ae3d0
	virtual void VTable0x0b8(int);                                      // 0x0b8: 0x4ae430
	virtual void VTable0x0bc(int);                                      // 0x0bc: 0x4ae5a0
	virtual void VTable0x0c0();                                         // 0x0c0: 0x4df190
	virtual void VTable0x0c4();                                         // 0x0c4: 0x4df220
	virtual void VTable0x0c8(int);                                      // 0x0c8: 0x4dccc0
	virtual void VTable0x0cc();                                         // 0x0cc: 0x4df230
	virtual void VTable0x0d0();                                         // 0x0d0: 0x4df250
	virtual int VTable0x0d4(int p_mode, int p_id, unsigned int p_width, unsigned int p_height, unsigned int p_levels, int* p_out, unsigned int p_flag); // 0x0d4: 0x4d9f20
	virtual void VTable0x0d8();                                         // 0x0d8: 0x4da5e0
	virtual void VTable0x0dc();                                         // 0x0dc: 0x4db650
	virtual int VTable0x0e0(int p_id, sTextureSource* p_source, int, int); // 0x0e0: 0x4d9cb0
	virtual void VTable0x0e4(int p_index);                              // 0x0e4: 0x4da1e0
	virtual void VTable0x0e8();                                         // 0x0e8: 0x4aeb30
	virtual int VTable0x0ec(int p_id, sTextureSource* p_source, int p_mode, int); // 0x0ec: 0x4d9dc0
	virtual void VTable0x0f0();                                         // 0x0f0: 0x4dfd80
	virtual void VTable0x0f4(void*, void*);                             // 0x0f4: 0x4df260
	virtual void VTable0x0f8();                                         // 0x0f8: 0x4ea690
	virtual void VTable0x0fc();                                         // 0x0fc: 0x4eb9d0
	virtual void* VTable0x100(int, int);                                // 0x100: 0x4e9e10
	virtual void VTable0x104();                                         // 0x104: 0x4dc6e0
	virtual void VTable0x108();                                         // 0x108: 0x4dc740
	virtual void VTable0x10c();                                         // 0x10c: 0x4dc790
	virtual void VTable0x110();                                         // 0x110: 0x4aeb50
	virtual cTexture* GetTexture(int p_index);                          // 0x114: 0x4ac040
	virtual void VTable0x118();                                         // 0x118: 0x4ea460
	virtual void VTable0x11c(int p_index, int p_value);                  // 0x11c: 0x4db900
	virtual void VTable0x120();                                         // 0x120: 0x4dfd10
	virtual void VTable0x124(int);                                      // 0x124: 0x4e0560
	virtual float GetUnk0xc7a2c();                                      // 0x128: 0x4ac060
	virtual void SetUnk0xc7a2c(float p_value);                          // 0x12c: 0x4ac070
	virtual void VTable0x130(int p_value);                              // 0x130: 0x4ac080
	virtual UINT GetMaxTextureSize();                                   // 0x134: 0x4ac0a0
	virtual void VTable0x138();                                         // 0x138: 0x4e02d0
	virtual void VTable0x13c();                                         // 0x13c: 0x4e03d0
	virtual void VTable0x140();                                         // 0x140: 0x4e0db0
	virtual void VTable0x144();                                         // 0x144: 0x4df6b0
	virtual void VTable0x148();                                         // 0x148: 0x4df7d0
	virtual void VTable0x14c();                                         // 0x14c: 0x4df6e0
	virtual void VTable0x150();                                         // 0x150: 0x4dffb0
	virtual void VTable0x154();                                         // 0x154: 0x4e00d0
	virtual int GetUnk0xc7eec();                                        // 0x158: 0x4ac0d0
	virtual int VTable0x15c(int, int, int, int, int, int);              // 0x15c: 0x4ac0e0
	virtual void VTable0x160();                                         // 0x160: 0x403930
	virtual int VTable0x164(int, int, int);                             // 0x164: 0x4abdd0
	virtual void VTable0x168();                                         // 0x168: 0x4e18a0
	virtual UINT GetModeCount();                                        // 0x16c: 0x4ad5a0
	virtual void GetMode(UINT p_mode, int* p_width, int* p_height, int* p_bpp, int* p_refresh); // 0x170: 0x4ad5c0
	virtual int SetMode(int p_width, int p_height, int p_bpp, int p_refresh); // 0x174: 0x4ad640
	virtual int VTable0x178();                                          // 0x178: 0x4dc4c0
	virtual void SetUnk0x80c(int p_value);                              // 0x17c: 0x4ac0f0
	virtual void SetUnk0x810(int p_value);                              // 0x180: 0x4ac100
	virtual int GetUnk0x7ec();                                          // 0x184: 0x4ac110
	virtual void VTable0x188(int p_value);                              // 0x188: 0x4dc510
	virtual int VTable0x18c();                                          // 0x18c: 0x4dc250
	virtual void VTable0x190();                                         // 0x190: 0x4aeb70
	virtual void VTable0x194();                                         // 0x194: 0x4aec60
	virtual int IsHardwareTnL();                                        // 0x198: 0x4ac120

	void CheckNVidia();
	int CreateVertexBuffers();
	int MaskToBits(DWORD p_mask);
	int EnumAdapters();
	int FormatToBpp(D3DFORMAT p_format);
	int FindMode(int* p_width, int* p_height, int* p_bpp, int* p_refresh);
	void ResetStates();
	void SetRenderState(D3DRENDERSTATETYPE p_state, DWORD p_value);
	void ResetTextureStages();                                          // 0x4ae010
	void FUN_004aebb0();
	int FUN_004bf0a0();
	void FUN_004bf0f0(int p_id);
	void FUN_004bf6e0();
	void FUN_004dfec0(float* p_colour);
	void FUN_004d8800(int p_value);
	int FUN_004d92a0(cTexture* p_texture, sTextureSource* p_source, int p_mode);
	void FUN_004d9b70(sTextureSource* p_source);
	int FUN_004d9030(unsigned int p_a, unsigned int p_b);
	void FUN_004d9ae0(int* p_width, int* p_height, int p_unused);
	int FUN_004d9970(cTexture* p_texture, unsigned int p_width, unsigned int p_height, unsigned int p_levels, unsigned int p_flag1,
					 unsigned int p_byte, unsigned int p_flag2);
	int FUN_004dc210(D3DFORMAT p_format);
	int FUN_004da240(int p_a, int p_b, int p_c);
	int FUN_004aeac0(int p_rect, IDirect3DSurface8* p_surface, D3DLOCKED_RECT* p_out);
	int FUN_004aeaf0(IDirect3DSurface8* p_surface);
	void FUN_004d8c90(int p_a, int p_b, sTextureEntry* p_entry, D3DLOCKED_RECT* p_rect);
	void FUN_004bf7a0(int p_id, D3DLIGHT8** p_out);
	void FUN_004bf7c0(int p_id, const sVec3* p_position, const sVec3* p_direction, float p_range);
	sLightSlot* FUN_004bf840(int p_id);
	float FUN_004bf860();
	int FUN_004d9160(cTexture* p_texture);
	void FUN_004db9c0();
	void FUN_004dbbe0();
	int FUN_004d8840();
	int FUN_004d9050(cTexture* p_texture, int p_flag);
	int FUN_004dc000();
	void FUN_004dc590(int p_value);
	void FUN_004ec2c0(int p_value);

	char m_unk0x04[0x4d8 - 0x04];                 // 0x0004
	int m_unk0x4d8;                               // 0x04d8
	char m_unk0x4dc[0x73c - 0x4dc];               // 0x04dc
	float m_unk0x73c[16];                         // 0x073c identity matrix
	char m_unk0x77c[0x7ac - 0x77c];               // 0x077c
	IDirect3D8* m_d3d;                            // 0x07ac
	IDirect3DDevice8* m_device;                   // 0x07b0
	int m_adapter;                                // 0x07b4 -1 = not chosen
	D3DPRESENT_PARAMETERS m_presentParams;        // 0x07b8
	int m_unk0x7ec;                               // 0x07ec
	DWORD m_behaviorFlags;                        // 0x07f0 D3DCREATE_*
	int m_fullscreen;                             // 0x07f4
	D3DDISPLAYMODE m_mode;                        // 0x07f8
	int m_bpp;                                    // 0x0808
	int m_unk0x80c;                               // 0x080c
	int m_unk0x810;                               // 0x0810 texture index or -1
	UINT m_textureMem;                            // 0x0814
	int m_unk0x818;                               // 0x0818
	DWORD m_totalPhys;                            // 0x081c
	sAdapterInfo* m_curAdapter;                   // 0x0820
	sTextureEntry* m_unk0x824[16];               // 0x0824 [0-7] and [8-15] point into the table at 0x23960
	sAdapterInfo m_adapters[10];                  // 0x0864
	int m_numAdapters;                            // 0x38d4
	cTexture m_textures[800];                     // 0x38d8
	int m_unk0x22cd8;                             // 0x22cd8
	int m_unk0x22cdc[800];                        // 0x22cdc
	int m_numEntries;                             // 0x2395c
	sTextureEntry m_entries[0x40];                // 0x23960
	char m_unk0x24360[0x24520 - 0x24360];         // 0x24360
	int m_unk0x24520;                             // 0x24520
	char m_unk0x24524[0x2456c - 0x24524];         // 0x24524
	DWORD m_vbUsage;                              // 0x2456c 0 or D3DUSAGE_WRITEONLY
	int m_unk0x24570;                             // 0x24570
	char m_unk0x24574[0x24598 - 0x24574];         // 0x24574
	int m_unk0x24598;                             // 0x24598
	char m_unk0x2459c[0x245e8 - 0x2459c];         // 0x2459c
	cUnk0x245e8 m_unk0x245e8;                     // 0x245e8
	char m_unk0x245ec[0x28768 - 0x245ec];         // 0x245ec
	cUnk0x28768 m_unk0x28768[5000];               // 0x28768
	cUnk0x8a1e8 m_unk0x8a1e8[0x80];               // 0x8a1e8
	cUnk0x8b3e8 m_unk0x8b3e8[5000];               // 0x8b3e8
	char m_unk0xc5d68[0xc626c - 0xc5d68];         // 0xc5d68
	int m_fillMode;                               // 0xc626c D3DFILL_SOLID, D3DFILL_WIREFRAME with "/wireframe"
	char m_unk0xc6270[0xc6290 - 0xc6270];         // 0xc6270
	sLightSlot m_lights[32];                      // 0xc6290
	int m_numLights;                              // 0xc7090 highest used slot + 1
	char m_unk0xc7094[0xc734c - 0xc7094];         // 0xc7094
	DWORD m_renderStates[0xac];                   // 0xc734c cache, indexed by D3DRENDERSTATETYPE
	IDirect3DBaseTexture8* m_stageTextures[8];    // 0xc75fc cache
	int m_unk0xc761c;                             // 0xc761c
	int m_unk0xc7620;                             // 0xc7620
	DWORD m_stageStates[8][32];                   // 0xc7624 cache, [stage][D3DTEXTURESTAGESTATETYPE]
	char m_unk0xc7a24[0xc7a2c - 0xc7a24];         // 0xc7a24
	float m_unk0xc7a2c;                           // 0xc7a2c
	char m_unk0xc7a30[0xc7ec4 - 0xc7a30];         // 0xc7a30
	int m_nvidia;                                 // 0xc7ec4 NVIDIA chip with a known device id
	char m_unk0xc7ec8[0xc7ecc - 0xc7ec8];         // 0xc7ec8
	int m_unk0xc7ecc;                             // 0xc7ecc
	int m_unk0xc7ed0;                             // 0xc7ed0
	int m_unk0xc7ed4;                             // 0xc7ed4
	char m_unk0xc7ed8[0xc7edc - 0xc7ed8];         // 0xc7ed8
	int m_numVertices;                            // 0xc7edc
	IDirect3DVertexBuffer8* m_unk0xc7ee0;         // 0xc7ee0
	IDirect3DVertexBuffer8* m_unk0xc7ee4;         // 0xc7ee4
	int m_unk0xc7ee8;                             // 0xc7ee8
	int m_unk0xc7eec;                             // 0xc7eec
	int m_unk0xc7ef0;                             // 0xc7ef0
	int m_unk0xc7ef4;                             // 0xc7ef4
	IDirect3DVertexBuffer8* m_unk0xc7ef8;         // 0xc7ef8
	char m_unk0xc7efc[0xc7f14 - 0xc7efc];         // 0xc7efc
};

// Out-of-line copy at 0x4adfe0, emitted after its first user (0x4adba0), where VC6 stopped
// inlining it after the first 20 calls.
// FUNCTION: LEGORACERS2 0x4adfe0
inline void cDisplay::SetRenderState(D3DRENDERSTATETYPE p_state, DWORD p_value)
{
	if (m_renderStates[p_state] != p_value) {
		m_renderStates[p_state] = p_value;
		m_device->SetRenderState(p_state, p_value);
	}
}

extern HRESULT g_unk0x653078;
extern HRESULT g_unk0x67bb6c;
extern sDisplayOptions* g_unk0x65307c;

#endif // DISPLAY_H
