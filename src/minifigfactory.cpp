#include "speedconv.h"
#include "minifigfactory.h"

#include "gamestatics.h"
#include "chardb.h"

// Static initialisers: 0x43c3a0/0x43c3b0 (2 pi, maths.h), 0x43c3c0/0x43c3d0, 0x43c3e0/0x43c3f0,
// 0x43c410/0x43c420 (gamestatics.h), 0x43c440/0x43c450 (g_unk0x56cc30), 0x43c580/0x43c590 (factory).

// Parameters of a cLegoMiniFig in its object description (overlaying sPlacementDesc).
struct sMiniFigParams {
	int m_character; // 0x34 index into g_unk0x541f10
	Vector m_unk0x38; // 0x38
	Quaternion m_unk0x44; // 0x44
};

// GLOBAL: LEGORACERS2 0x541f10
char* g_unk0x541f10[] = {
	"alexis sanister",
	"rocket racer",
	"postman",
	"fireman",
	"policeman",
	"doctor",
	"nurse",
	"fisherman",
	"workman1",
	"workman2",
	"workman3",
	"lighthouse keeper",
	"Jan",
	"Gillian",
	"Suzie",
	"Steve",
	"generic male1",
	"generic male2",
	"generic male3",
	"generic female1",
	"generic female2",
	"generic female3",
	"coastguard",
	"bb",
	"doc",
	"foreman",
	"eskimo1",
	"eskimo2",
	"ross",
	"crystal",
	"arctic doc",
	"cosmo",
	"sparky",
	"slyboots",
	"achu",
	"tribesman1",
	"tribesman2",
	"alexis sanister",
	"mike",
	"professor",
	"johnny thunder",
	"pippin",
	"altair",
	"antares",
	"cassiopeia",
	"rigel",
	"scientist",
	"vega",
	"beige racer",
	"green racer",
	"halloween",
	"lightor",
	"warrior",
	"xmas1",
	"xmas2",
};

// GLOBAL: LEGORACERS2 0x56cc30
sMiniFigDesc g_unk0x56cc30(0, 6, 0, 0, 0, NoName);

// FUNCTION: LEGORACERS2 0x43c470
cObject* cRegisterMiniFig::MakeGameObj(int p_unused, void* p_desc)
{
	int result;
	cBodypartManager* db = gTheGameManager.m_pBodypartManager;
	char* name = g_unk0x541f10[((sMiniFigParams*) &((sObjectDesc*) p_desc)->m_placement)->m_character];

	unsigned char layer = ((sObjectDesc*) p_desc)->m_flags.LayerNumber;
	g_unk0x56cc30.m_flags.LayerNumber = layer;
	g_unk0x56cc30.m_unk0x4c = FUN_inline_NameData(((sObjectDesc*) p_desc)->m_name);
	g_unk0x56cc30.m_unk0x3c = db->GetHeadID(name, result);
	g_unk0x56cc30.m_unk0x44 = db->GetTorsoID(name, result);

	if (result == 0) {
		g_unk0x56cc30.m_unk0x40 = g_unk0x56cc30.m_unk0x3c;
		g_unk0x56cc30.m_unk0x48 = db->GetLegsID(name);
	}
	else {
		g_unk0x56cc30.m_unk0x40 = result == 1 ? -1 : -2;
	}

	cLegoMiniFig* fig = new cLegoMiniFig(g_unk0x56cc30);
	sMiniFigParams* params = (sMiniFigParams*) &((sObjectDesc*) p_desc)->m_placement;
	(Vector&) fig->m_unk0xbc = params->m_unk0x38;
	(Quaternion&) fig->m_unk0xc8 = params->m_unk0x44;
	return fig;
}

// GLOBAL: LEGORACERS2 0x56ccb0
cRegisterMiniFig g_miniFigFactory = cRegisterMiniFig("cMiniFig");

// GLOBAL: LEGORACERS2 0x541fec
cObjectFactory* g_unk0x541fec = &g_miniFigFactory;
