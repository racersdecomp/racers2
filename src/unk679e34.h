#ifndef UNK679E34_H
#define UNK679E34_H

#include "collision.h"
#include "stubs.h"

// Tail (0x4b97f0 - 0x4b9911) of the unit that starts at 0x4b95c0 (maths.h 2 pi initialiser at
// 0x4b95c0/0x4b95d0). InitCollisionSystem (not in this file) creates the unit's three singletons
// pCollisionSystem (8 bytes, vtable 0x535fa0), pPartitioner and pCollisionManager on first use; the
// functions here are free-function wrappers around pCollisionSystem's methods (0x4f4cc0 - 0x4f5000,
// another unit). Merge this file with the unit's head when that is decompiled.

void InitCollisionSystem(); // create the singletons

cUnk0x4fa8f0* FUN_004b97f0(cUnk0x4fa8f0* p_buffer);
// FUN_004b9810, FUN_004b9850, FUN_004b9870: declared in stubs.h (with int handles)
void FUN_004b9830(cCollisionObject* p_body);
int FUN_004b9890(cUnk0x4fa8f0** p_buffer);
cUnk0x4fa8f0* FUN_004b98b0(int p_source);
void FUN_004b98d0(cCollisionShell*& p_shell, cCollisionObject** p_a, int p_b, const Vector* p_c, const Vector* p_d);
// ChangeShell: ciCollisionSystem::ChangeShell (collision.h)

#endif // UNK679E34_H
