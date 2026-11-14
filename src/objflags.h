#ifndef OBJFLAGS_H
#define OBJFLAGS_H

// Flag helpers that notify (0x2000000 is set when the flag ends up clear).
inline void FUN_inline_SetFlagNotify(unsigned int* p_flags, unsigned int p_flag)
{
	if ((*p_flags & p_flag) != p_flag) {
		*p_flags |= p_flag;
		if (!(*p_flags & p_flag)) {
			*p_flags |= 0x2000000;
		}
	}
}

inline void FUN_inline_ClearFlagNotify(unsigned int* p_flags, unsigned int p_flag)
{
	if (*p_flags & p_flag) {
		*p_flags &= ~p_flag;
		if (!(*p_flags & p_flag)) {
			*p_flags |= 0x2000000;
		}
	}
}

#endif // OBJFLAGS_H
