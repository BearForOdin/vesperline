// Particles, transient lights, tracers and camera shake.
#include "game.h"
namespace fx {
struct P { V3 p, v; float size, grow, life, t, drag, grav, rot, spin; V3 col; float a; u8 type; float ex, soft; bool hit; };
struct Lt { V3 p, c; float r, life, t; }; struct Bm { V3 a, d, c; float w, wob, life, t; };
static std::vector<P> ps; static std::vector<Lt> ls; static std::vector<Bm> bm; static Rng R(99); float shake = 0; V3 eye; static float gain = 1;
static void add(const P&p) { if (ps.size() < 2600) ps.push_back(p); }
static P mk(int ty, V3 p, V3 v, float s, float g, float life, V3 c, float a) { P q{}; q.type = (u8)ty; q.p = p; q.v = v; q.size = s; q.grow = g; q.life = life; q.col = c; q.a = a; q.rot = R.r(0, TAU); q.spin = R.r(-0.6f, 0.6f); q.ex = (float)R.i(16); q.soft = 0.5f; return q; }
void clear() { ps.clear(); ls.clear(); bm.clear(); shake = 0; }
void light(V3 p, V3 c, float r, float life) { if (ls.size() < 40) ls.push_back({p, c, r, life, 0}); }
void spark(V3 p, V3 n, int k, V3 c, float sp, float size) { for (int i = 0; i < k; i++) { V3 d = normalize(n + R.dir() * 0.75f); P q = mk(1, p, d * (sp * R.r(0.25f, 1.f)), size * R.r(0.6f, 1.2f), 0, R.r(0.18f, 0.55f), c, 1); q.grav = 13; q.drag = 1.6f; q.hit = R.chance(0.5f); add(q); } }
void smoke(V3 p, V3 v, float s, float g, float life, V3 c, float a, bool hot) { P q = mk(hot ? 7 : 0, p, v, s, g, life, c, a); q.drag = 1.7f; q.grav = -0.25f; q.soft = std::max(0.25f, s * 0.8f); add(q); }
void glow(V3 p, V3 v, float s, float life, V3 c) { P q = mk(2, p, v, s, 0, life, c, 1); q.soft = s; add(q); }
void dust(V3 p, float a) { for (int i = 0; i < (int)(2 + 3 * a); i++) { V3 d = R.dir(); d.y = fabsf(d.y) * 0.35f; smoke(p + V3(0, 0.1f, 0), d * (1.4f * a), 0.18f + 0.22f * a, 0.9f * a + 0.3f, R.r(0.7f, 1.4f), V3(0.20f, 0.18f, 0.17f), 0.20f * sat(a + 0.3f)); } }
void impact(const world::Hit&h, V3 dir, float pw) {
  if (!h.kind) return; V3 n = h.n, r = normalize(dir - n * (2 * dot(dir, n)) + n * 0.6f); V3 dc = h.kind == 1 ? V3(0.19f, 0.17f, 0.16f) : h.kind == 4 ? V3(0.14f, 0.14f, 0.15f) : h.kind == 5 ? V3(0.30f, 0.25f, 0.22f) : V3(0.32f, 0.31f, 0.30f); bool metal = h.kind == 3;
  spark(h.p, r, metal ? (int)(9 * pw) : (int)(4 * pw), V3(5.5f, 3.2f, 1.3f) * (metal ? 1.4f : 0.8f), 7 * pw, 0.007f); if (metal) { glow(h.p + n * 0.02f, V3(0), 0.16f, 0.06f, V3(4, 2.4f, 1.1f)); light(h.p + n * 0.1f, V3(3, 1.7f, 0.7f), 2.4f, 0.07f); }
  for (int i = 0; i < (metal ? 1 : 3); i++) smoke(h.p + n * 0.05f, n * R.r(0.7f, 2.4f) * pw + R.dir() * 0.5f, 0.05f, 0.55f * pw, R.r(0.45f, 1.0f), dc, metal ? 0.18f : 0.36f); if (!metal) for (int i = 0; i < 4; i++) { P q = mk(1, h.p, normalize(n + R.dir() * 0.7f) * R.r(1.5f, 5.f), 0.010f, 0, R.r(0.3f, 0.7f), dc * 0.9f, 0.7f); q.grav = 14; add(q); }
  if (h.prop < 0 || h.kind != 5) gfx::decal(h.p, n, 0.055f + 0.05f * pw, 0, R.r(0, TAU));
}
void ichor(V3 p, V3 d, float a) { for (int i = 0; i < (int)(5 * a) + 2; i++) { P q = mk(1, p, normalize(d * 0.7f + R.dir()) * R.r(1.5f, 6.5f), R.r(0.008f, 0.018f), 0, R.r(0.25f, 0.7f), V3(5.0f, 1.35f, 0.28f), 1); q.grav = 11; q.drag = 1; q.hit = true; add(q); } for (int i = 0; i < 2; i++) smoke(p, d * 0.6f + R.dir() * 0.6f, 0.06f, 0.5f * a, 0.5f, V3(0.13f, 0.05f, 0.035f), 0.42f); glow(p, d * 0.5f, 0.14f * a, 0.09f, V3(3.5f, 0.9f, 0.2f)); }
void muzzle(V3 p, V3 d, V3 c, float s, bool vm) { P q = mk(8, p, d * 0.4f, s, 0, 0.045f, c, 1); q.ex = R.f(); q.soft = 0.01f; add(q); glow(p, d, s * 1.7f, 0.05f, c * 0.35f); if (!vm) glow(p, d, s * 0.7f, 0.06f, c); light(p + d * 0.2f, c * 1.6f, 7, 0.06f); if (R.chance(0.6f)) smoke(p + d * 0.1f, d * 1.6f + V3(0, 0.3f, 0), 0.03f, 0.35f, 0.5f, V3(0.4f), 0.09f); }
void tracer(V3 a, V3 b, V3 c, float w, float life) { V3 d = b - a; float L = length(d); if (L < 1) return; d = d * (1 / L); P q = mk(3, a, d * 260, w, 0, std::min(life, L / 260), c, 1); q.ex = std::min(3.2f, L * 0.3f); q.soft = 0.1f; add(q); }
void rail(V3 a, V3 b, V3 c) { bm.push_back({a, b - a, c, 0.055f, 0.05f, 0.28f, 0}); V3 d = b - a; float L = length(d); int n = std::min(46, (int)(L * 0.9f)); for (int i = 0; i < n; i++) { float t = (i + R.f()) / n; V3 o = R.dir() * 0.05f; glow(a + d * t + o, o * 5.f, 0.05f, R.r(0.3f, 0.9f), c * 0.5f); } }
void arc(V3 a, V3 b, V3 c, float w, float life, int seed) { Rng q(seed); V3 d = b - a; float L = length(d); int n = clampT((int)(L * 1.4f) + 2, 3, 14); V3 pv = a; for (int i = 1; i <= n; i++) { V3 p = a + d * (i / (float)n); if (i < n) p += q.dir() * std::min(0.42f, L * 0.06f); bm.push_back({pv, p - pv, c, w, 0.25f, life, 0}); pv = p; } }
void beam(V3 a, V3 b, V3 c, float w, float wob) { bm.push_back({a, b - a, c, w, wob, 0, 0}); }
void shock(V3 p, V3 n, float r, V3 c, float life) { P q = mk(6, p, n, 0.2f, r / life, life, c, 1); q.ex = 0.16f; q.drag = 0; q.spin = 0; add(q); }
void explosion(V3 p, V3 n, float r, V3 c) {
  light(p + n * 0.5f, c * 26.f, r * 4.2f, 0.32f); glow(p + n * 0.2f, V3(0), r * 1.5f, 0.12f, c * 5.f); for (int i = 0; i < 9; i++) { V3 d = normalize(R.dir() + n * 0.6f); P q = mk(4, p + d * (r * 0.12f), d * (r * R.r(1.2f, 3.0f)), r * R.r(0.16f, 0.30f), r * 0.75f, R.r(0.25f, 0.5f), c * 1.5f, 1); q.drag = 4.5f; q.soft = 0.6f; add(q); }
  for (int i = 0; i < 11; i++) { V3 d = normalize(R.dir() + n * 0.8f); smoke(p + d * (r * 0.15f), d * (r * R.r(0.6f, 1.9f)) + V3(0, 0.8f, 0), r * R.r(0.18f, 0.3f), r * 0.34f, R.r(1.1f, 2.6f), V3(0.10f, 0.09f, 0.09f), 0.55f, i < 6); } spark(p, n, 26, c * 3.2f, r * 5.5f, 0.016f); for (int i = 0; i < 8; i++) { float a = R.r(0, TAU); smoke(p + V3(0, 0.12f, 0), V3(cosf(a), 0.05f, sinf(a)) * (r * R.r(1.8f, 3.2f)), 0.25f, r * 0.42f, R.r(0.7f, 1.3f), V3(0.22f, 0.20f, 0.19f), 0.24f); }
  shock(p + n * 0.1f, n, r * 1.35f, c * 1.4f, 0.28f); gfx::decal(p, n, r * 0.62f, 1, R.r(0, TAU)); kick(p, sat(r * 0.17f), r * 9);
}
void casing(V3 p, V3 v) { P q = mk(1, p, v, 0.0045f, 0, 0.8f, V3(0.9f, 0.62f, 0.26f), 1); q.grav = 12; q.ex = -1; q.hit = true; add(q); }
void kick(V3 p, float a, float rad) { float d = dist(p, eye); shake = std::min(1.f, shake + a * sat(1 - d / rad)); }
void update(float dt) {
  shake = std::max(0.f, shake - dt * 1.7f); for (size_t i = 0; i < ps.size();) { P&p = ps[i]; p.t += dt; if (p.t >= p.life) { ps[i] = ps.back(); ps.pop_back(); continue; } p.v.y -= p.grav * dt; if (p.drag > 0) p.v *= expf(-p.drag * dt); p.p += p.v * dt; p.size += p.grow * dt * (p.type == 6 ? 1.f : (1 - p.t / p.life * 0.6f)); p.rot += p.spin * dt; if (p.hit) { float g = world::terrain(p.p.x, p.p.z); if (p.p.y < g + 0.01f && p.v.y < 0) { p.p.y = g + 0.01f; p.v = V3(p.v.x * 0.4f, -p.v.y * 0.35f, p.v.z * 0.4f); } } i++; }
  for (size_t i = 0; i < ls.size();) { ls[i].t += dt; if (ls[i].t >= ls[i].life) { ls[i] = ls.back(); ls.pop_back(); } else i++; } for (size_t i = 0; i < bm.size();) { bm[i].t += dt; if (bm[i].t > bm[i].life) { bm[i] = bm.back(); bm.pop_back(); } else i++; }
}
void submit() {
  gain = 1.25f / std::max(0.6f, G.frame.exposure); for (auto&p : ps) { gfx::Prt q; float t = p.t / p.life; q.p = p.p; q.size = p.size; q.rot = p.rot; q.v = p.v; q.par = V4(p.type, t, p.soft, p.ex); float a = p.a; V3 c = p.col; switch (p.type) { case 0: case 7: a *= smooth(0, 0.08f, t) * (1 - t); break; case 1: q.v = p.v * 0.028f; if (length2(q.v) < 1e-5f) q.v = V3(0, 0.004f, 0); a *= 1 - t * t; if (p.ex < 0) { q.v = V3(sinf(p.t * 40), cosf(p.t * 31), 0.3f) * 0.016f; c = c * 0.35f; } else c = c * gain; break; case 2: a *= sq(1 - t); c = c * gain; break; case 3: q.p = p.p; q.v = normalize(p.v) * p.ex; c = c * gain; break; case 4: c = c * gain * 1.6f; break; case 6: a *= sq(1 - t); c = c * gain; break; case 8: a *= 1 - t * 0.5f; c = c * gain; break; } q.col = V4(c, a); gfx::prt(q); }
  for (auto&l : ls) gfx::light(l.p, l.r, l.c * (gain * sq(1 - l.t / l.life)), 0.1f); for (auto&b : bm) { gfx::Prt q; q.p = b.a; q.v = b.d; q.size = b.w * (b.life > 0 ? 1 - 0.6f * b.t / b.life : 1); q.rot = 0; q.col = V4(b.c * gain, b.life > 0 ? sq(1 - b.t / b.life) : 1); q.par = V4(5, 0, 0.1f, b.wob); gfx::prt(q); }
}
}
