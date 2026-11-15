# aud1b - order audit of the 40-70% band (35 functions from notes/aud1_flagged.txt)

Class A = tool false positive (base register / mis-alignment / branch-arm or switch-case layout / struct copy scheduling).
Class B = real order difference, harmless (crossed call is a pure getter, singleton getter, rng step on a different object, ctor of a local).
Class C = real hazard (fixed).

| addr | function | what moved | original order | class | action | score |
|---|---|---|---|---|---|---|
| 0x409950 | cGameManager::FUN_00409950 | `m_unk0xa4->m_unk0x80` receiver loaded AFTER `m_unk0x8c->FUN_00411760()` | receiver loaded first, then the arg call | C (call could in theory write the member; same shape as the 0x4095e0 fix) | local `effects` before the call | 62.9 -> 63.1 |
| 0x41a340 | cMenuSlider::FUN_0041a340 | sprite[x] loads | same call sequence, alignment shift | A | none | - |
| 0x430300 | cHud::VTable0x18 | m_texts / m_manager loads | identical call sequence; state-6 block laid out elsewhere | A | none | - |
| 0x432310 | cHud::FUN_00432310 | FUN_004b99b0 + 2 vcalls "later" | those calls belong to an earlier branch (@1815) laid out differently | A | none | - |
| 0x433c50 | cUnk0x4338c0::FUN_00433c50 | float global loads | only constants, no call crossed (ctor call difference is separate) | A | none | - |
| 0x437dc0 | cTextBox::FUN_00437dc0 | m_sprites loads | same e40/f30 call sequence and receivers | A | none | - |
| 0x444db0 | cLegoCar::FUN_00444db0 | voice[2] block | if/else arm layout | A | none | - |
| 0x447e50 | cUnk0x53180c::VTable0x80 | 0x19c add / 0x1bc load | three switch arms with identical per-arm order (4447f0, 44afb0, 0x19c, 4a64c0) | A | none | - |
| 0x44bde0 | cLegoWheel::FUN_004a3010 | pos loads vs call | same: FUN_004a5500, then pos math, then matrix | A | none | - |
| 0x450070 | cMiniFig::FUN_00450070 | rng inlined loads | same 3 rng draws, same stores, 0x1cc store after draws in both | A | none | - |
| 0x450720 | cMiniFig::FUN_00450720 | state-2 block (c5640..c56a0) | original is an if/else chain with that arm at the end | A | none | - |
| 0x4560f0 | cCarAIObject::VTable0x18 | 457430/457670 order | switch cases laid out in jump-table order, mutually exclusive | A | none | - |
| 0x457430 | cCarAIObject::FUN_00457430 | by-value Vec3 arg built from matrix after `VTable0x14()` | built before the getter call | B (getter is pure) | none | - |
| 0x457ab0 | cCarAIObject::FUN_00457ab0 | local `forward` copied to arg after `VTable0x14()` | copied before | B | none | - |
| 0x459180 | cCarAIObject::FUN_00459180 | load of global pointer g_unk0x53e3c0 2 vcalls earlier | reloaded after the calls | B (pointer set at init) | none | - |
| 0x45d280 | sCineSlot::FUN_0045d280 | if/else arms | arm layout | A | none | - |
| 0x4626e0 | cScrollingMenu::FUN_004626e0 | loop body mis-aligned | same call sequence | A | none | - |
| 0x46afd0 | cClouds::VTable0x30 | `m_pos.m_y` store | per-vertex store after the camera getter in both | A | none | - |
| 0x470430 | cSmokeParticles::FUN_00470430 | state stores | if/else arm layout | A | none | - |
| 0x47a6d0 | cSkidmark::VTable0x10 | tex releases | original switch: case1 releases tex2 then falls to tex1; same | A | none | - |
| 0x47a780 | cSkidmark::FUN_0047a780 | `m_used++` | after the FUN_00479f30 call in both | A | none | - |
| 0x47b400 | cUnk0x47b230::FUN_0047b400 | rng inlined | x,y,z drawn in the same order | A | none | - |
| 0x48ca50 | cSlizerDisk::FUN_0048ca50 | struct copies | same 2 calls; copies are node/trail fills | A | none | - |
| 0x491220 | cPickupFxB::VTable0x00 | member scale loads | no calls crossed | A | none | - |
| 0x4a6e00 | cMobileBody::FUN_004a6e00 | static `s_pos` guard/atexit at top instead of after the sum | sum into local, then guard, then z,x,y stores | B (static-init timing is trivial) | restored original order (sum into local, static after, struct copy); equiv EQUIVALENT | 52.4 -> 85.4 |
| 0x4bbb70 | cCheckPoint::FUN_004bbb70 | `p` copy vs second `GetPos()` | copy before the getter | B (getter) | none | - |
| 0x4bc1c0 | cCheckPointSupervisor::VTable0x18 | m_checkPoint store | same store, base register shifted (esi-0x14 vs +0x10) | A | none | - |
| 0x4be8d0 | FUN_004be8d0 | mesh/layer stores | original inlines the mesh ctor (vector ctor of layers), ours calls sModelMesh ctor; same order after | A | none (type difference noted) | - |
| 0x4cc300 | cTerrain2::FUN_004cc300 | m_tileCount loads | count never written by the Alloc calls | A | none | - |
| 0x4d0480 | cSteamPoint::VTable0x18 | desc loads, `m_unk0x4c = 0` | crossed calls are FUN_004b99b0 (singleton) and rng steps | B | none | - |
| 0x4d1800 | FUN_004d1800 | restore store | arm layout | A | none | - |
| 0x4d2cb0 | cUnk0x67bafc ctor | terrain loads vs FUN_004a5df0 | crossed call is the pure ilog | B | none | - |
| 0x4ec2c0 | cDisplay::FUN_004ec2c0 | m_unk0xc7ee8 load | else-arm layout | A | none | - |
| 0x4f3100 | cNetwork::FUN_004f3100 | message->dpnidPlayer load | crossed calls are cMemManager::GetInstance | B | none | - |
| 0x4fc770 | cLightningBolt::FUN_004fc770 | mesh field stores | inlined mesh ctor again | A | none | - |
| 0x4fcba0 | cLightningBolt::FUN_004fcba0 | rng internals | same draw sequence | A | none | - |

Counts: A 27, B 7 (one improved by restoring order), C 1. Unjudged 0.
Notes: no automated move was found that reorders two calls or moves a store across a call that could read it. The only
C case (0x409950) is the "receiver loaded before the argument call" idiom already used in 0x4095e0.
