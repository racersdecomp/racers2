/* Only gives LIB the decorated __stdcall name of the export in shfolder.def; never linked into the game. */
long __stdcall SHGetFolderPathA(void* p_owner, int p_folder, void* p_token, unsigned long p_flags, char* p_path)
{
	return 0;
}
