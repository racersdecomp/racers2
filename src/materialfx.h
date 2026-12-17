#ifndef MATERIALFX_H
#define MATERIALFX_H

// Animated material effects (unit 0x45e010 - 0x45f750): named callbacks that the renderer runs for
// a material (CRYSTL, CRYSTL1, CRYSTL2, SHIELD, MSHIELD, SHAFTS, TRACKS, PORTAL). Each callback is
// cdecl (material, mode): mode 0 = the material is about to be used, 1 = per-frame update, 2 =
// defaults (PORTAL only); it returns 1. They are registered by name with the renderer
// (cRenderer::RegisterMaterialAnimator) and unregistered (UnregisterMaterialAnimator).
//
// SHIELD / MSHIELD fade a model's material and TRACKS scrolls a texture from a body's speed; both
// are driven through two small tables that the cGameManager object edits (AddToShieldAnimator / 0x45e960 /
// 0x45e9b0 for the fade table of 0xbe entries; 0x45edf0 / 0x45ee30 for the 16 scrolling textures).


#endif // MATERIALFX_H
