// patch.cpp -- call-site chaining, the build check, the log and the ini.
#include "patch.h"
#include <windows.h>
#include <stdio.h>
#include <stdarg.h>
#include <string.h>

uintptr_t
patch::Call(uintptr_t at, const void *to)
{
	uint8_t *p = (uint8_t*)at;
	if(*p != 0xE8) return 0;
	uintptr_t was = at + 5 + *(int32_t*)(p + 1);
	DWORD old;
	if(!VirtualProtect(p, 5, PAGE_EXECUTE_READWRITE, &old)) return 0;
	*(int32_t*)(p + 1) = (int32_t)((uintptr_t)to - (at + 5));
	VirtualProtect(p, 5, old, &old);
	FlushInstructionCache(GetCurrentProcess(), p, 5);
	return was;
}

bool
patch::Bytes(uintptr_t at, const void *was, const void *now, int n)
{
	uint8_t *p = (uint8_t*)at;
	DWORD old;
	if(memcmp(p, was, n) != 0) return false;
	if(!VirtualProtect(p, n, PAGE_EXECUTE_READWRITE, &old)) return false;
	memcpy(p, now, n);
	VirtualProtect(p, n, old, &old);
	FlushInstructionCache(GetCurrentProcess(), p, n);
	return true;
}

uint32_t
patch::EntryRva(void)
{
	uint8_t *base = (uint8_t*)GetModuleHandleA(nullptr);
	IMAGE_NT_HEADERS *nt = (IMAGE_NT_HEADERS*)(base + ((IMAGE_DOS_HEADER*)base)->e_lfanew);
	return nt->OptionalHeader.AddressOfEntryPoint;
}

// this plugin's path with its extension swapped
static bool
SelfPath(char *path, int size, const char *ext)
{
	HMODULE self;
	if(!GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, (LPCSTR)&SelfPath, &self)
		|| !GetModuleFileNameA(self, path, size))
		return false;
	char *dot = strrchr(path, '.');
	if(!dot || dot + strlen(ext) + 1 > path + size) return false;
	strcpy(dot, ext);
	return true;
}

void
Log(const char *fmt, ...)
{
	static FILE *f;
	static bool tried;
	if(!tried){
		tried = true;
		char path[MAX_PATH];
		if(SelfPath(path, sizeof(path), ".log")) f = fopen(path, "w");
	}
	if(!f) return;
	va_list ap;
	va_start(ap, fmt);
	vfprintf(f, fmt, ap);
	va_end(ap);
	fputc('\n', f);
	fflush(f);
}

void
IniString(const char *section, const char *key, const char *def, char *out, int size)
{
	char path[MAX_PATH];
	if(!SelfPath(path, sizeof(path), ".ini")){
		strncpy(out, def, size - 1);
		out[size - 1] = 0;
		return;
	}
	GetPrivateProfileStringA(section, key, def, out, size, path);
}
