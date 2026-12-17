#ifndef UNK53648C_H
#define UNK53648C_H

// Unit 0x4c1cb0 - 0x4c1d80: the save-device (NVR, memory card) interface (PS2 cNVRInterface: the same thirteen
// slots, the base vtable all pure after the destructor) and the PC implementation, which does nothing (PS2 name
// cPS2NVRInterface kept). Its only instance is the function-local static of GetNVRSystem.
// The slot parameter types are what the implementations' ret sizes show; PS2 passes an sResource*.

// VTABLE: LEGORACERS2 0x5364c0
// SIZE 0x04
class cNVRInterface {
public:
	virtual ~cNVRInterface() {}                                       // 0x00
	virtual void OnBootCheck(int) = 0;                                 // 0x04
	virtual int CreateResource(const char*, const char*, const char*, int, int, const char*) = 0; // 0x08 (PS2: three names, two ints, a title)
	virtual void DestroyResource(int) = 0;                                 // 0x0c
	virtual int GetNVRStatusInfo(int, int, int, int) = 0;                   // 0x10
	virtual void InterrorgateNVRDevice(int, int) = 0;                            // 0x14
	virtual void OpenNVRFile(int) = 0;                                 // 0x18
	virtual void SeekNVRFile(int, int, int) = 0;                       // 0x1c
	virtual void ReadNVRFile(int, int, int) = 0;                       // 0x20
	virtual void WriteNVRFile(int, int, int) = 0;                       // 0x24
	virtual void FormatNVRDevice(int) = 0;                                 // 0x28
	virtual void CloseNVRFile(int) = 0;                                 // 0x2c
	virtual void ResourceSync() = 0;                                    // 0x30

	static cNVRInterface* GetNVRSystem(); // the single PC implementation (a function-local static)
};

// The do-nothing implementation. Slots 0x04, 0x0c, 0x14, 0x18, 0x28, 0x2c and 0x30 point at
// trivial functions shared with other classes (0x4ef550 / 0x403930 ret 4, 0x489970 ret 8,
// 0x479030 ret), so they are inline here and not annotated; 0x1c, 0x20 and 0x24 all point at
// 0x4c1d20.
// VTABLE: LEGORACERS2 0x53648c
// SIZE 0x04
class cPS2NVRInterface : public cNVRInterface {
public:
	cPS2NVRInterface();

	// FUNCTION: LEGORACERS2 0x403930 FOLDED
	void OnBootCheck(int) {}
	// FUNCTION: LEGORACERS2 0x4c1d00
	int CreateResource(const char*, const char*, const char*, int, int, const char*) { return 0; }
	// FUNCTION: LEGORACERS2 0x403930 FOLDED
	void DestroyResource(int) {}
	int GetNVRStatusInfo(int, int, int, int);
	// FUNCTION: LEGORACERS2 0x4038e0 FOLDED
	void InterrorgateNVRDevice(int, int) {}
	// FUNCTION: LEGORACERS2 0x403930 FOLDED
	void OpenNVRFile(int) {}
	void SeekNVRFile(int, int, int);
	void ReadNVRFile(int, int, int);
	void WriteNVRFile(int, int, int);
	// FUNCTION: LEGORACERS2 0x403930 FOLDED
	void FormatNVRDevice(int) {}
	// FUNCTION: LEGORACERS2 0x403930 FOLDED
	void CloseNVRFile(int) {}
	// FUNCTION: LEGORACERS2 0x4038d0 FOLDED
	void ResourceSync() {}
};

#endif // UNK53648C_H
