#ifndef UNK679E34_H
#define UNK679E34_H

#include "collision.h"

// Tail (0x4b97f0 - 0x4b9911) of the unit that starts at 0x4b95c0 (maths.h 2 pi initialiser at
// 0x4b95c0/0x4b95d0). InitCollisionSystem (not in this file) creates the unit's three singletons
// pCollisionSystem (8 bytes, vtable 0x535fa0), pPartitioner and pCollisionManager on first use; the
// functions here are cCollisionSystem's static members (collision.h), which forward to pCollisionSystem's
// methods (0x4f4cc0 - 0x4f5000, another unit). Merge this file with the unit's head when that is decompiled.

void InitCollisionSystem(); // create the singletons

// ChangeShell: ciCollisionSystem::ChangeShell (collision.h)

#endif // UNK679E34_H
