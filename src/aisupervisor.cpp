#include "speedconv.h"
#include "racestart.h"
#include "gamestatics.h"
#include "maths.h"

#include "aisupervisor.h"
#include "inputstate.h"
inline void sAIAnalog::CalculateEdgeValues(const sAIInput* p_state) { ((sEdgeControlData*) this)->CalculateEdgeValues((const sRawInput*) p_state); }
#include "bergai.h"

#include <math.h>
#include <stdio.h>

#include "asmmem.h"
#include "camera.h"
#include "carai.h"
#include "checkpoint.h"
#include "controller.h"
#include "factoryrefs.h"
#include "maths.h"
#include "reverb.h"
#include "model.h"
#include "window.h"
#include "stubs.h"
#include "unk447190.h"

// ci-ui merge: views of other units forward inline to the real classes.
#include "gameprogress.h"
#include "gamemanager.h"
inline void cAIRegistry::AssignController(cObject* p_object) { ((cGameManager*) this)->AssignController((cGmPlayerObj*) p_object); }
inline void cAIRegistry::UnassignController(cObject* p_object) { ((cGameManager*) this)->UnassignController((cGmPlayerObj*) p_object); }

// The concrete class made for kinds 1, 3, 5, 6 (constructor 0x4472c0).
typedef cLegoNormalRacer cAIObject0x4472c0;

// Raw access to the members that have no name yet.
#define AT(T, p, off) (*(T*) ((char*) (p) + (off)))
#define AF(T, off) AT(T, this, off)

// Unit 0x4483b0 - 0x44b0d0. 0x4483b0 / 0x4483c0 are the maths.h initialiser; 0x4483d0 .. 0x448490
// are the dynamic initialisers of the globals below (a String24, three divisions and 0.8 * 3 - 0.8),
// not reproduced here.

// GLOBAL: LEGORACERS2 0x531950
static const float k_unk0x531950 = 2.55f;

// GLOBAL: LEGORACERS2 0x531954
static const float k_unk0x531954 = 1.4f;

// GLOBAL: LEGORACERS2 0x531958
static const float k_unk0x531958 = 3.6f;

// GLOBAL: LEGORACERS2 0x53195c
static const float k_unk0x53195c = 3.9f;

// GLOBAL: LEGORACERS2 0x56ec44
float g_unk0x56ec44;

// GLOBAL: LEGORACERS2 0x56ec48
float g_unk0x56ec48;

// GLOBAL: LEGORACERS2 0x56ec4c
cLegoRacer* g_unk0x56ec4c;


// FUNCTION: LEGORACERS2 0x4484b0
cLegoRacer::cLegoRacer(sObjectDesc* p_desc)
	: cObject(9, p_desc, 0), m_unk0x58(((sAIObjectDesc*) p_desc)->m_unk0x34), m_unk0x5c(((sAIObjectDesc*) p_desc)->m_unk0x38),
	  m_unk0x64(((sAIObjectDesc*) p_desc)->m_unk0x3c), m_unk0x68(((sAIObjectDesc*) p_desc)->m_unk0x40),
	  m_unk0x6c(((sAIObjectDesc*) p_desc)->m_unk0x40), m_unk0x70(0), m_unk0x74(((sAIObjectDesc*) p_desc)->m_unk0x50),
	  m_unk0x78(((sAIObjectDesc*) p_desc)->m_unk0x54), m_unk0x7c(((sAIObjectDesc*) p_desc)->m_unk0x58), m_unk0x80(1),
	  m_unk0x84(0), m_unk0x88(0), m_unk0x8c(0), m_unk0xa8((cObject*) ((sAIObjectDesc*) p_desc)->m_unk0x48), m_unk0xac(0),
	  m_unk0xd8(0), m_unk0xf4(0), m_unk0xf6(2), m_unk0x110(0), m_unk0x120(0), m_unk0x124(0), m_unk0x128(1.0f), m_unk0x130(0.0f, 0.0f, 0.0f),
	  m_unk0x13c(Vector(0.0f, 0.0f, 0.0f), 1.0f), m_unk0x14c(0.0f, 0.0f, 0.0f), m_unk0x158(Vector(0.0f, 0.0f, 0.0f), 1.0f),
	  m_unk0x190(0.0f), m_unk0x194(0.0f), m_unk0x198(0.0f), m_unk0x1b4(-1), m_unk0x1bc(1), m_unk0x1c0(0), m_unk0x1c4(-1),
	  m_unk0x1ec(0), m_unk0x1f0(0)
{
	m_unk0x13c.Normalise();
	m_unk0x60 = (m_unk0x58 + 8) * 0x80;
	m_unk0x90 = "cINVALIDAIObject";
	for (int i = 0; i < 6; i++) {
		m_unk0x1d0[i] = 0;
	}
}
// FUNCTION: LEGORACERS2 0x448750
void sUnk0x448750::SetAxis(int p_index, float p_value)
{
	if (p_value < -1.0f) {
		p_value = -1.0f;
	}
	else if (p_value > 1.0f) {
		p_value = 1.0f;
	}
	(&m_dx)[p_index] = (unsigned char) (int) (p_value * 127.0f);
}

// FUNCTION: LEGORACERS2 0x4487a0
int cLegoRacer::GetObjectSize()
{
	return sizeof(*this);
}

// FUNCTION: LEGORACERS2 0x4487b0
cLegoRacer* FUN_004487b0(int p_player)
{
	char* slot = (char*) FUN_inline_AIGame() + p_player * 0x344 + 0x4c;
	char name[24];
	sprintf(name, "Player %d", p_player);
	cObject* player = 0;
	if (AT(int, slot, 0x10) != -1) {
		player = FUN_inline_AIPlayers()[AT(int, slot, 0x10)];
	}
	sAIObjectDesc* desc = (sAIObjectDesc*) g_unk0x554508[AT(int, slot, 0)];
	String24 objName(name);
	((sObjectDesc*) desc)->m_name = objName;
	desc->m_unk0x48 = player;
	desc->m_unk0x40 = AT(int, slot, 0xc);
	desc->m_unk0x3c = AT(int, slot, 8);
	desc->m_unk0x34 = AT(int, slot, 0);
	desc->m_unk0x38 = AT(int, slot, 4);
	desc->m_unk0x44 = AT(int, slot, 0x18);
	desc->m_unk0x4c = AT(int, slot, 0x1c);
	*(int*) &desc->m_unk0x50 = AT(int, slot, 0x338);
	*(int*) &desc->m_unk0x54 = AT(int, slot, 0x33c);
	*(int*) &desc->m_unk0x58 = AT(int, slot, 0x340);
	cLegoRacer* object;
	switch (desc->m_unk0x3c) {
	case 1:
	case 3:
	case 5:
	case 6:
		object = new cAIObject0x4472c0((sObjectDesc*) desc);
		break;
	case 2:
		object = new cLegoMechRacer((sObjectDesc*) desc);
		break;
	case 4:
		object = new cLegoBergRacer((sObjectDesc*) desc);
		break;
	default:
		object = 0;
		break;
	}
	object->m_unk0x11c = 0;
	if (desc->m_unk0x44 != 0) {
		cRacerGhostCar* replay = new cRacerGhostCar(desc->m_unk0x44);
		object->m_unk0x11c = replay;
		if (replay != 0) {
			AT(int, object, 0x114) = replay->m_unk0x46534;
			AT(int, object, 0x118) = replay->m_unk0x46530;
			if ((desc->m_unk0x44 & 0x18) == 0x10) {
				int value = AT(int, FUN_inline_AIGame()->m_unk0x28[desc->m_unk0x44 & 3], 0x60);
				AT(int, object, 0x60) = value;
				AT(float, object, 0x70) = 1.0f;
			}
		}
	}
	object->InitialiseObject();
	return object;
}

// One player's set-up record in the game state (0x344 bytes from +0x4c, indexed by the player number at 0x58).
struct sAIPlayerSetup {
	char m_unk0x00[0x08];
	int m_unk0x08; // 0x08
	int m_unk0x0c; // 0x0c
	char m_unk0x10[0x14 - 0x10];
	int m_unk0x14; // 0x14 start position
	char m_unk0x18[0x20 - 0x18];
	int m_unk0x20; // 0x20 settings row
	char m_unk0x24[0x30 - 0x24];
	struct sRow {
		char m_unk0x00[0x0c];
		int m_unk0x0c; // 0x0c
		int m_unk0x10; // 0x10
	} m_rows[(0x314 - 0x30) / 0x14]; // 0x30
	char m_unk0x314[0x344 - 0x314];  // 0x314
};

// Two bytes and a word, built in place (the original constructs a temporary and copies it as a dword).
struct sAIButtonState {
	sAIButtonState(unsigned char p_a, unsigned char p_b, short p_c)
	{
		m_c = p_c;
		m_a = p_a;
		m_b = p_b;
	}
	unsigned char m_a;
	unsigned char m_b;
	short m_c;
};

inline void FUN_inline_SetQuat(Quaternion* p_quat, Vector p_v, float p_w)
{
	p_quat->m_x = p_v.m_x;
	p_quat->m_y = p_v.m_y;
	p_quat->m_z = p_v.m_z;
	p_quat->m_w = p_w;
}

// The 16-byte record at +0xb4 / +0xc8 with its clear as a member: through the record's own `this` the four
// stores schedule as the original's in 0x448980; written flat they do not. File-local (not on sAIAnalog in
// the header) because the header form cost three unrelated 100% functions their exact match (cx19).
struct sAIAnalogC : sAIAnalog {
	void FUN_inline_Clear()
	{
		m_unk0x0c = 0;
		m_unk0x08 = 0;
		m_unk0x04 = 0;
		m_unk0x00 = 0;
	}
};

// FUNCTION: LEGORACERS2 0x448980
void cLegoRacer::InitialiseObject()
{
	if ((m_flags & 0x800000) == 0) {
		m_unk0x88 = 0;
		if (g_unk0x554450 == 4) {
			m_unk0x88 = FUN_inline_AIMode()->m_unk0x68;
		}
		else if (g_unk0x554450 == 5) {
			m_unk0x88 = (cAIManager*) FUN_004a37f0(&String24("AI Supervisor Battle"), 1, 0);
		}
		else if (g_unk0x554450 == 6) {
			m_unk0x88 = (cAIManager*) FUN_004a37f0(&String24("AI Supervisor Bonus"), 1, 0);
		}
		else if (g_unk0x554450 == 3) {
			m_unk0x88 = (cAIManager*) FUN_004a37f0(&String24("AI Supervisor Explore"), 0, 0);
			if (m_unk0x88 == 0) {
				m_unk0x88 = (cAIManager*) FUN_004a37f0(&String24("AI Supervisor Foyer"), 1, 0);
			}
		}
		((cAIRegistry*) &g_unk0x5543f8)->AssignController(this);
		cController* record = gpControlInterface->GetController(this, 0, 0, 1);
		if (record) {
			cAIDevice* device = (cAIDevice*) record->GetRealDevice();
			if (device) {
				device->VTable0x18(1);
			}
		}
		if (FUN_inline_AIModeHolder()->m_unk0x5c != 3) {
			gpNetworkManager->VTable0x6c(m_unk0x5c, gpControlInterface->GetController(this, 0, 0, 1));
		}
		if (m_unk0x88 != 0) {
			m_unk0x8c = m_unk0x88->RegisterObject(m_unk0x1e8, m_unk0x90, 1);
		}
		LoadSounds();
		InitialiseShield();
	}
	cObject::InitialiseObject();
	m_unk0x1a8 = 0.0f;
	m_unk0x1ac = 0.0f;
	m_unk0x1b0 = 1.0f;
	ResetForcedTexture();
	ResetForcedMaterial();
	if (m_unk0x88 != 0) {
		m_unk0x8c->InitialiseObject();
		unsigned int& flags = m_unk0x8c->m_flags;
		flags = flags | 0x400000;
		m_unk0x88->FUN_00489970(m_unk0x1e8, 1);
	}
	if (m_unk0xa8 != 0) {
		AT(int, m_unk0xa8, 0x180) = (int) m_unk0x1e8;
	}
	int idx = m_unk0x58;
	m_unk0xd8 = 0;
	m_unk0x12c = 90.0f;
	m_unk0x124 = 0;
	sAIPlayerSetup* setup = &((sAIPlayerSetup*) ((char*) FUN_inline_AIGame() + 0x4c))[idx];
	m_unk0x64 = setup->m_unk0x08;
	SetRacerControl(setup->m_unk0x0c);
	m_unk0x6c = setup->m_unk0x0c;
	m_unk0xe4.m_unk0x04 = 0;
	m_unk0xe4.m_unk0x00 = 1.0f;
	m_unk0xe4.m_unk0x08 = 0;
	unsigned char zero = (unsigned char) FUN_inline_FloatToInt(0.0f);
	m_unk0xe4.m_unk0x0c = zero;
	m_unk0xe4.m_unk0x0d = zero;
	m_unk0xe4.m_unk0x0e = zero;
	m_unk0xe4.m_unk0x0f = zero;
	m_unk0xf4 = 0;
	m_unk0x110 = 0;
	AF(cAITilt, 0xf8).FUN_0044cb90();
	AF(cLegoRacer*, 0x100) = this;
	AF(int, 0x190) = 0;
	m_unk0x128 = 1.0f;
	AF(int, 0x194) = 0;
	AF(int, 0x198) = 0;
	AF(int, 0x19c) = 0;
	AF(int, 0x1a0) = 0;
	AF(int, 0x1a4) = 0;
	if (m_unk0x68 != 4) {
		m_unk0x70 = 0;
	}
	m_unk0x80 = 1;
	AF(sAIButtonState, 0xb0) = sAIButtonState(0, 0, 0);
	AF(sAIButtonState, 0xc4) = sAIButtonState(0, 0, 0);
	AF(sAIAnalogC, 0xb4).FUN_inline_Clear();
	AF(sAIAnalogC, 0xc8).FUN_inline_Clear();
	AF(Vector, 0x130) = FUN_inline_Vec3(0.0f, 0.0f, 0.0f);
	(Quaternion&) m_unk0x13c = sAIQuat(Vector(0.0f, 0.0f, 0.0f), 1.0f);
	int mode = g_unk0x554450;
	if (mode == 4) {
		FreezePlayer(1);
	}
	if (mode != 3) {
		char name[24];
		if (g_unk0x554450 == 4) {
			sprintf(name, "Track %d Pos %d", FUN_inline_AIGame()->m_unk0x10, setup->m_unk0x14);
		}
		else if (g_unk0x554450 == 5) {
			sprintf(name, "Battle Pos %d", setup->m_unk0x14);
		}
		else if (m_unk0x58 == 0) {
			sprintf(name, "Bonus Start");
		}
		else {
			sprintf(name, "Guard Pos %i", m_unk0x58);
		}
		if (FUN_004b4a60("/startpos") != 0) {
			GetForceFeedbackDevice("/startpos", name, 0x17);
		}
		cObject* start = FUN_004a37f0(&String24(name), 1, 0);
		Vector position = *(Vector*) ((char*) start + 0x58);
		if (m_unk0x64 == 2) {
			position.m_y = position.m_y + 10.0f;
		}
		SetPosition(&position, 1);
		SetOrientation((Quaternion*) ((char*) start + 100), 1);
		if (mode == 4) {
			cGeneralMobile* driver = (cGeneralMobile*) m_unk0x1e8;
			m_unk0x120 = (sAIState*) FUN_inline_AIMode()->m_unk0x64->RegisterObject(driver, 1);
		}
	}
	else {
		SetRacerControl(1);
		if (m_unk0xa8 != 0) {
			m_unk0xac = 1;
		}
		FreezePlayer(0);
	}
	sAIPlayerSetup::sRow* row = &setup->m_rows[setup->m_unk0x20];
	g_unk0x554498->FindSeatPosition(row->m_unk0x0c, row->m_unk0x10, setup->m_unk0x314, 0);
	AF(Vector, 0x180) = FUN_inline_Vec3(0.0f, 200.0f, 0.0f);
	m_unk0x1c0 = 0;
	m_unk0x1bc = 1;
	g_unk0x56ec44 = 0.0f;
	g_unk0x56ec48 = 0.0f;
	g_unk0x56ec4c = 0;
	if (m_unk0x11c != 0) {
		m_unk0x11c->ResetGhostCar((sAIReplayTarget*) this);
	}
	if (m_unk0x68 != 1) {
		AF(int, 0x1f0) = 0;
		return;
	}
	cController* record = gpControlInterface->GetController(this, 0, 0, 1);
	if (record == 0) {
		AF(int, 0x1f0) = 0;
		return;
	}
	cAIDevice* device = (cAIDevice*) record->GetRealDevice();
	if (device == 0) {
		AF(int, 0x1f0) = 0;
		return;
	}
	AF(cAIDevice*, 0x1f0) = device->VTable0x24() ? device : 0;
}

// FUNCTION: LEGORACERS2 0x448f40
void cLegoRacer::ShutDownObject()
{
	if (m_unk0x8c) {
		m_unk0x8c->ShutDownObject();
	}
	ShutdownShield();
	cObject::ShutDownObject();
	RemoveSounds();
	cController* record = gpControlInterface->GetController(this, 0, 0, 1);
	if (record) {
		cAIDevice* device = (cAIDevice*) record->GetRealDevice();
		if (device) {
			device->VTable0x44();
			device->VTable0x18(0);
		}
	}
	((cAIRegistry*) &g_unk0x5543f8)->UnassignController(this);
	if (m_unk0x8c) {
		delete m_unk0x8c;
	}
}

// FUNCTION: LEGORACERS2 0x448fc0
int cLegoRacer::UpdateObject(float p_time)
{
	int i;
	if (m_unk0x68 != 1 && m_unk0x68 != 3) {
		if (m_unk0x6c == 1) {
			sAIInputRec state;
			gpControlInterface->ReadController(this, (sControllerState*) &state, 0, 1);
			AF(sAIAnalog, 0xb4).CalculateEdgeValues((sAIInput*) &state);
			AF(int, 0xb0) = *(int*) &state;
		}
		else {
			AF(int, 0xc0) = 0;
			AF(int, 0xbc) = 0;
			AF(int, 0xb8) = 0;
			AF(int, 0xb4) = 0;
			sAIInputRec state;
			AF(int, 0xb0) = *(int*) &state;
		}
	}
	else {
		sAIInputRec state;
		gpControlInterface->ReadController(this, (sControllerState*) &state, 0, 0);
		AF(sAIAnalog, 0xb4).CalculateEdgeValues((sAIInput*) &state);
		AF(int, 0xb0) = *(int*) &state;
	}
	int mode = m_unk0x68;
	if (mode != 1 && mode != 3 && mode != 4) {
		sAIInputRec state;
		cAIEntity* entity = m_unk0x88->GetAIObject(m_unk0x1e8);
		*(int*) &state = AT(int, entity, 0x5c);
		AF(sAIAnalog, 0xc8).CalculateEdgeValues((sAIInput*) &state);
		AF(int, 0xc4) = *(int*) &state;
	}
	else {
		AF(int, 0xd4) = 0;
		AF(int, 0xd0) = 0;
		AF(int, 0xcc) = 0;
		AF(int, 0xc8) = 0;
		sAIInputRec state;
		AF(int, 0xc4) = *(int*) &state;
		cRacerGhostCar* replay = m_unk0x11c;
		if (replay != 0) {
			if (replay->m_unk0x46530 == 2) {
				if (replay->m_unk0x00 == 1) {
					replay->OverlayGhostDataForFrame((sAIReplayTarget*) this);
					SetPosition(&m_unk0x11c->m_unk0x46514, 1);
					SetOrientation(&m_unk0x11c->m_unk0x46520, 1);
				}
			}
			else {
				Vector* position = GetPosition();
				m_unk0x11c->m_unk0x46514 = *position;
				Quaternion* rotation = GetOrientation();
				m_unk0x11c->m_unk0x46520 = *rotation;
				m_unk0x11c->GenerateGhostDataForFrame();
				unsigned int flags = m_unk0x120->m_unk0x38;
				if ((flags & 4) != 0) {
					// char copy + if/else (as 0x410d70): keeps the original's `movsx; and 8; shr 3`
					char c = flags;
					int lap;
					if (c & 8) {
						lap = 1;
					}
					else {
						lap = 0;
					}
					m_unk0x11c->GhostLapChecker(lap);
				}
			}
		}
	}
	UpdateShield();
	AF(cAITilt, 0xf8).Update();
	CheckRage(p_time);
	if (m_unk0x19c > 0.0f) {
		m_unk0x19c = m_unk0x19c - p_time;
		if (m_unk0x19c < 0.0f) {
			AF(int, 0x19c) = 0;
			m_unk0xd8 = m_unk0xd8 & 0xfffffffd;
		}
	}
	if (m_unk0x1a0 > 0.0f) {
		m_unk0x1a0 = m_unk0x1a0 - p_time;
		if (m_unk0x1a0 < 0.0f) {
			AF(int, 0x1a0) = 0;
		}
	}
	if (m_unk0x1a4 > 0.0f) {
		m_unk0x1a4 = m_unk0x1a4 - p_time;
		if (m_unk0x1a4 < 0.0f) {
			AF(int, 0x1a4) = 0;
		}
	}
	if (AF(float, 0x110) > 0.0f) {
		AF(float, 0x110) -= p_time * 0.4f;
		if (AF(float, 0x110) < 0.0f) {
			m_unk0x110 = 0;
		}
	}
	unsigned int flags;
	if (m_unk0x68 == 1 && (GetControlData(0)->m_flags & 0x40) != 0) {
		flags = m_unk0xd8 | 0x100;
	}
	else {
		flags = m_unk0xd8 & 0xfffffeff;
	}
	m_unk0xd8 = flags;
	if (g_unk0x56ec44 > 0.0f && this == g_unk0x56ec4c) {
		g_unk0x56ec44 = g_unk0x56ec44 - p_time;
		if (g_unk0x56ec44 <= 0.0f) {
			g_unk0x56ec44 = 0.0f;
			cPS2SoundInterface* sound = FUN_004af2f0(1);
			sound->VTable0x68(g_unk0x56ec48, g_unk0x56ec48);
			g_unk0x56ec48 = 0.0f;
			g_unk0x56ec4c = 0;
		}
	}
	unsigned int bits;
	if (m_unk0x120 != 0 && ((bits = m_unk0x120->m_unk0x38) & 1) != 0) {
		char c = bits;
		int bit2;
		if (c & 4) {
			bit2 = 1;
		}
		else {
			bit2 = 0;
		}
		cCarAICar* car = (cCarAICar*) m_unk0x1e8;
		cCarAIObject* ai = (cCarAIObject*) m_unk0x88->GetAIObject(car);
		Quaternion* rotation = ((cCarAICar*) m_unk0x1e8)->m_body.VTable0x1c();
		Vector* position = car->m_body.VTable0x14();
		AT(Vector, ai, 0x21c) = *position;
		AT(Quaternion, ai, 0x228) = *rotation;
		sCarAITrack** track = &ai->m_unk0x68;
		if (*track != 0) {
			ai->m_unk0x270 = (int) *track;
			ai->m_unk0x274 = ai->m_unk0x6c;
			((cAISupervisor*) ai->m_unk0x60)->FindWhereIAm((cAISection**) track, &ai->m_unk0x6c, (float*) ai->m_unk0x58->m_body.VTable0x14());
			Matrix* matrix = ai->m_unk0x58->m_body.VTable0x18();
			int index = ai->m_unk0x6c;
			sCarAITrack* t = *track;
			Vector forward = FUN_inline_Vec3(matrix->m_m[0][2], matrix->m_m[1][2], matrix->m_m[2][2]);
			if (forward.FUN_inline_Dot(t->m_nodes[index].m_dir) < 0.9f) {
				Vector none;
				Vector up;
				up.m_x = 0.0f;
				up.m_y = 1.0f;
				up.m_z = 0.0f;
				none.m_x = 0.0f;
				none.m_y = 0.0f;
				none.m_z = 0.0f;
				AT(Vector, ai, 0x21c) = t->m_nodes[index].m_pos;
				AT(float, ai, 0x220) = AT(float, ai, 0x220) + 0.5f;
				AT(Quaternion, ai, 0x228).CreateLineOfSightOri(t->m_nodes[index].m_dir, none, up, 0);
			}
		}
		AT(int, ai, 0x238) = 0;
		AT(int, ai, 0x218) = 1;
		// One PlaySound call (PS2: a single call after an `s0 != -1` test). c2 threads the -1 test on every edge
		// where `sound` is a constant (THREAD-1), so each arm reaches the call directly and the 20-byte
		// call + epilogue tail is copied into each arm (TAIL-DUP); the 2/3 arms are if/else of constants so the
		// threading sees them before c2 if-converts them to `setne; add 2` (a `(x != 1) + 2` keeps the -1 test).
		int sound = -1;
		if (m_unk0x68 != 1) {
			if (m_unk0x6c == 1 && m_unk0x120->m_unk0x2c > m_unk0x120->m_unk0x30 && bit2 != 0) {
				if (m_unk0x120->m_unk0x3c == 1) {
					sound = 2;
				}
				else {
					sound = 3;
				}
			}
		}
		else {
			if (bit2 != 0) {
				sAIState* progress = m_unk0x120;
				if (progress->m_unk0x2c == progress->m_unk0x30) {
					sound = 1;
				}
				else if (m_unk0x120->m_unk0x2c > m_unk0x120->m_unk0x30) {
					if (m_unk0x120->m_unk0x3c == 1) {
						sound = 2;
					}
					else {
						sound = 3;
					}
				}
			}
			if (sound == -1 && (m_unk0x120->m_unk0x38 & 2) == 0) {
				sound = 0;
			}
		}
		if (sound != -1) {
			FUN_0044abd0(sound);
		}
	}
	return 1;
}

// FUNCTION: LEGORACERS2 0x449640
void cLegoRacer::SetRacerControl(int p_mode)
{
	if (m_unk0x68 != 2 && p_mode == 2) {
		cAIDriver* driver = (cAIDriver*) m_unk0x88->GetAIObject(m_unk0x1e8);
		driver->VTable0x58();
	}
	m_unk0x68 = p_mode;
	if (g_unk0x554450 != 3) {
		m_unk0x88->FUN_00489970(m_unk0x1e8, 0);
	}
}

// FUNCTION: LEGORACERS2 0x4496a0
void cLegoRacer::FreezePlayer(int p_flag)
{
	if (p_flag) {
		KillPlayerMotion();
	}
	VTable0x7c(p_flag);
	StopPlayerMoving(p_flag);
}

// FUNCTION: LEGORACERS2 0x4496d0
void cLegoRacer::ChangeCurrentMobile(cGeneralMobile* p_a, cGeneralMobile* p_b)
{
	if (g_unk0x554450 != 3) {
		m_unk0x88->ChangeRegisteredObject(p_a, p_b);
		if (g_unk0x554450 == 4) {
			FUN_inline_AIMode()->m_unk0x64->ChangeRegisteredObject(p_a, p_b);
		}
	}
	m_unk0x1e8 = p_b;
}

// FUNCTION: LEGORACERS2 0x449730
void cLegoRacer::StartSequenceInitiated()
{
	cAIDriver* driver = (cAIDriver*) m_unk0x88->GetAIObject(m_unk0x1e8);
	driver->VTable0x5c();
}

static inline float FUN_inline_AIAbsBits(float p_x)
{
	unsigned int bits = *(unsigned int*) &p_x & 0x7fffffff;
	return *(float*) &bits;
}
// Float square root (PS2 symbols: an inline `SquareRoot(float)` applied to `Vector::GetLengthSquared()` twice in
// the twin of 0x449750). The by-value float parameter is the rounding point of the squared length (cx19).
inline float FUN_inline_SquareRoot(float p_x)
{
	return (float) sqrt(p_x);
}
inline float FUN_inline_AILen3d(double p_x, double p_y, double p_z)
{
	return (float) sqrt((p_x * p_x + p_y * p_y) + p_z * p_z);
}

// FUNCTION: LEGORACERS2 0x449750
int cLegoRacer::ProcessNormalRacerCamera(cCamera* p_camera, int* p_result, float p_distance, float p_height)
{
	if (cCinematicDirector::Instance()->GetViewportState(m_unk0x58) == 1) {
		return 0;
	}
	float raise;		// also the sideways offset below: one variable in the original (res5, ilsolve E1)
	// The car (m_unk0x1e8) is re-read at every use in the original.
	if ((FUN_inline_AIView()->m_unk0x17c->m_unk0x178 & 0x400) != 0) {
		Vector position = *((cCarAICar*) m_unk0x1e8)->m_body.VTable0x14();
		cReverbAreaManager* reverb = g_unk0x5544bc;
		int blocked = (int) reverb->GetReverbArea(&position);
		int cond = (blocked == 0 && !(bool) (m_unk0xd8 & 4)) ? 1 : 0;
		if (cond != m_unk0x1bc) {
			if (++m_unk0x1c0 >= 5) {
				m_unk0x1c0 = 0;
				m_unk0x1bc = m_unk0x1bc == 0;
				m_unk0xac = 1;
			}
		}
		else if (0 < m_unk0x1c0) {
			m_unk0x1c0 = m_unk0x1c0 - 1;
		}
		if (m_unk0x1bc != 0) {
			Vector dir;
			dir.m_x = -1.0f;
			dir.m_y = 0.0f;
			dir.m_z = 0.0f;
			if (FUN_inline_AIGame()->m_unk0x08 != 4 && FUN_inline_AIGame()->m_unk0x08 != 3) {
				int track = FUN_inline_AIGame()->m_unk0x0c;
				if (track == 3) {
					dir.m_x = 1.0f;
				}
				else if (track == 1 || track == 2 || track == 4) {
					dir.m_x = 0.0f;
					dir.m_z = 1.0f;
				}
			}
			Vector target = position;
			Vector* vel = &((cCarAICar*) m_unk0x1e8)->m_unk0x118;
			p_distance = (((float) sqrt(vel->FUN_00431ef0(*vel)) * g_mpsToMph) * 0.4f) + 24.0f;
			if (FUN_inline_AIGame()->m_unk0x0c == 2 && p_distance > 32.0f) {
				p_distance = 32.0f;
			}
			target.m_y = target.m_y + p_distance;
			p_camera->PointAtThereFromHere(target, position, dir);
			Matrix* matrix = ((cCarAICar*) m_unk0x1e8)->m_body.VTable0x18();
			Vector right;
			right.FUN_inline_Set(matrix->m_m[0][0], matrix->m_m[1][0], matrix->m_m[2][0]);
			raise = (right.m_z * p_distance) * 0.5f;
			right.m_x = (right.m_x * p_distance) * 0.66666f;
			if (FUN_inline_AIGame()->m_unk0x00 == 1) {
				raise = raise * 0.5f;
				right.m_x = right.m_x * 0.5f;
			}
			if ((m_unk0xd8 & 0x100) == 0) {
				target.m_x = target.m_x - raise;
				target.m_z = target.m_z + right.m_x;
			}
			else {
				target.m_x = target.m_x + raise;
				target.m_z = target.m_z - right.m_x;
			}
			if (m_unk0xac != 0) {
				m_unk0xac = 0;
			}
			else {
				target *= 0.1f;
				AF(Vector, 0x180) *= 0.9f;
				target += AF(Vector, 0x180);
			}
			cMobilePhysics* body = (cMobilePhysics*) ((char*) p_camera + 0x58);
			body->SetPos(&target);
			Vector* prev = &AF(Vector, 0x180);
			*prev = target;
			*prev = *body->GetPos();
			Vector* delta = &AF(Vector, 0x168);
			*delta = target;
			*delta -= position;
			*p_result = 1;
			return 1;
		}
	}
	if (FUN_inline_AIGame()->m_unk0x00 == 1) {
		p_height = p_height * 0.7f;
	}
	switch (g_unk0x554450) {
	case 4:
		if (FUN_inline_AIMode()->m_unk0x58 < 2) {
			p_distance = p_distance * 1.5f;
			p_height = 0.0f;
		}
		break;
	case 5:
		if (FUN_inline_AIBattle()->m_unk0x58 < 3) {
			p_distance = p_distance * 1.5f;
			p_height = 0.0f;
		}
		break;
	}
	Vector pos = *((cCarAICar*) m_unk0x1e8)->m_body.VTable0x14();
	Matrix* matrix = ((cCarAICar*) m_unk0x1e8)->m_body.VTable0x18();
	Vector forward;
	forward.FUN_inline_Set(matrix->m_m[0][2], matrix->m_m[1][2], matrix->m_m[2][2]);
	Vector up;
	up.FUN_inline_Set(matrix->m_m[0][1], matrix->m_m[1][1], matrix->m_m[2][1]);
	Vector lift;
	lift.m_x = 0.0f;
	lift.m_y = 1.0f;
	lift.m_z = 0.0f;
	if ((m_unk0xd8 & 4) != 0) {
		float s = AF(float, 0xfc);
		if (s == 1.0f) {
			lift = up;
		}
		else {
			lift *= 1.0f - s;
			lift.m_x = up.m_x * s + lift.m_x;
			lift.m_y = up.m_y * s + lift.m_y;
			lift.m_z = up.m_z * s + lift.m_z;
			lift.Normalise();
		}
	}
	if (!(FUN_inline_AIAbsBits(lift.m_x - forward.m_x) > 0.0001f) && !(FUN_inline_AIAbsBits(lift.m_y - forward.m_y) > 0.0001f)
		&& !(FUN_inline_AIAbsBits(lift.m_z - forward.m_z) > 0.0001f)) {
		forward = FUN_inline_Vec3(0.0f, 0.0f, -1.0f);
	}
	else {
		AF(Vector, 0x174) = forward;
	}
	pos.m_x = lift.m_x * 3.0f + pos.m_x;
	pos.m_y = lift.m_y * 3.0f + pos.m_y;
	pos.m_z = lift.m_z * 3.0f + pos.m_z;
	Vector* prev = &AF(Vector, 0x180);
	int snap = m_unk0xac;
	Vector current = *prev;
	raise = (p_distance * p_height) * 0.5f;
	float back = -p_distance;
	Vector want;
	want.m_x = back * forward.m_x;
	float tmp_fy = forward.m_y;
	want.m_y = tmp_fy * back;
	want.m_z = back * forward.m_z;
	want.m_x = up.m_x * raise + want.m_x;
	want.m_y = up.m_y * raise + want.m_y;
	want.m_z = up.m_z * raise + want.m_z;
	want += pos;
	Vector offset = want;
	if (snap != 0) {
		m_unk0xac = 0;
	}
	else {
		offset -= current;
		Vector* vel = &((cCarAICar*) m_unk0x1e8)->m_unk0x118;
		float blend = 0.04f;
		float along = ((forward.m_z * vel->m_z) + (forward.m_y * vel->m_y)) + (forward.m_x * vel->m_x);
		if (along < 0.0f) {
			blend = along * -0.01f;
			if (blend > 0.4f) {
				blend = 0.4f;
			}
			blend = blend + 0.04f;
		}
		offset *= blend;
		current += offset;
		Vector rel = current;
		rel -= pos;
		float length = FUN_inline_SquareRoot(rel.GetLengthSquared());
		if (length > p_distance * 1.5f) {
			rel *= (p_distance * 1.5f) / length;
		}
		current = pos;
		current += rel;
		offset = current;
	}
	want = offset;
	p_camera->PointAtThereFromHere(want, pos, lift);
	*prev = *((cMobilePhysics*) ((char*) p_camera + 0x58))->GetPos();
	if ((m_unk0xd8 & 0x100) != 0) {
		// the original overwrites want with the eye and pos with the look-at point, and the final
		// offset below is taken from the overwritten values
		want = pos;
		pos = want;
		want.m_x = lift.m_x * 3.0f + want.m_x;
		want.m_y = lift.m_y * 3.0f + want.m_y;
		want.m_z = lift.m_z * 3.0f + want.m_z;
		pos.m_x = pos.m_x - forward.m_x * 10.0f;
		pos.m_y = pos.m_y - forward.m_y * 10.0f;
		pos.m_z = pos.m_z - forward.m_z * 10.0f;
		p_camera->PointAtThereFromHere(want, pos, lift);
	}
	unsigned int cameraFlags = FUN_inline_AIView()->m_unk0x17c->m_unk0x178;
	if ((cameraFlags & 0x1000) != 0 && (cameraFlags & 0x400) == 0) {
		Vector* v = &((cCarAICar*) m_unk0x1e8)->m_unk0x118;
		float speed = (FUN_inline_AILen3d(v->m_x, v->m_y, v->m_z) * g_mpsToMph) * 0.0076923077f;
		if (1.0f < speed) {
			speed = 1.0f;
		}
		float fov = (speed * 50.0f + 90.0f) * 0.25f + AF(float, 300) * 0.75f;
		AF(float, 300) = fov;
		p_camera->m_fov = fov;
		Vector* delta = &AF(Vector, 0x168);
		*delta = want;
		*delta -= pos;
		*p_result = 1;
		return 1;
	}
	p_camera->m_fov = 90.0f;
	Vector* delta = &AF(Vector, 0x168);
	*delta = want;
	*delta -= pos;
	*p_result = 1;
	return 1;
}

// FUNCTION: LEGORACERS2 0x44a160
void cLegoRacer::UpdateRage(float p_time)
{
	p_time = p_time + m_unk0x190;
	m_unk0x190 = p_time;
	if (p_time > 1.0f) {
		m_unk0x190 = 1.0f;
		return;
	}
	if (p_time < 0.0f) {
		m_unk0x190 = 0.0f;
	}
}

// FUNCTION: LEGORACERS2 0x44a1b0
void cLegoRacer::CheckRage(float p_time)
{
	if (m_unk0x198 != 0.0f) {
		if (m_unk0x190 != 0.0f && m_unk0x194 == 0.0f) {
			if (*(int*) &m_unk0x190 == 0x3f800000) {
				m_unk0x194 = 0.5f;
			}
			else {
				m_unk0x194 = 0.25f;
			}
		}
		if (m_unk0x190 > 0.0f) {
			m_unk0x190 = m_unk0x190 - p_time * 0.2f;
			if (m_unk0x190 <= 0.0f) {
				m_unk0x190 = 0.0f;
				m_unk0x194 = 0.0f;
			}
		}
	}
	else {
		m_unk0x194 = 0.0f;
	}
	m_unk0x198 = 0.0f;
}

// FUNCTION: LEGORACERS2 0x44a280
void cLegoRacer::ProcessMessage(const String24* p_name, void* p_data)
{
	const String24* name = p_name;
	if (name->FUN_inline_Equals(&g_hitAPickup)) {
		if (m_unk0x11c == 0 || m_unk0x11c->m_unk0x46530 != 2) {
			sAIMessage message;
			message.m_unk0x00 = this;
			message.m_unk0x04 = (void*) p_data;
			FUN_inline_AIEvents()->VTable0x3c(&LRMSG_PlayerWantsWeapon, &message);
		}
	}
	if (name->FUN_inline_Equals(&LRMSG_HitRacer)) {
		if (g_unk0x554450 == 6) {
			FUN_inline_AIOverlay()->VTable0x6c();
			return;
		}
		cAIEntity* entity = FUN_inline_AIEvents()->DoesRacerHaveAWeapon(this);
		if (entity == 0) {
			return;
		}
		entity->VTable0x3c(&LRMSG_HitRacer, (void*) p_data);
		return;
	}
	if (name->FUN_inline_Equals(&g_hitAGoldenBrick)) {
		if (m_unk0x68 == 1) {
			FUN_0044abd0(4);
			g_unk0x554484->GoldenBrickCollected((cSaveTracked*) p_data);
		}
	}
	if (name->FUN_inline_Equals(&g_hitABonusVortex)) {
		if (m_unk0x68 == 1) {
			g_unk0x554484->BonusVortexActivated((cSaveTracked*) p_data);
		}
	}
	if (name->FUN_inline_Equals(&g_hitByCorkScrew)) {
		HitRacerWithWeapon(4, 255.0f, 0);
	}
	if (name->FUN_inline_Equals(&g_hitBySlizer)) {
		HitRacerWithWeapon(5, 0.0f, 0);
		((cAIDriver*) p_data)->VTable0x60();
	}
	if (name->FUN_inline_Equals(&LRMSG_HitByBloodhound)) {
		HitRacerWithWeapon(3, 170.0f, 0);
	}
	if (name->FUN_inline_Equals(&g_hitAnIceSpike)) {
		HitRacerWithWeapon(9, 200.0f, 0);
	}
	if (name->FUN_inline_Equals(&g_hitABonusPickup)) {
		if (m_unk0x68 == 1) {
			FUN_inline_AIOverlay()->VTable0x68((void*) p_data);
		}
	}
}

// FUNCTION: LEGORACERS2 0x44a4c0
void cLegoRacer::BeginCutScene()
{
	int old = m_unk0xdc;
	m_unk0xdc = 5;
	m_unk0xe0 = old;
}

// FUNCTION: LEGORACERS2 0x44a4e0
void cLegoRacer::EndCutScene()
{
	m_unk0xdc = m_unk0xe0;
}

// FUNCTION: LEGORACERS2 0x44a4f0
sAIInput* cLegoRacer::GetControlData(int p_flag)
{
	if (p_flag || m_unk0x68 == 1 || m_unk0x68 == 3) {
		return (sAIInput*) &m_unk0xb0;
	}
	return (sAIInput*) &m_unk0xc4;
}

// FUNCTION: LEGORACERS2 0x44a520
sAIAnalog* cLegoRacer::GetEdgeControlData(int p_flag)
{
	if (p_flag || m_unk0x68 == 1 || m_unk0x68 == 3) {
		return (sAIAnalog*) &m_unk0xb4;
	}
	return (sAIAnalog*) &m_unk0xc8;
}

// FUNCTION: LEGORACERS2 0x44a550
void cLegoRacer::SetIgnoreControllerInputs(int p_flag)
{
	if (p_flag != 0) {
		m_unk0xd8 = m_unk0xd8 | 1;
	}
	else {
		m_unk0xd8 = m_unk0xd8 & 0xfffffffe;
	}
	if (g_unk0x554450 != 3) {
		m_unk0x88->FUN_00489970(m_unk0x1e8, p_flag);
	}
}

// FUNCTION: LEGORACERS2 0x44a590
cRacerGhostCar::cRacerGhostCar(unsigned int p_flags)
{
	m_unk0x00 = 0;
	m_unk0x46530 = (p_flags >> 3) & 3;
	m_unk0x46534 = p_flags & 3;
	m_unk0x08 = 0;
	m_unk0x0c = 0;
	m_unk0x04 = 0;
}

// FUNCTION: LEGORACERS2 0x44a5c0
void cRacerGhostCar::ResetGhostCar(sAIReplayTarget* p_object)
{
	m_unk0x00 = 0;
	m_unk0x08 = 0;
	m_unk0x0c = 0;
	m_unk0x04 = 0;
	if (m_unk0x46530 == 2) {
		p_object->m_unk0x70 = 1.0f;
	}
}

// FUNCTION: LEGORACERS2 0x44a5f0
void cRacerGhostCar::OverlayGhostDataForFrame(sAIReplayTarget* p_object)
{
	unsigned int count = m_unk0x0c;
	if (count == m_unk0x04) {
		m_unk0x00 = 0;
		p_object->m_unk0x70 = 1.0f;
	}
	else {
		unsigned int step = count >= m_unk0x04 - 1 ? m_unk0x10 : 3;
		if (m_unk0x08 % step == 0) {
			Vector* position = (Vector*) ((char*) this + count * 16 + 0x14);
			m_unk0x46514 = *position;
			m_unk0x46520.FUN_004a5440(*(sPackedQuat*) ((char*) this + (count + 2) * 16));
			m_unk0x0c = m_unk0x0c + 1;
		}
		else {
			Quaternion current;
			current.FUN_004a5440(m_unk0x14[count].m_rot);
			Quaternion previous;
			previous.FUN_004a5440(m_unk0x14[m_unk0x0c - 1].m_rot);
			float t = (float) (int) (m_unk0x08 % step) / (float) (int) step;
			m_unk0x46514.LinearInterpolation(m_unk0x14[m_unk0x0c].m_pos, m_unk0x14[m_unk0x0c - 1].m_pos, t);
			m_unk0x46520.LinearInterpolatation(current, previous, t);
			p_object->m_unk0x70 = 0.75f;
		}
		m_unk0x08 = m_unk0x08 + 1;
	}
}

// FUNCTION: LEGORACERS2 0x44a710
void cRacerGhostCar::GenerateGhostDataForFrame()
{
	if (FUN_inline_AIMode()->m_unk0x58 == 2 && m_unk0x0c < 18000) {
		if (m_unk0x08 % 3 == 0) {
			m_unk0x14[m_unk0x0c].m_pos = m_unk0x46514;
			sPackedQuat* packed = &m_unk0x14[m_unk0x0c].m_rot;
			m_unk0x0c = m_unk0x0c + 1;
			packed->FUN_004a5380(m_unk0x46520);
		}
		m_unk0x08 = m_unk0x08 + 1;
	}
}

// FUNCTION: LEGORACERS2 0x44a780
void cRacerGhostCar::GhostLapChecker(int p_save)
{
	cRacerGhostCar* target;
	char* copyDestination;
	if (m_unk0x46530 == 1) {
		m_unk0x10 = m_unk0x08 % 3;
		if (m_unk0x10 == 0) {
			m_unk0x10 = 3;
		}
		target = FUN_inline_AIGame()->m_unk0x28[m_unk0x46534]->m_unk0x11c;
		if (m_unk0x0c < 18000) {
			m_unk0x04 = m_unk0x0c;
			m_unk0x14[m_unk0x0c].m_pos = m_unk0x46514;
			sPackedQuat* packed = &m_unk0x14[m_unk0x0c].m_rot;
			packed->FUN_004a5380(m_unk0x46520);
			if (p_save == 1) {
				p_save = (int) &m_unk0x14;
				copyDestination = (char*) &target->m_unk0x14;
				COPY_VARS(copyDestination, p_save, 0x46500, copyReplay);
				target->m_unk0x04 = m_unk0x04;
				target->m_unk0x10 = m_unk0x10;
			}
		}
		target->m_unk0x00 = 1;
		target->m_unk0x08 = 0;
		target->m_unk0x0c = 0;
		m_unk0x04 = 0;
		m_unk0x08 = 0;
		m_unk0x0c = 0;
	}
}

// FUNCTION: LEGORACERS2 0x44a870
int cLegoRacer::GetCinematicInterestRating()
{
	cAIEntity* entity = FUN_inline_AIEvents()->DoesRacerHaveAWeapon(this);
	if (entity != 0 && entity->m_unk0x180 == 7) {
		return 0;
	}
	if (m_unk0x19c > 0.0f) {
		return 10;
	}
	if (m_unk0x1a0 > 0.0f) {
		return 9;
	}
	if (m_unk0x198 != 0.0f) {
		return 6;
	}
	if (m_unk0x1a4 > 0.0f) {
		return 5;
	}
	if (m_unk0xdc != 2) {
		return m_unk0x120->m_unk0x3c != 1 ? 4 : 7;
	}
	return 3;
}

// FUNCTION: LEGORACERS2 0x44a920
void cLegoRacer::LoadSounds()
{
	static String24 s_names[6] = {
		String24("RacerSoundCheckPoint"), String24("RacerSoundFinalLap"),    String24("RacerSoundWin"),
		String24("RacerSoundLose"),       String24("RacerSoundGoldenBrick"), String24("RacerSoundCarBonus"),
	};
	static const char* const s_files[6] = {
		"Game Data\\sounds\\common\\Checkpt.vag",
		"Game Data\\sounds\\fanfare\\ff_flap.vag",
		"Game Data\\sounds\\fanfare\\ff_win.vag",
		"Game Data\\sounds\\fanfare\\ff_lose.vag",
		"Game Data\\sounds\\fanfare\\ff_gold.vag",
		"Game Data\\sounds\\fanfare\\ff_carbo.vag",
	};
	cPS2SoundInterface* sound = FUN_004af2f0(1);
	for (int i = 0; i < 6; i++) {
		bool silent = m_unk0x6c != 1 || (i == 4 && FUN_inline_AIGame()->m_unk0x04 == 0);
		if (silent) {
			m_unk0x1d0[i] = 0;
		}
		else {
			sFileName file(s_files[i]);
			sSoundDesc desc(s_names[i], file, m_name);
			sound->SfxAddSound(&desc, this, 0);
			cSoundVoice* voice = sound->VTable0x44(this, &s_names[i]);
			m_unk0x1d0[i] = voice;
			float volume = 0.75f;
			if (i != 0) {
				volume = 1.0f;
			}
			voice->VTable0x04(6);
			m_unk0x1d0[i]->VTable0x18(volume, volume);
			m_unk0x1d0[i]->VTable0x08(0x100);
		}
	}
}

// FUNCTION: LEGORACERS2 0x44ab90
void cLegoRacer::RemoveSounds()
{
	cPS2SoundInterface* sound = FUN_004af2f0(1);
	cSoundVoice** voice = &m_unk0x1d0[5];
	int i = 6;
	do {
		if (*voice != 0) {
			sound->VTable0x3c(*voice);
			*voice = 0;
		}
		voice--;
		i--;
	} while (i != 0);
}

// FUNCTION: LEGORACERS2 0x44abd0
void cLegoRacer::FUN_0044abd0(int p_index)
{
	cSoundVoice* voice = m_unk0x1d0[p_index];
	if (voice != 0) {
		voice->VTable0x34();
	}
	float level;
	switch (p_index) {
	case 2:
		level = k_unk0x53195c;
		break;
	case 3:
		level = k_unk0x531958;
		break;
	case 1:
		level = k_unk0x531954;
		break;
	case 4:
		level = 5.0f;
		break;
	case 5:
		level = k_unk0x531950;
		break;
	default:
		return;
	}
	if (g_unk0x56ec44 == 0.0f) {
		g_unk0x56ec44 = level;
		cPS2SoundInterface* sound = FUN_004af2f0(1);
		float left;
		sound->VTable0x6c(&left, &left);
		float volume = 0.11f;
		g_unk0x56ec48 = left;
		if (left < 0.11f) {
			volume = left;
		}
		g_unk0x56ec4c = this;
		sound->VTable0x68(volume, volume);
		return;
	}
	if (level > g_unk0x56ec44) {
		g_unk0x56ec44 = level;
		g_unk0x56ec4c = this;
	}
}

// FUNCTION: LEGORACERS2 0x44ace0
void cLegoRacer::SetForcedTexture(sAIVoiceRecord* p_record)
{
	m_unk0x1c4 = p_record->m_unk0x00;
	*(int*) &m_unk0x1c8 = *(int*) &p_record->m_unk0x04;
}

// FUNCTION: LEGORACERS2 0x44ad00
void cLegoRacer::SetForcedMaterial(int p_value)
{
	m_unk0x1cc = p_value;
}

// FUNCTION: LEGORACERS2 0x44ad10
void cLegoRacer::ResetForcedTexture()
{
	m_unk0x1c4 = -1;
	*(short*) &m_unk0x1c8 = -1;
}

// FUNCTION: LEGORACERS2 0x44ad30
void cLegoRacer::ResetForcedMaterial()
{
	m_unk0x1cc = -1;
}

// A colour value of the shield material, built as a temporary and copied as one block.

// FUNCTION: LEGORACERS2 0x44ad40
void cLegoRacer::InitialiseShield()
{
	if (CanHaveShield() == 1) {
		sMaterialInfo desc;
		desc.m_diffuse = sMaterialColourValue(0.0f, 0.0f, 0.0f, 0.0f);
		desc.m_ambient = sMaterialColourValue(0.0f, 0.0f, 0.0f, 0.0f);
		desc.m_specular = sMaterialColourValue(0.0f, 0.0f, 0.0f, 0.0f);
		desc.m_emissive = sMaterialColourValue(2.0f, 2.0f, 0.0f, 1.0f);
		desc.m_power = 0.0f;
		desc.m_unk0x44 = 0.5f;
		desc.m_unk0x48 = 1;
		desc.FUN_004c04e0("MSHIELD");
		m_unk0x1b8 = ((cRenderer*) gpRenderer)->LoadMaterial(&desc, 1);
		int texture = ((cAIRenderer*) gpRenderer)->LoadTexture("game data\\common\\textures\\shield\\shield.tga", 1, -1, 1, 1);
		m_unk0x1a8 = 0.0f;
		m_unk0x1ac = 0.0f;
		m_unk0x1b4 = texture;
		m_unk0x1b0 = 1.0f;
		return;
	}
	m_unk0x1b4 = -1;
}

// FUNCTION: LEGORACERS2 0x44ae80
void cLegoRacer::ShutdownShield()
{
	if (CanHaveShield() == 1) {
		g_renderer->UnloadTexture(m_unk0x1b4, 1);
		g_renderer->UnloadMaterial(m_unk0x1b8);
	}
}

// FUNCTION: LEGORACERS2 0x44aec0
void cLegoRacer::UpdateShield()
{
	if (m_unk0x1b4 != -1 && m_unk0x1a8 > 0.0f) {
		if (m_unk0x1ac - 0.2f < m_unk0x1a8) {
			m_unk0x1b0 = 1.0f - (m_unk0x1ac - m_unk0x1a8) * 5.0f;
		}
		else {
			float limit = m_unk0x1ac - 2.0f;
			if (limit < m_unk0x1a8) {
				m_unk0x1b0 = 0.0f;
			}
			else {
				m_unk0x1b0 = (limit - m_unk0x1a8) / limit;
			}
		}
		g_unk0x5543f8.SetShieldAnimator(m_unk0x48, m_unk0x1b0);
		m_unk0x1a8 = m_unk0x1a8 - g_unk0x5790d0;
		if (m_unk0x1a8 < 0.0f) {
			m_unk0x1a8 = 0.0f;
			ResetForcedTexture();
			ResetForcedMaterial();
		}
	}
}

// FUNCTION: LEGORACERS2 0x44afb0
void cLegoRacer::TriggerShield(float p_unused)
{
	if (m_unk0x1b4 != -1 && FUN_inline_AIGame()->m_unk0x04 != 0) {
		if (m_unk0x64 != 2) {
			cStoryManager* save = g_unk0x554484;
			if (save->m_medals.HasCarUpgrade(1) == 0) {
				return;
			}
		}
		if (m_unk0x1a8 <= 0.0f) {
			sAIVoiceRecord record;
			record.m_unk0x04 = (short) m_unk0x1b4;
			record.m_unk0x00 = 1;
			record.m_unk0x06 = 0;
			record.m_unk0x07 = 0;
			SetForcedTexture(&record);
			SetForcedMaterial(m_unk0x1b8);
			UpdateShield();
			m_unk0x1a8 = 2.5f;
			m_unk0x1ac = 2.5f;
		}
	}
}

// FUNCTION: LEGORACERS2 0x44b060
int cLegoRacer::CanHaveShield()
{
	if (FUN_inline_AIGame()->m_unk0x04 != 0) {
		if (m_unk0x64 == 2) {
			return 1;
		}
		if (m_unk0x78 > 0.0f) {
			return 1;
		}
	}
	return 0;
}

// FUNCTION: LEGORACERS2 0x44b0a0
int __fastcall IsStealthy(cLegoRacer* p_object)
{
	cAIEntity* entity = FUN_inline_AIEvents()->DoesRacerHaveAWeapon(p_object);
	if (entity == 0) {
		return 0;
	}
	if (entity->m_unk0x180 != 7) {
		return 0;
	}
	return entity->m_unk0x184 == 5;
}

// 90.0f that bonusai.cpp reads from memory (0x531938, this unit's .rdata; defined after any use here).
extern const float g_unk0x531938;
const float g_unk0x531938 = 90.0f;
