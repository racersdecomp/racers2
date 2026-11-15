#ifndef MEMOPS_H
#define MEMOPS_H

// The engine fills and copies memory with these hand-written inline functions rather than the
// CRT's memset / memcpy. The expansion (a dword rep loop guarded by jecxz, then a byte tail loop)
// shows up in over a hundred places in the exe, always with the destination and source spilled to
// stack temporaries. The value parameter is unsigned: that is what makes a constant fill value
// live in a temporary as well (with an int parameter the compiler folds the constant into the asm).

inline void MemSet(void* p_dst, unsigned int p_val, int p_size)
{
	__asm {
		mov edx, p_size
		mov ecx, p_val
		and ecx, 0xff
		mov eax, ecx
		shl ecx, 8
		or eax, ecx
		shl ecx, 8
		or eax, ecx
		shl ecx, 8
		or eax, ecx
		mov ecx, edx
		mov edi, p_dst
		shr ecx, 2
		jecxz fill_tail
		rep stosd
fill_tail:
		mov ecx, edx
		and ecx, 3
		je fill_done
		rep stosb
fill_done:
	}
}

inline void MemCopy(void* p_dst, const void* p_src, int p_size)
{
	__asm {
		mov edx, p_size
		mov edi, p_dst
		mov ecx, edx
		mov esi, p_src
		shr ecx, 2
		jecxz copy_tail
		rep movsd
copy_tail:
		mov ecx, edx
		and ecx, 3
		je copy_done
		rep movsb
copy_done:
	}
}

#endif // MEMOPS_H
