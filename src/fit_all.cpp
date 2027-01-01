// fit_all shaders.bin: runs fit() over every shader in cnf's file; writes the first few pairs for a real test
#include "meshfit.h"
#include <stdio.h>
#include <sys/mman.h>
#include <fcntl.h>
#include <sys/stat.h>
int main(int, char **v) { int f = open(v[1], O_RDONLY); struct stat s; fstat(f, &s); const uint8_t *d = (const uint8_t *)mmap(0, s.st_size, PROT_READ, MAP_PRIVATE, f, 0); std::map<int, int> n; int out = 0;
    for (size_t at = 0; at + 32 < (size_t)s.st_size;) { const uint8_t *q = (const uint8_t *)memmem(d + at, s.st_size - at, "DXBC", 4); if (!q) break; at = q - d; uint32_t z = meshfit::rd(q + 24), c = meshfit::rd(q + 28); if (z < 64 || z > 1 << 24 || !c || c > 20 || at + z > (size_t)s.st_size) { at += 4; continue; } std::vector<uint8_t> b(q, q + z); uint32_t w = 0, k = 0; int r = meshfit::fit(b, &w, &k); n[r]++; if (r && out < 400 && v[2]) { char p[300]; for (int j = 0; j < 2; j++) { snprintf(p, 300, "%s/%03d-%d-%u-%c.dxbc", v[2], out, r, j ? k : w, "ab"[j]); FILE *o = fopen(p, "wb"); fwrite(j ? b.data() : q, 1, z, o); fclose(o); } out++; } at += z; }
    for (auto &x : n) printf("result %d: %d\n", x.first, x.second); }
