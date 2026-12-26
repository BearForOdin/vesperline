// Runs before everything else and is compiled without AVX2, so an older processor gets an explanation instead of a crash.
#include <windows.h>
#include <intrin.h>
#pragma warning(disable : 4073)
#pragma init_seg(lib)
static struct Boot { Boot() {
  int r[4]; __cpuid(r, 0); bool ok = r[0] >= 7; if (ok) { __cpuid(r, 1); ok = (r[2] >> 27 & 1) && (_xgetbv(0) & 6) == 6; } if (ok) { __cpuidex(r, 7, 0); ok = r[1] >> 5 & 1; }
  if (!ok) { MessageBoxA(0, "VESPERLINE needs a processor with AVX2, which most computers made since 2015 have. This computer does not have it, so the game cannot start.", "VESPERLINE", MB_ICONERROR); ExitProcess(7); }
} } boot;
