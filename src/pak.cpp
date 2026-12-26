#include "pak.h"
#include <windows.h>
#include <compressapi.h>
#pragma comment(lib, "cabinet")
// layout: [exe][chunks][index][footer: u64 index offset, u32 index bytes, u32 file count, "VESPPAK1"]
// index:  per file u8 late, u8 reads, u16 name length, name, u32 size, u32 chunks, then u64 offset + u32 packed size for each chunk
namespace pak {
constexpr u32 CH = 4u << 20; struct Chunk { u64 off; u32 n; };
struct Entry { std::string name; bool late = false; int reads = 1; u32 size = 0; std::vector<Chunk> c; std::vector<u8> data; std::mutex m; bool have = false, gone = false; std::atomic<int> next{0}, done{0}; };
static const u8*base; static u64 total; static auto&ents = *new std::vector<std::unique_ptr<Entry>>; static auto&byName = *new std::unordered_map<std::string, Entry*>; /* never freed: workers may still run while the program exits */ static std::string rootDir;
static std::mutex mx; static std::condition_variable cv; static std::atomic<u64> held{0}; static bool isLoaded = false; static double t0, tLoad;
[[noreturn]] static void broken() { MessageBoxA(0, "This copy of VESPERLINE is damaged or incomplete. Please download it again.", "VESPERLINE", MB_ICONERROR); ExitProcess(6); }
static void unpack(const Entry&e, int i, u8*out) {
  const Chunk&c = e.c[i]; u32 want = std::min(CH, e.size - (u32)i * CH); if (c.n == want) { memcpy(out, base + c.off, want); return; }
  thread_local struct D { DECOMPRESSOR_HANDLE h = 0; ~D() { if (h) CloseDecompressor(h); } } d; if (!d.h && !CreateDecompressor(COMPRESS_ALGORITHM_LZMS, 0, &d.h)) broken();
  SIZE_T got = 0; if (!Decompress(d.h, base + c.off, c.n, out, want, &got) || got != want) broken();
}
static bool step(Entry&e) { // unpacks the next free chunk, if there is one
  { std::lock_guard<std::mutex> l(e.m); if (e.gone) return false; if (!e.have) { e.data.resize(e.size); e.have = true; held += e.size; } }
  int n = (int)e.c.size(), i = e.next++; if (i >= n) return false; unpack(e, i, e.data.data() + (size_t)i * CH); if (++e.done == n) { std::lock_guard<std::mutex> l(mx); cv.notify_all(); } return true;
}
static bool read(const std::string&p, std::vector<u8>&b) {
  if (p.compare(0, rootDir.size(), rootDir)) return false; auto it = byName.find(p.substr(rootDir.size())); if (it == byName.end()) return false; Entry&e = *it->second; int n = (int)e.c.size();
  bool gone; { std::lock_guard<std::mutex> l(e.m); gone = e.gone; } if (!gone) { while (step(e)) {} std::unique_lock<std::mutex> l(mx); cv.wait(l, [&] { return e.done >= n; }); }
  std::lock_guard<std::mutex> l(e.m); if (e.gone) { b.resize(e.size); parallelFor(n, [&](int i) { unpack(e, i, b.data() + (size_t)i * CH); }); return true; }
  if (--e.reads > 0) b = e.data; else { b.swap(e.data); e.gone = true; held -= e.size; } return true;
}
bool open() {
  std::vector<wchar_t> p(32768); GetModuleFileNameW(0, p.data(), (DWORD)p.size()); HANDLE f = CreateFileW(p.data(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_DELETE, 0, OPEN_EXISTING, 0, 0); if (f == INVALID_HANDLE_VALUE) return false;
  LARGE_INTEGER sz; GetFileSizeEx(f, &sz); total = sz.QuadPart; HANDLE m = CreateFileMappingW(f, 0, PAGE_READONLY, 0, 0, 0); CloseHandle(f); if (!m) return false; base = (const u8*)MapViewOfFile(m, FILE_MAP_READ, 0, 0, 0); CloseHandle(m); if (!base || total < 24 || memcmp(base + total - 8, "VESPPAK1", 8)) return false;
  u64 at; u32 bytes, count; memcpy(&at, base + total - 24, 8); memcpy(&bytes, base + total - 16, 4); memcpy(&count, base + total - 12, 4); if (at > total || bytes > total - at) broken(); const u8*q = base + at, *end = q + bytes; auto get = [&](void*d, size_t n) { if (n > (size_t)(end - q)) broken(); memcpy(d, q, n); q += n; };
  for (u32 k = 0; k < count; k++) { auto e = std::make_unique<Entry>(); u8 late, reads; u16 ln; u32 nc; get(&late, 1); get(&reads, 1); get(&ln, 2); e->name.resize(ln); get(&e->name[0], ln); get(&e->size, 4); get(&nc, 4); if (nc != (e->size + CH - 1) / CH) broken(); e->late = late != 0; e->reads = reads; e->c.resize(nc); for (auto&c : e->c) { get(&c.off, 8); get(&c.n, 4); if (c.off > at || c.n > at - c.off) broken(); } byName[e->name] = e.get(); ents.push_back(std::move(e)); }
  return true;
}
void start(const std::string&root) {
  rootDir = root; gPakRead = read; t0 = GetTickCount64() * 0.001; static auto&jobs = *new std::vector<Entry*>; for (auto&e : ents) for (size_t i = 0; i < e->c.size(); i++) jobs.push_back(e.get()); int n = std::max(1, std::min(6, (int)std::thread::hardware_concurrency() - 1));
  for (int i = 0; i < n; i++) std::thread([] {
    static std::atomic<size_t> k{0}; bool low = false; for (size_t i; (i = k++) < jobs.size();) { Entry&e = *jobs[i];
      for (;;) { std::unique_lock<std::mutex> l(mx); if (e.late ? isLoaded : held < (96u << 20) || isLoaded) break; cv.wait_for(l, std::chrono::milliseconds(e.late ? 200 : 8)); }
      if (e.late && !low) { low = true; SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_LOWEST); } step(e); } }).detach();
}
void loaded() { tLoad = GetTickCount64() * 0.001 - t0; { std::lock_guard<std::mutex> l(mx); isLoaded = true; } cv.notify_all(); }
std::string report() { char b[96]; sprintf(b, "load %.1f s, still held:", tLoad); std::string s = b; for (auto&e : ents) { std::lock_guard<std::mutex> l(e->m); if (e->have && !e->gone) s += " " + e->name; } return s; }
}
