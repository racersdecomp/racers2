#ifndef RACESTART_H
#define RACESTART_H

// The race-start (start line power) constants of a header included by 38 game units (the original header's
// file name is unknown). Every including unit gets its own copies: the two plain consts in .rdata and, for the
// two derived values, a start-up initialiser each (in this order) and a .bss copy (notes/header_reconstruction.md
// 1.2: the same 0.8, 0.25 pool pair and the same two initialisers in all 38 original units).
// - Readers: cStartLightsManager::CalcCurrPossStartLinePower reads the derived pair (x * k - bias, then * rate);
//   cCarAIObject::StartSequenceInitiated and the Berg / Mech AI overrides read the plain pair.
// - The PS2 build folded all four (no symbols), so every name here is UNVERIFIED. The derived values' names put
//   them where the original units have them in .bss (rule D10): RS_PowerRate before MF_IntoRunBlend, RS_PowerBias
//   between MF_IntoRunBlend and MF_BuilderAnimBlend (gamestatics.h).
const float RS_PowerWindowTime = 0.8f;
const float RS_PowerBias = RS_PowerWindowTime * 3.0f - RS_PowerWindowTime;
const float RS_PowerStepTime = 0.25f;
const float RS_PowerRate = 1.0f / RS_PowerStepTime;

#endif // RACESTART_H
