// The arena: exact triangle collision (one BVH per mesh), a capsule mover, and flow-field navigation.
#include "game.h"
#include "level.h"
#include <map>
namespace world {
std::vector<Prop> props; std::vector<V3> lamps, fabs_, growths, bunkers;
static std::vector<float> H;
float terrain(float x, float z) { x = clampf(x, -THALF, THALF - 0.01f); z = clampf(z, -THALF, THALF - 0.01f); float gx = (x + THALF) / TS, gz = (z + THALF) / TS; int a = clampT((int)gx, 0, TN - 2), q = clampT((int)gz, 0, TN - 2); float fx = gx - a, fz = gz - q; return lerp(lerp(H[q * TN + a], H[q * TN + a + 1], fx), lerp(H[(q + 1) * TN + a], H[(q + 1) * TN + a + 1], fx), fz); }
V3 terrainN(float x, float z) { const float e = 0.35f; return normalize(V3(terrain(x - e, z) - terrain(x + e, z), 2 * e, terrain(x, z - e) - terrain(x, z + e))); }

// ---- BVH
struct Node { V3 lo; int a; V3 hi; int n; };                                      // n > 0: leaf holding n triangles from a; otherwise children a and a+1
struct Bvh { std::vector<V3> v; std::vector<int> tri; std::vector<Node> nd; int kind = 2; };
static std::vector<Bvh> bvhs;
static void build(Bvh&b) {
  int nt = (int)b.tri.size() / 3; std::vector<int> id(nt); std::vector<V3> c(nt);
  for (int i = 0; i < nt; i++) { id[i] = i; c[i] = (b.v[b.tri[i * 3]] + b.v[b.tri[i * 3 + 1]] + b.v[b.tri[i * 3 + 2]]) * (1 / 3.f); }
  b.nd.reserve(nt); b.nd.push_back({}); struct S { int n, a, c; }; std::vector<S> st{{0, 0, nt}};
  while (!st.empty()) { S s = st.back(); st.pop_back(); V3 lo(1e9f), hi(-1e9f), cl(1e9f), ch(-1e9f); for (int i = s.a; i < s.a + s.c; i++) { for (int k = 0; k < 3; k++) { V3 p = b.v[b.tri[id[i] * 3 + k]]; lo = vmin(lo, p); hi = vmax(hi, p); } cl = vmin(cl, c[id[i]]); ch = vmax(ch, c[id[i]]); }
    Node&N = b.nd[s.n]; N.lo = lo; N.hi = hi; if (s.c <= 5) { N.a = s.a; N.n = s.c; continue; }
    V3 e = ch - cl; int ax = e.x > e.y ? (e.x > e.z ? 0 : 2) : (e.y > e.z ? 1 : 2); int m = s.c / 2; std::nth_element(id.begin() + s.a, id.begin() + s.a + m, id.begin() + s.a + s.c, [&](int x, int y) { return c[x][ax] < c[y][ax]; });
    int k = (int)b.nd.size(); N.a = k; N.n = 0; b.nd.push_back({}); b.nd.push_back({}); st.push_back({k, s.a, m}); st.push_back({k + 1, s.a + m, s.c - m}); }
  std::vector<int> t(b.tri.size()); for (int i = 0; i < nt; i++) for (int k = 0; k < 3; k++) t[i * 3 + k] = b.tri[id[i] * 3 + k]; b.tri.swap(t);
}
static inline bool slab(V3 lo, V3 hi, V3 o, V3 inv, float tmax, float&tn) { float x0 = (lo.x - o.x) * inv.x, x1 = (hi.x - o.x) * inv.x, y0 = (lo.y - o.y) * inv.y, y1 = (hi.y - o.y) * inv.y, z0 = (lo.z - o.z) * inv.z, z1 = (hi.z - o.z) * inv.z; float a = std::max(std::max(std::min(x0, x1), std::min(y0, y1)), std::max(std::min(z0, z1), 0.f)), b = std::min(std::min(std::max(x0, x1), std::max(y0, y1)), std::min(std::max(z0, z1), tmax)); tn = a; return a <= b; }
static V3 inv3(V3 d) { auto f = [](float v) { return fabsf(v) < 1e-9f ? (v < 0 ? -1e9f : 1e9f) : 1 / v; }; return V3(f(d.x), f(d.y), f(d.z)); }
static bool rayBvh(const Bvh&b, V3 o, V3 d, float&tmax, V3&n, bool&back) {
  V3 iv = inv3(d); int st[64], sp = 0; st[sp++] = 0; bool hit = false; float tn;
  while (sp) { const Node&N = b.nd[st[--sp]]; if (!slab(N.lo, N.hi, o, iv, tmax, tn)) continue; if (N.n) { for (int i = N.a; i < N.a + N.n; i++) { V3 a = b.v[b.tri[i * 3]], e1 = b.v[b.tri[i * 3 + 1]] - a, e2 = b.v[b.tri[i * 3 + 2]] - a, p = cross(d, e2); float det = dot(e1, p); if (fabsf(det) < 1e-12f) continue; float f = 1 / det; V3 s = o - a; float u = dot(s, p) * f; if (u < 0 || u > 1) continue; V3 q = cross(s, e1); float v = dot(d, q) * f; if (v < 0 || u + v > 1) continue; float t = dot(e2, q) * f; if (t > 1e-4f && t < tmax) { tmax = t; n = cross(e1, e2); back = dot(n, d) > 0; hit = true; } } }
    else { float ta, tb; bool A = slab(b.nd[N.a].lo, b.nd[N.a].hi, o, iv, tmax, ta), B = slab(b.nd[N.a + 1].lo, b.nd[N.a + 1].hi, o, iv, tmax, tb); if (A && B) { int k = ta < tb ? 0 : 1; st[sp++] = N.a + 1 - k; st[sp++] = N.a + k; } else if (A) st[sp++] = N.a; else if (B) st[sp++] = N.a + 1; } }
  return hit;
}
static V3 closestTri(V3 p, V3 a, V3 b, V3 c) { V3 ab = b - a, ac = c - a, ap = p - a; float d1 = dot(ab, ap), d2 = dot(ac, ap); if (d1 <= 0 && d2 <= 0) return a; V3 bp = p - b; float d3 = dot(ab, bp), d4 = dot(ac, bp); if (d3 >= 0 && d4 <= d3) return b; float vc = d1 * d4 - d3 * d2; if (vc <= 0 && d1 >= 0 && d3 <= 0) return a + ab * (d1 / (d1 - d3)); V3 cp = p - c; float d5 = dot(ab, cp), d6 = dot(ac, cp); if (d6 >= 0 && d5 <= d6) return c; float vb = d5 * d2 - d1 * d6; if (vb <= 0 && d2 >= 0 && d6 <= 0) return a + ac * (d2 / (d2 - d6)); float va = d3 * d6 - d5 * d4; if (va <= 0 && d4 - d3 >= 0 && d5 - d6 >= 0) return b + (c - b) * ((d4 - d3) / ((d4 - d3) + (d5 - d6))); float dn = 1 / (va + vb + vc); return a + ab * (vb * dn) + ac * (vc * dn); }
static bool sphereBvh(const Bvh&b, V3 c, float r, V3&push) {                    // deepest contact
  int st[64], sp = 0; st[sp++] = 0; float best = r * r; V3 bp; bool hit = false;
  while (sp) { const Node&N = b.nd[st[--sp]]; V3 q = vmax(N.lo, vmin(c, N.hi)) - c; if (length2(q) > best) continue; if (N.n) { for (int i = N.a; i < N.a + N.n; i++) { V3 A = b.v[b.tri[i * 3]], B = b.v[b.tri[i * 3 + 1]], C = b.v[b.tri[i * 3 + 2]]; V3 p = closestTri(c, A, B, C); float d = length2(c - p); if (d < best && dot(c - p, cross(B - A, C - A)) >= 0) { best = d; bp = p; hit = true; } } } else { st[sp++] = N.a; st[sp++] = N.a + 1; } }
  if (!hit) return false; V3 d = c - bp; float l = length(d); push = l > 1e-5f ? d * ((r - l) / l) : V3(0, r, 0); return true;
}
// ---- broad phase: props bucketed on the ground plane
constexpr int GC = 28; constexpr float GS = 8.f, GH = 112.f; static std::vector<u16> cells[GC * GC];
static int gi(float v) { return clampT((int)((v + GH) / GS), 0, GC - 1); }
static bool rayProp(int i, V3 o, V3 d, float&t, V3&n, bool&back) { const Prop&P = props[i]; const Bvh&b = bvhs[P.type]; M3 R = transpose(P.rot); float s = 1 / P.scale; V3 nn; if (!rayBvh(b, R * (o - P.pos) * s, R * d * s, t, nn, back)) return false; n = normalize(P.rot * nn); if (back) n = -n; return true; }
Hit ray(V3 o, V3 d, float maxT) {
  Hit h; float best = maxT; V3 iv = inv3(d); float tn; for (int i = 0; i < (int)props.size(); i++) { if (!slab(props[i].lo, props[i].hi, o, iv, best, tn)) continue; float t = best; V3 n; bool bk; if (rayProp(i, o, d, t, n, bk)) { best = t; h.n = n; h.kind = bvhs[props[i].type].kind; h.prop = i; } }
  float t = 0, pt = 0; float cl = o.y - terrain(o.x, o.z); if (cl > 0) for (int k = 0; k < 220 && t < best; k++) { pt = t; t += clampf(cl * 0.55f, 0.25f, 9.f); V3 p = o + d * t; if (p.y > 60 && d.y > 0) break; float c2 = p.y - terrain(p.x, p.z); if (c2 < 0) { float a = pt, b = t; for (int q = 0; q < 9; q++) { float m = (a + b) * 0.5f; V3 x = o + d * m; if (x.y < terrain(x.x, x.z)) b = m; else a = m; } if (b < best) { best = b; h.kind = 1; h.prop = -1; V3 x = o + d * b; h.n = terrainN(x.x, x.z); } break; } cl = c2; }
  h.t = best; h.p = o + d * best; return h;
}
bool los(V3 a, V3 b) {
  V3 d = b - a; float L = length(d); if (L < 0.01f) return true; d = d * (1 / L); V3 iv = inv3(d); float tn; for (int i = 0; i < (int)props.size(); i++) { if (!slab(props[i].lo, props[i].hi, a, iv, L, tn)) continue; float t = L; V3 n; bool bk; if (rayProp(i, a, d, t, n, bk)) return false; }
  for (float t = 1.5f; t < L; t += 1.5f) { V3 p = a + d * t; if (p.y < terrain(p.x, p.z) - 0.05f) return false; } return true;
}
float floorY(V3 p, float up, float down, V3*n) {
  float g = terrain(p.x, p.z), best = -1e9f; V3 o(p.x, p.y + up, p.z); if (g <= o.y + 0.6f && g > p.y - down) { best = g; if (n) *n = terrainN(p.x, p.z); }
  for (u16 i : cells[gi(p.z) * GC + gi(p.x)]) { const Prop&P = props[i]; if (p.x < P.lo.x || p.x > P.hi.x || p.z < P.lo.z || p.z > P.hi.z || P.lo.y > o.y || P.hi.y < std::max(best, p.y - down)) continue; float t = up + down; V3 nn; bool bk; if (rayProp(i, o, V3(0, -1, 0), t, nn, bk) && !bk && o.y - t > best) { best = o.y - t; if (n) *n = nn; } }
  return best;
}
V3 pushOut(V3 c, float r, int iter) {
  for (int k = 0; k < iter; k++) { V3 tot; bool any = false; float deep = 0; for (u16 i : cells[gi(c.z) * GC + gi(c.x)]) { const Prop&P = props[i]; V3 q = vmax(P.lo, vmin(c, P.hi)) - c; if (length2(q) > r * r) continue; V3 pu; if (sphereBvh(bvhs[P.type], transpose(P.rot) * (c - P.pos) * (1 / P.scale), r / P.scale, pu)) { pu = P.rot * pu * P.scale; float l = length(pu); if (l > deep) { deep = l; tot = pu; any = true; } } } if (!any) break; c += tot; }
  return c;
}
bool rescue(Body&b);
void move(Body&b, float dt, float gravity, bool precise) {
  if (++b.chk >= 12) { b.chk = 0; rescue(b); }
  const float step = 0.48f; V3 h(b.v.x * dt, 0, b.v.z * dt); float L = length(h); int n = std::max(1, (int)ceilf(L / (b.r * 0.6f))); n = std::min(n, 6); V3 before = b.p;
  for (int i = 0; i < n; i++) { b.p += h * (1.f / n); float ys[3] = {step + b.r, b.h - b.r, 0}; int m = b.h - b.r > step + b.r + 0.05f ? 2 : 1; for (int k = 0; k < m; k++) { V3 c = b.p + V3(0, ys[k], 0); V3 q = pushOut(c, b.r, precise ? 3 : 2); V3 d = q - c; if (length2(d) > 1e-10f) { V3 f = flat(d); b.p += f; if (k && d.y < -0.01f && b.v.y > 0) b.v.y = 0; } } }
  float R = sqrtf(b.p.x * b.p.x + b.p.z * b.p.z); if (R > PLAY_R) { b.p.x *= PLAY_R / R; b.p.z *= PLAY_R / R; }
  if (L > 1e-6f) { V3 mv = flat(b.p - before); float want = length(flat(b.v)); float got = length(mv) / dt; if (got < want * 0.7f && want > 0.1f) { V3 dir = got > 0.05f ? normalize(mv) : V3(0); V3 nv = dir * std::min(want, dot(dir, flat(b.v)) > 0 ? dot(dir, flat(b.v)) : 0.f); b.v.x = lerp(b.v.x, nv.x, 0.5f); b.v.z = lerp(b.v.z, nv.z, 0.5f); } }
  b.v.y -= gravity * dt; float dy = b.v.y * dt; V3 nrm(0, 1, 0); float reach = b.ground && b.v.y <= 0 ? 0.42f : 0.02f; float f = floorY(b.p, step, 1.5f + std::max(0.f, -dy), &nrm);
  if (precise) { const float o = b.r * 0.62f; for (int k = 0; k < 4; k++) { V3 q = b.p + V3(k == 0 ? o : k == 1 ? -o : 0, 0, k == 2 ? o : k == 3 ? -o : 0), nn; float g = floorY(q, step, 1.5f + std::max(0.f, -dy), &nn); if (g > f + 0.03f && nn.y > 0.75f) { f = g; nrm = nn; } } }
  bool was = b.ground; b.fall = 0;
  if (b.v.y <= 0 && b.p.y + dy <= f + reach) { if (!was) b.fall = -b.v.y; float ny = f; b.p.y = ny > b.p.y ? std::min(ny, b.p.y + std::max(6.f * dt, (ny - b.p.y) * std::min(1.f, 18 * dt))) : (was ? std::max(ny, b.p.y - std::max(7.f * dt, (b.p.y - ny) * std::min(1.f, 22 * dt))) : ny); b.v.y = 0; b.ground = true; b.gn = nrm; if (nrm.y < 0.62f) { V3 s = normalize(flat(nrm)); b.p += s * (3.2f * dt); } }
  else { b.p.y += dy; b.ground = false; if (b.p.y < terrain(b.p.x, b.p.z)) { b.p.y = terrain(b.p.x, b.p.z); b.v.y = 0; b.ground = true; } }
}
// inside a solid prop? then come out through its top
bool rescue(Body&b) {
  V3 o = b.p + V3(0, 0.35f, 0); for (u16 i : cells[gi(o.z) * GC + gi(o.x)]) { const Prop&P = props[i]; if (o.x < P.lo.x || o.x > P.hi.x || o.z < P.lo.z || o.z > P.hi.z || o.y > P.hi.y || o.y < P.lo.y) continue; float t = 5; V3 n; bool bk; if (rayProp(i, o, V3(0, 1, 0), t, n, bk) && bk) { b.p.y = o.y + t + 0.03f; b.v.y = 0; b.ground = true; return true; } } return false;
}
// ---- navigation: one-metre grid, distance fields spread from each goal
constexpr int NN = 138; constexpr float NH = 69.f; static float nf[NN * NN]; static u8 nb[NN * NN], nc[NN * NN]; static std::vector<int> dist_[FLOWS];
static int cell(V3 p) { return clampT((int)(p.z + NH), 0, NN - 1) * NN + clampT((int)(p.x + NH), 0, NN - 1); }
static V3 cpos(int c) { return V3(c % NN - NH + 0.5f, nf[c], c / NN - NH + 0.5f); }
static void buildNav() {
  parallelFor(NN, [&](int j) { for (int i = 0; i < NN; i++) { int c = j * NN + i; float x = i - NH + 0.5f, z = j - NH + 0.5f; float g = terrain(x, z); nb[c] = 0; V3 n; float f = floorY(V3(x, g, z), 2.4f, 1.f, &n); if (f < -1e8f) f = g; nf[c] = f; if (x * x + z * z > sq(PLAY_R - 1) || n.y < 0.7f) { nb[c] = 1; continue; } for (float y : {0.85f, 1.35f}) { V3 q(x, f + y, z); if (length2(pushOut(q, 0.42f, 1) - q) > 1e-8f) { nb[c] = 1; break; } } if (!nb[c]) { V3 o(x, f + 30, z); for (u16 k : cells[gi(z) * GC + gi(x)]) { float t = 30.f - 0.3f; V3 nn; bool bk; V3 oo(x, f + 1.9f, z); (void)o; float t2 = 1.7f; if (rayProp(k, oo, V3(0, -1, 0), t2, nn, bk) && bk) { nb[c] = 1; break; } (void)t; } } } });
  for (int c = 0; c < NN * NN; c++) { int k = 0; if (!nb[c]) for (int dj = -2; dj <= 2; dj++) for (int di = -2; di <= 2; di++) { int x = c % NN + di, y = c / NN + dj; if (x < 0 || y < 0 || x >= NN || y >= NN || nb[y * NN + x]) k += (abs(di) < 2 && abs(dj) < 2) ? 4 : 1; } nc[c] = (u8)std::min(k, 22); }
  for (auto&d : dist_) d.assign(NN * NN, 1 << 28);
}
void flow(int f, V3 goal) {
  static std::vector<int> bucket[64]; auto&D = dist_[f]; std::fill(D.begin(), D.end(), 1 << 28); int s = cell(goal); if (nb[s]) { int best = -1; float bd = 1e9f; for (int dj = -5; dj <= 5; dj++) for (int di = -5; di <= 5; di++) { int x = s % NN + di, y = s / NN + dj; if (x < 0 || y < 0 || x >= NN || y >= NN || nb[y * NN + x]) continue; float d = float(di * di + dj * dj) + 3 * fabsf(nf[y * NN + x] - goal.y); if (d < bd) { bd = d; best = y * NN + x; } } if (best < 0) return; s = best; }
  for (auto&b : bucket) b.clear(); D[s] = 0; bucket[0].push_back(s); int left = 1; for (int d = 0; left > 0 && d < 100000; d++) { auto&B = bucket[d & 63]; for (size_t q = 0; q < B.size(); q++) { int c = B[q]; left--; if (D[c] != d) continue; int x = c % NN, y = c / NN; for (int k = 0; k < 8; k++) { static const int dx[8] = {1, -1, 0, 0, 1, 1, -1, -1}, dy[8] = {0, 0, 1, -1, 1, -1, 1, -1}; int X = x + dx[k], Y = y + dy[k]; if (X < 0 || Y < 0 || X >= NN || Y >= NN) continue; int e = Y * NN + X; if (nb[e]) continue; float up = nf[c] - nf[e]; if (up > 0.62f || up < -2.2f) continue; if (k > 3 && (nb[y * NN + X] || nb[Y * NN + x])) continue; int w = d + (k > 3 ? 14 : 10) + nc[e]; if (w < D[e]) { D[e] = w; bucket[w & 63].push_back(e); left++; } } } B.clear(); }
}
V3 flowDir(int f, V3 p) {
  auto&D = dist_[f]; int c = cell(p); if (nb[c]) { int b = -1; int bd = 1 << 28; for (int k = 0; k < 25; k++) { int x = c % NN + k % 5 - 2, y = c / NN + k / 5 - 2; if (x < 0 || y < 0 || x >= NN || y >= NN) continue; int e = y * NN + x; if (!nb[e] && D[e] < bd) { bd = D[e]; b = e; } } if (b < 0) return V3(0); V3 d = flat(cpos(b) - p); return length2(d) > 1e-6f ? normalize(d) : V3(0); }
  if (D[c] >= 1 << 28) return V3(0); int q = c; for (int s = 0; s < 3; s++) { int b = q; int x = q % NN, y = q / NN; for (int k = 0; k < 9; k++) { int X = x + k % 3 - 1, Y = y + k / 3 - 1; if (X < 0 || Y < 0 || X >= NN || Y >= NN) continue; int e = Y * NN + X; if (nb[e] || nf[e] - nf[q] > 0.62f || (X != x && Y != y && (nb[y * NN + X] || nb[Y * NN + x]))) continue; if (D[e] < D[b]) b = e; } if (b == q) break; q = b; } V3 d = flat(cpos(q) - p); return length2(d) > 1e-6f ? normalize(d) : V3(0);
}
float flowDist(int f, V3 p) { int d = dist_[f][cell(p)]; return d >= 1 << 28 ? 1e9f : d * 0.1f; }
bool walkable(V3 p) { return !nb[cell(p)]; }
V3 snap(V3 p) { int s = cell(p), best = s; float bd = 1e9f; if (nb[s]) for (int dj = -8; dj <= 8; dj++) for (int di = -8; di <= 8; di++) { int x = s % NN + di, y = s / NN + dj; if (x < 0 || y < 0 || x >= NN || y >= NN || nb[y * NN + x]) continue; float d = float(di * di + dj * dj); if (d < bd) { bd = d; best = y * NN + x; } } if (best != s) return cpos(best); p.y = nf[s]; float f = floorY(V3(p.x, nf[s], p.z), 0.6f, 1.2f); if (f > -1e8f) p.y = f; return p; }
V3 randomPoint(Rng&r, V3 c, float r0, float r1) { for (int k = 0; k < 40; k++) { float a = r.r(0, TAU), d = r.r(r0, r1); V3 p = c + V3(cosf(a) * d, 0, sinf(a) * d); if (length(flat(p)) > PLAY_R - 4) continue; int q = cell(p); if (!nb[q] && nc[q] < 8 && dist_[0][q] < 1 << 28) return snap(p); } return snap(c); }

void init(const std::string&root) {
  auto b = readFile(root + "assets/pack/terrain.bin"); Reader r(b); r.vec(H);
  struct K { const char*n; int kind, lod; }; auto info = [](const char*n) -> K { if (!strncmp(n, "rock", 4)) return {n, 4, 1}; if (!strncmp(n, "spire", 5)) return {n, 5, 2}; for (const char*m : {"container", "generator", "fabricator", "crate", "lamp", "pipes", "tower", "wreck"}) if (!strcmp(n, m)) return {n, 3, 2}; return {n, 2, 2}; };
  std::map<std::string, int> ix; auto P = levelPlaces(); for (auto&p : P) if (!ix.count(p.mesh)) { int k = (int)ix.size(); ix[p.mesh] = k; } bvhs.resize(ix.size()); std::vector<std::string> nm(ix.size()); for (auto&i : ix) nm[i.second] = i.first; std::vector<V3> LO(ix.size()), HI(ix.size());
  parallelFor((int)nm.size(), [&](int i) { MeshAsset m; if (!loadMesh(root + "assets/pack/" + nm[i] + ".msh", m)) return; K k = info(nm[i].c_str()); int l = std::min(k.lod, (int)m.lod.size() - 1); while (l > 0 && m.lod[l].idx.empty()) l--; auto&L = m.lod[l]; Bvh&B = bvhs[i]; B.kind = k.kind; B.v.resize(L.v.size()); for (size_t q = 0; q < L.v.size(); q++) B.v[q] = L.v[q].p; B.tri.assign(L.idx.begin(), L.idx.end()); LO[i] = m.lo; HI[i] = m.hi; build(B); }, 2);
  static const V3 T[6] = {V3(.40f, .39f, .37f), V3(.30f, .31f, .32f), V3(.36f, .17f, .05f), V3(.10f, .18f, .22f), V3(.32f, .13f, .07f), V3(.38f, .37f, .34f)};
  props.clear(); for (auto&p : P) { Prop q; q.name = p.mesh; q.type = ix[p.mesh]; q.mesh = gfx::mesh(p.mesh); q.rot = rotY(p.yaw); q.scale = p.scale; q.pos = V3(p.x, terrain(p.x, p.z) + p.dy, p.z); q.w = mat(q.rot, q.pos, q.scale); q.tint = V4(T[p.tint], 1); q.tintB = V4(.06f, .06f, .065f, 1); bool al = !strncmp(p.mesh, "spire", 5); q.glow = al ? V4(1.f, 0.27f, 0.05f, 1) : V4(0.35f, 0.85f, 1.f, 1); q.lo = V3(1e9f); q.hi = V3(-1e9f); V3 l = LO[q.type], h = HI[q.type]; for (int k = 0; k < 8; k++) { V3 c = xfm(q.w, V3(k & 1 ? h.x : l.x, k & 2 ? h.y : l.y, k & 4 ? h.z : l.z)); q.lo = vmin(q.lo, c); q.hi = vmax(q.hi, c); }
    int id = (int)props.size(); props.push_back(q); for (int z = gi(q.lo.z - 1.2f); z <= gi(q.hi.z + 1.2f); z++) for (int x = gi(q.lo.x - 1.2f); x <= gi(q.hi.x + 1.2f); x++) cells[z * GC + x].push_back((u16)id);
    if (!strcmp(p.mesh, "lamp")) lamps.push_back(xfm(q.w, V3(0, 4.75f, 1.0f))); if (!strcmp(p.mesh, "fabricator")) fabs_.push_back(q.pos + q.rot * V3(0, 0, 1.15f)); if (al) growths.push_back(q.pos + V3(0, 1.4f * p.scale, 0)); if (!strcmp(p.mesh, "bunker")) bunkers.push_back(q.pos); }
  buildNav(); flow(0, snap(V3(0, 1.5f, 6)));
}
void submit(float time, float pulse) { (void)time; for (auto&p : props) { gfx::Item i; i.mesh = p.mesh; i.w = i.pw = p.w; i.tintA = p.tint; i.tintB = p.tintB; i.glow = p.glow; i.par.w = fract(p.pos.x * 0.37f + p.pos.z * 0.73f); i.glow.w = 1 + pulse; gfx::draw(i); } }
}
