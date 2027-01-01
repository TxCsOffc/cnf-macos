// arena.h: the memory for ray tracing structures. cnf takes a quarter of the video memory for them, at most 2032 MiB, and
// counts on using only the tiles it needs (about 250 MiB). D3DMetal needs that buffer whole (d3d12.cpp, m_r0), and the Mac
// then holds all of it. So the most is lowered here: 1024 MiB, or 512 with a video memory of 8 GB or less; the console has
// 250 to 500. In memory only, and only where the bytes are those of the cnf build it was written for (ee424ca0e9).
#pragma once
static void small_arena(unsigned vram_gb, void (*note)(const char *, ...)) {
    BYTE *p = (BYTE *)GetModuleHandleA(0) + 0x28caae; static const BYTE was[11] = { 0xb8, 0, 0, 0, 0x7f, 0x48, 0x3b, 0xd0, 0x48, 0x0f, 0x47 }; char e[8] = ""; DWORD o;
    DWORD mb = GetEnvironmentVariableA("CNF_SHIM_RAY_MB", e, 8) ? atoi(e) : vram_gb <= 8 ? 512 : 1024; MEMORY_BASIC_INFORMATION m;
    if (mb < 256 || mb > 2032 || !VirtualQuery(p, &m, sizeof m) || m.State != MEM_COMMIT || memcmp(p, was, 11)) { note("ray arena left as it is\n"); return; }
    if (!VirtualProtect(p, 5, PAGE_EXECUTE_READWRITE, &o)) return; DWORD n = mb << 20; memcpy(p + 1, &n, 4); VirtualProtect(p, 5, o, &o); FlushInstructionCache(GetCurrentProcess(), p, 5); note("ray arena: at most %lu MiB\n", mb); }
