// No include guard on purpose: included at the end of skelmobile.h, minifig.h and bonussupport.h.
// cMiniFigPart (minifig.h) and cBonusPerson (bonussupport.h) are really cSkelMobile objects (ctor
// 0x452460; porting their hierarchy onto cSkelMobile is still open). Their FUN_<addr> methods
// forward inline to the real cSkelMobile functions, so that no caller binds to an empty generated
// stub. The headers include each other in cycles, so each block is emitted once, by whichever of the
// two headers it needs is completed last.

#if defined(SKELMOBILE_H_DONE) && defined(MINIFIG_H_DONE) && !defined(SKELFWD_MINIFIG)
#define SKELFWD_MINIFIG
inline void cMiniFigPart::FUN_004524c0(cMiniFigCar* p_car, int p_a) { ((cSkelMobile*) this)->FUN_004524c0((cSkelOwner*) p_car, p_a); }
inline void cMiniFigPart::FUN_004525b0(float p_a, int p_b) { ((cSkelMobile*) this)->FUN_004525b0(p_a, p_b); }
inline void cMiniFigPart::FUN_00452a80(float p_a) { ((cSkelMobile*) this)->FUN_00452a80(p_a); }
inline void cMiniFigPart::FUN_00453210(int p_a) { ((cSkelMobile*) this)->FUN_00453210(p_a); }
#endif

#if defined(SKELMOBILE_H_DONE) && defined(BONUSSUPPORT_H_DONE) && !defined(SKELFWD_BONUS)
#define SKELFWD_BONUS
inline void cBonusPerson::FUN_00452a40(sQuat* p_rot) { ((cSkelMobile*) this)->FUN_00452a40(p_rot); }
#endif
