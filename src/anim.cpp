// Procedural animation: two-bone IK limbs, planted footsteps, aim and recoil layers. Output is skin matrices in model space.
#include "game.h"
namespace anim {
static M4 about(const M3&R, V3 rest, V3 to) { return mat(R, to - R * rest); }                 // rotate around a rest joint and place it at 'to'
void limb(M4&u, M4&l, V3 h, V3 k, V3 f, V3 Hh, V3 F, V3 poleRest, V3 pole, V3*knee) {
  float a = length(k - h), b = length(f - k); V3 d = F - Hh; float L = length(d); V3 n = L > 1e-5f ? d * (1 / L) : V3(0, -1, 0); float D = clampf(L, fabsf(a - b) + 0.01f, (a + b) * 0.9985f); F = Hh + n * D;
  V3 p = pole - n * dot(pole, n); p = length2(p) > 1e-8f ? normalize(p) : normalize(cross(n, V3(1, 0, 0.01f))); float x = (a * a - b * b + D * D) / (2 * D), y = sqrtf(std::max(0.f, a * a - x * x)); V3 K = Hh + n * x + p * y; if (knee) *knee = K;
  u = about(basisZY(K - Hh, pole) * transpose(basisZY(k - h, poleRest)), h, Hh); l = about(basisZY(F - K, pole) * transpose(basisZY(f - k, poleRest)), k, K);
}
u32 stepFeet(Feet&f, int n, const V3*home, V3 vel, float dt, float trigger, float dur, float lift, const u8*group) {
  // a foot lifts once it is 'trigger' behind the body and lands about as far ahead of it, so the weight stays over the legs
  V3 fv = flat(vel); float sp = length(fv); dur = std::min(dur, 1.7f * trigger / std::max(0.1f, sp)); V3 lead = fv * (trigger * 0.85f * sat(sp / 1.2f) / std::max(0.1f, sp));
  u32 landed = 0; if (!f.init) { for (int i = 0; i < n; i++) { f.pos[i] = home[i]; f.t[i] = 1; } f.init = true; } int moving[2] = {}; for (int i = 0; i < n; i++) if (f.t[i] < 1) moving[group[i]]++;
  for (int i = 0; i < n; i++) { if (f.t[i] < 1) { f.t[i] += dt / dur; float t = sat(f.t[i]); V3 tgt = home[i] + fv * (dur * (1 - t)) + lead; float g = world::floorY(V3(tgt.x, home[i].y, tgt.z), 0.9f, 1.6f); tgt.y = g > -1e8f ? g : home[i].y; f.to[i] = tgt; float s = t * t * (3 - 2 * t); f.pos[i] = lerp(f.from[i], tgt, s); f.pos[i].y += lift * sinf(PI * t); if (f.t[i] >= 1) { f.pos[i] = tgt; landed |= 1u << i; } }
    else { V3 e = home[i] - f.pos[i]; float d = length(flat(e)); bool far_ = d > trigger * 2.6f; if (far_ && d > trigger * 7) { f.pos[i] = home[i]; continue; } if ((d > trigger && !moving[group[i] ^ 1]) || far_ || fabsf(e.y) > lift * 3) { f.from[i] = f.pos[i]; f.to[i] = home[i]; f.t[i] = 0; moving[group[i]]++; } else if (fabsf(e.y) > 0.01f) { float g = world::floorY(V3(f.pos[i].x, home[i].y, f.pos[i].z), 0.9f, 1.6f); if (g > -1e8f) f.pos[i].y = damp(f.pos[i].y, g, 22, dt); } } }
  return landed;
}
// ------------------------------------------------------------------ people
static float curve(float v, const float (*k)[2], int n) { if (v <= k[0][0]) return k[0][1]; for (int i = 1; i < n; i++) if (v < k[i][0]) return lerp(k[i - 1][1], k[i][1], (v - k[i - 1][0]) / (k[i][0] - k[i - 1][0])); return k[n - 1][1]; }
float cadence(float v) { static const float k[][2] = {{0, 0.62f}, {1.4f, 1.00f}, {3.5f, 1.45f}, {7.2f, 1.85f}}; return curve(v, k, 4); }
float duty(float v) { static const float k[][2] = {{0, 0.62f}, {1.4f, 0.60f}, {2.0f, 0.52f}, {3.5f, 0.36f}, {7.2f, 0.25f}}; return curve(v, k, 5); }
u32 walk(Gait&g, float&phase, V3 pos, float yaw, V3 vel, bool ground, float crouch, float dt) {
  vel = flat(vel); float sp = length(vel); u32 landed = 0; bool go = ground && sp > (g.moving ? 0.22f : 0.35f); V3 fw(sinf(yaw), 0, cosf(yaw)), rt(cosf(yaw), 0, -sinf(yaw)); V3 dir = sp > 0.05f ? vel * (1 / sp) : fw;
  // the hips turn toward the way of travel, forwards or backwards, while the chest keeps facing the target
  float df = dot(dir, fw), ds = dot(dir, rt); if (df < -0.30f) g.rev = true; else if (df > -0.05f) g.rev = false; float hy = go ? clampf(g.rev ? atan2f(-ds, -df) : atan2f(ds, df), -0.95f, 0.95f) : 0; g.hip = damp(g.hip, hy, 8, dt); float fy = yaw + g.hip;
  float mv = sat(sp * 1.2f), run = smooth(2.f, 6.f, sp), cad = cadence(sp), du = duty(sp), L = sp * du / cad; float wide = lerp(0.125f, 0.09f, sat(sp / 6)) + 0.03f * crouch; V3 hr(cosf(fy), 0, -sinf(fy)), hf(sinf(fy), 0, cosf(fy));
  auto home = [&](int s, float u) { V3 p = pos + hr * (s ? -wide : wide) + hf * lerp(0.13f, 0.07f, mv); if (go) p += dir * (lerp(-0.04f, -0.17f, run) * mv + L * (0.5f - u)); else p += hf * ((s ? 0.10f : -0.06f) * (0.35f + crouch)); return p; };
  auto floor_ = [&](V3 p) { float y = world::floorY(V3(p.x, pos.y, p.z), 0.45f, 0.6f); return y > -1e8f ? y : pos.y; };
  if (g.init && length2(flat(g.at[0] + g.at[1]) * 0.5f - flat(pos)) > 1.6f) g.init = false; if (!g.init || !ground) { for (int s = 0; s < 2; s++) { g.at[s] = home(s, 0.5f); if (ground) g.at[s].y = floor_(g.at[s]); g.up[s] = damp(g.up[s], 0, 12, dt); g.roll[s] = damp(g.roll[s], 0, 12, dt); g.yaw[s] = fy; g.plant[s] = true; g.q[s] = 1; } g.init = true; g.moving = false; g.air = !ground; g.drop = damp(g.drop, 0, 10, dt); return 0; }
  if (g.air) { g.air = false; for (int s = 0; s < 2; s++) g.at[s].y = floor_(g.at[s]); }   // just landed: the feet still have the height of the last frame in the air
  if (go) {
    if (!g.moving) { int s = dot(g.at[0] - g.at[1], dir) <= 0 ? 0 : 1; if (g.q[1 - s] < 1) s = 1 - s; phase = floorf(phase) + du - (s ? 0.5f : 0.f) + 1e-4f; g.moving = true; } else phase += dt * cad;
    float fwd = clampf(dot(dir, hf), -1, 1), off = lerp(0.78f, 1.02f, run) * (fwd > 0 ? lerp(0.45f, 1, fwd) : 0.35f), hit = -lerp(0.30f, 0.05f, run) * std::max(0.f, fwd);
    for (int s = 0; s < 2; s++) { float t = fract(phase + (s ? 0.5f : 0.f));
      if (t < du) { float u = t / du; if (!g.plant[s]) { g.plant[s] = true; landed |= 1u << s; g.at[s].y = floor_(g.at[s]); } g.q[s] = 1; V3 id = home(s, u), e = flat(g.at[s] - id); float d = length(e); if (d > 0.30f) { V3 k = id + e * (0.30f / d); g.at[s].x = k.x; g.at[s].z = k.z; } float r = hit * (1 - smooth(0, 0.16f, u)) + off * smooth(0.50f, 1.f, u); g.roll[s] = damp(g.roll[s], r, 40, dt); g.up[s] = damp(g.up[s], 0, 40, dt); }
      else { float q = (t - du) / (1 - du); if (g.plant[s]) { g.plant[s] = false; g.from[s] = g.at[s]; g.upFrom[s] = g.up[s]; g.yawFrom[s] = g.yaw[s]; } g.q[s] = q; V3 to = home(s, 0) + vel * ((1 - t) / cad); to.y = floor_(to); float w = std::min(1.f, q * 1.07f), e = w * w * (3 - 2 * w); g.at[s] = lerp(g.from[s], to, e); if (to.y > g.from[s].y) g.at[s].y = lerp(g.from[s].y, to.y, smooth(0, 0.6f, q)); g.up[s] = g.upFrom[s] * (1 - q) + lerp(0.075f, 0.27f, run) * sinf(PI * powf(q, 0.9f)); g.yaw[s] = g.yawFrom[s] + wrapPi(fy - g.yawFrom[s]) * e; g.roll[s] = damp(g.roll[s], lerp(off, hit, smooth(0.25f, 0.92f, q)), 40, dt); } }
  } else {   // standing: step back to a natural stance one foot at a time
    if (g.moving) { g.moving = false; for (int s = 0; s < 2; s++) if (!g.plant[s]) { g.from[s] = g.at[s]; g.upFrom[s] = g.up[s]; g.yawFrom[s] = g.yaw[s]; g.q[s] = 0; } }
    for (int s = 0; s < 2; s++) { V3 h = home(s, 0.5f); if (g.q[s] >= 1) { float d = length(flat(g.at[s] - h)), a = fabsf(wrapPi(g.yaw[s] - fy)); if ((d > 0.13f || a > 0.5f) && g.q[1 - s] >= 1) { g.q[s] = 0; g.from[s] = g.at[s]; g.upFrom[s] = g.up[s]; g.yawFrom[s] = g.yaw[s]; g.plant[s] = false; } }
      if (g.q[s] < 1) { g.q[s] = std::min(1.f, g.q[s] + dt / 0.30f); float q = g.q[s], e = q * q * (3 - 2 * q); h.y = floor_(h); g.at[s] = lerp(g.from[s], h, e); g.up[s] = g.upFrom[s] * (1 - e) + 0.06f * sinf(PI * q); g.yaw[s] = g.yawFrom[s] + wrapPi(fy - g.yawFrom[s]) * e; if (q >= 1) { g.plant[s] = true; landed |= 1u << s; } } else { g.up[s] = damp(g.up[s], 0, 30, dt); g.at[s].y = damp(g.at[s].y, floor_(g.at[s]), 20, dt); } g.roll[s] = damp(g.roll[s], 0, 14, dt); }
  }
  float lo = std::min(g.at[0].y, g.at[1].y) - pos.y; g.drop = damp(g.drop, clampf(lo, -0.28f, 0.f) * 0.8f, 9, dt); g.sp = sp; return landed;
}
void human(const MeshAsset&m, const HumanPose&p, M4*o, M4*gunOut) {
  auto h = [&](int i) { return m.bones[i].head; }; auto tl = [&](int i) { return m.bones[i].tail; };
  float sp = length(flat(p.vel)); float hy = p.gait ? p.gait->hip * (1 - p.down) : 0; V3 dir = rotY(-hy) * (sp > 0.05f ? flat(p.vel) * (1 / sp) : V3(0, 0, 1)); float run = smooth(2.f, 6.f, sp), mv = sat(sp * 1.2f); float ph = p.phase * TAU; float alive = 1 - p.down;
  // walking: highest over the standing leg. running: lowest there, highest in the air between steps
  float mid = ph - PI * duty(sp), bob = mv * lerp(0.017f, -0.036f, run) * cosf(mid * 2), sway = cosf(mid) * mv, twist = cosf(ph + 0.6f * run) * mv * (0.09f + 0.08f * run);
  float cr = std::max(p.crouch, p.down * 0.6f); V3 hip(sway * 0.022f, 0.97f - 0.33f * cr - 0.045f * run - 0.030f * mv + bob + 0.004f * sinf(p.time * 1.7f) - 0.05f * p.air + (p.gait ? p.gait->drop : 0.f), -0.03f - 0.05f * cr + 0.03f * run); float lean = (0.06f + (0.20f + 0.14f * p.relax) * run) * mv;
  M3 pr = rotY(hy - twist) * rotX(lean * dir.z * 0.6f + 0.20f * cr) * rotZ(-lean * dir.x * 0.5f + 0.045f * sway);
  if (p.down > 0) { float d = smooth(0, 1, p.down); hip = lerp(hip, V3(0.05f, 0.30f, -0.12f), d); pr = lerpRot(pr, rotX(0.45f) * rotZ(0.12f), d); }
  o[0] = about(pr, h(0), hip + pr * V3(0, 0.03f, 0)); M4 PV = o[0];
  float up = p.aimPitch * alive; V3 s0 = xfm(PV, h(1)); M3 sr = rotY(-hy * 0.45f) * pr * rotX(-0.10f * cr - 0.30f * up - 0.06f - lean * 0.2f) * rotY(twist * 0.8f + 0.10f * alive) * rotZ(-0.05f * sway) * rotX(0.10f * p.flinch + 0.45f * p.down); o[1] = about(sr, h(1), s0);
  M3 base = lerpRot(rotX(lean * (0.45f + 0.75f * p.relax) * dir.z), pr, 0.3f); V3 c0 = xfm(o[1], h(2)); M3 ch = lerpRot(base, ident3(), 0.5f) * rotY(0.22f * (1 - p.relax) * alive) * rotX(-0.45f * up + 0.04f * sinf(p.time * 1.7f) * 0.4f + 0.14f * p.flinch - 0.05f * p.recoil + 0.7f * p.down) * rotY(twist * (0.5f + 0.5f * p.relax)); o[2] = about(ch, h(2), c0);
  V3 n0 = xfm(o[2], h(3)); M3 hr = rotY(p.lookYaw) * rotX(-up * 0.95f + 0.5f * p.down + 0.05f * p.flinch) * rotZ(-0.10f * (1 - p.relax) * alive); o[3] = about(hr, h(3), n0);
  // legs: the foot turns about the ball of the foot as the heel comes up, and about the heel as it lands
  M3 inv = transpose(rotY(p.yaw)); for (int s = 0; s < 2; s++) { int b = s ? 13 : 10; float side = s ? -1.f : 1.f; V3 fp(side * (0.115f + 0.03f * cr), 0.11f, -0.01f); float pitch = 0, fy = 0;
      if (p.gait) { const auto&g = *p.gait; pitch = g.roll[s]; fy = wrapPi(g.yaw[s] - p.yaw); V3 ball = inv * (g.at[s] - p.pos); ball.y += g.up[s] + (pitch < 0 ? 0.22f * sinf(-pitch) : 0); fp = ball + rotY(fy) * (rotX(pitch) * V3(-side * 0.01f, 0.11f, -0.14f)); }
      if (p.air > 0) { V3 a(side * 0.12f, 0.34f + (s ? 0.10f : 0.f), s ? 0.14f : -0.20f); fp = lerp(fp, a, p.air); pitch = lerp(pitch, 0.5f, p.air); } if (cr > 0 && mv < 0.3f) { float k = cr * (1 - mv) * (1 - p.down); fp.y += s ? 0 : 0.05f * k; pitch = lerp(pitch, s ? 0.f : 0.5f, k); } if (p.down > 0) { fp = lerp(fp, s ? V3(-0.20f, 0.11f, 0.42f) : V3(0.16f, 0.09f, -0.38f), p.down); pitch = lerp(pitch, s ? 0.f : 1.2f, p.down); fy *= alive; }
      V3 H = xfm(PV, h(b)); V3 kn; limb(o[b], o[b + 1], h(b), h(b + 1), h(b + 2), H, fp, V3(0, 0, 1), rotY((hy + fy) * 0.5f) * V3(side * 0.10f, 0.1f, 1), &kn); V3 an = xfm(o[b + 1], h(b + 2)); o[b + 2] = about(rotY(fy) * rotX(pitch), h(b + 2), an); }
  // weapon held off the chest, hands solved onto it
  M3 aim = rotY(0.0f) * rotX(-up); M3 low = rotY(-0.55f) * rotX(0.62f); float rl = std::max(p.relax, p.down); M3 gr = lerpRot(aim, low, rl); V3 gp = c0 + aim * lerp(V3(0.115f, 0.115f, 0.300f), V3(0.13f, 0.12f, 0.28f), rl); gp = lerp(gp, c0 + V3(0.14f, -0.12f, 0.26f), rl); gp += gr * V3(0, 0.006f, -0.05f) * p.recoil + V3(-0.014f * sway * (1 + run), -bob * 0.25f, 0); float re = p.reload; if (re >= 0) { float k = smooth(0, 0.15f, re) * (1 - smooth(0.85f, 1, re)); gr = gr * rotZ(0.45f * k) * rotX(-0.30f * k); gp += V3(-0.02f, -0.05f, -0.04f) * k; }
  M4 g = mat(gr, gp); if (gunOut) *gunOut = g; V3 sup(0, 0.06f, 0.26f), magP(0, 0, 0.12f); if (p.gun && p.gun->sockets.size() > 4) { sup = p.gun->sockets[1].xyz(); magP = p.gun->sockets[4].xyz(); }
  { M3 R = gr * rotX(-PI * 0.5f) * rotY(0.1f); V3 w = xfm(g, V3(0.004f, 0.000f, 0)) - R * ((tl(6) - h(6)) * 0.62f); V3 S = xfm(o[2], h(4)); limb(o[4], o[5], h(4), h(5), h(6), S, w, V3(0, 0, -1), V3(0.75f, -0.8f, -0.35f)); o[6] = about(R, h(6), xfm(o[5], h(6))); }
  { V3 tg = sup + V3(0, -0.035f, 0); M3 R = gr * rotY(-0.5f) * rotZ(PI * 0.5f * 0.92f); if (re >= 0) { float k = smooth(0.10f, 0.24f, re) * (1 - smooth(0.74f, 0.88f, re)); float dn = smooth(0.24f, 0.40f, re) * (1 - smooth(0.46f, 0.62f, re)); tg = lerp(tg, magP + V3(0, -0.05f - 0.24f * dn, -0.10f * dn), k); } V3 w = xfm(g, tg) - R * ((tl(9) - h(9)) * 0.60f); V3 S = xfm(o[2], h(7)); limb(o[7], o[8], h(7), h(8), h(9), S, w, V3(0, 0, -1), V3(-0.65f, -0.9f, -0.15f)); o[9] = about(R, h(9), xfm(o[8], h(9))); }
}
void fpArms(const MeshAsset&m, V3 lh, const M3&lr, V3 er, V3 el, float roll, M4*o) {
  o[0] = mat(rotZ(roll), V3(0)); auto fore = [&](int b, const M4&hand, V3 elbow) { V3 w = xfm(hand, m.bones[b].head); V3 r = m.bones[b].tail - m.bones[b].head; o[b] = about(basisZY(elbow - w, V3(0, 1, 0)) * transpose(basisZY(r, V3(0, 1, 0))), m.bones[b].head, w); }; fore(1, o[0], er); o[2] = mat(lr, lh); fore(3, o[2], el);
}
// ------------------------------------------------------------------ the Ossar
static V3 local(const M4&inv, V3 p) { return xfm(inv, p); }
static void leg(const MeshAsset&m, M4*o, int b, const M4&body, V3 footL, float limp, V3 curl) { const auto&B = m.bones; V3 h = B[b].head, k = B[b + 1].head, f = B[b + 1].tail; V3 ax = normalize(f - h), pr = normalize((k - h) - ax * dot(k - h, ax)); V3 H = xfm(body, h); V3 F = limp > 0 ? lerp(footL, H + curl, limp) : footL; V3 pole = rotOf(body) * pr; limb(o[b], o[b + 1], h, k, f, H, F, pr, pole); }
void skitter(const MeshAsset&m, const AlienPose&p, M4*o) {
  M4 iv = inverse(p.w); float br = sinf(p.time * 9 + p.w.m[0][3]) * 0.008f; M3 r = rotX(-p.pitch * 0.5f + 0.30f * p.attack) * rotZ(sinf(p.time * 14) * 0.05f * sat(p.speed / 5)); V3 h = m.bones[0].head; M4 b = about(r, h, h + V3(0, br + 0.03f * sinf(p.time * 17) * sat(p.speed / 5) - 0.10f * p.attack - 0.12f * p.limp, 0)); o[0] = b; o[1] = about(rotOf(b) * rotY(p.twist) * rotX(-0.25f * p.attack + 0.08f * sinf(p.time * 5)), m.bones[1].head, xfm(b, m.bones[1].head));
  for (int i = 0; i < 4; i++) { V3 f = local(iv, p.feet[i]); float s = i & 1 ? -1.f : 1.f; leg(m, o, 2 + i * 2, b, f, p.limp, V3(0.20f * s, 0.10f, i < 2 ? 0.24f : -0.24f)); }
}
void warden(const MeshAsset&m, const AlienPose&p, M4*o, M4*gunOut) {
  const auto&B = m.bones; M4 iv = inverse(p.w); float sw = sat(p.speed / 3); V3 h = B[0].head; M4 b = about(rotX(0.06f * sw) * rotZ(0.03f * sinf(p.time * 4) * sw), h, h + V3(0, 0.012f * sinf(p.time * 1.9f) - 0.04f * sw - 0.35f * p.limp, 0)); o[0] = b;
  M3 tr = rotY(p.twist) * rotX(0.10f - p.pitch * 0.5f + 0.5f * p.limp - 0.12f * p.attack) * rotZ(0.02f * sinf(p.time * 1.3f)); M4 T = about(tr, B[1].head, xfm(b, B[1].head)); o[1] = T; M3 aim = rotY(p.twist) * rotX(-p.pitch); o[2] = about(lerpRot(aim, tr, 0.3f + 0.7f * p.limp) * rotX(0.05f * sinf(p.time * 2.3f)), B[2].head, xfm(T, B[2].head));
  M3 gr = lerpRot(aim, rotY(p.twist - 0.4f) * rotX(0.75f), std::max(p.limp, p.guard)); V3 gp = xfm(T, V3(0.17f, 1.50f, 0.30f)) + gr * V3(0, 0, -0.07f * p.attack); M4 g = mat(gr, gp); if (gunOut) *gunOut = g;
  for (int s = 0; s < 2; s++) { int u = s ? 5 : 3; V3 a = B[u].head, k = B[u + 1].head, f = B[u + 1].tail; V3 pr(s ? -0.4f : 0.4f, -0.5f, -0.8f); V3 tgt = xfm(g, s ? V3(0.01f, 0.01f, 0.34f) : V3(0.02f, 0.0f, -0.02f)); V3 S = xfm(T, a); if (p.limp > 0) tgt = lerp(tgt, S + V3(s ? -0.25f : 0.25f, -0.5f, 0.1f), p.limp); limb(o[u], o[u + 1], a, k, f, S, tgt, normalize(pr), tr * normalize(V3(s ? -0.8f : 0.8f, -0.6f, -0.3f))); }
  for (int i = 0; i < 3; i++) leg(m, o, 7 + i * 2, b, local(iv, p.feet[i]), p.limp, i == 2 ? V3(0, -0.5f, -0.5f) : V3(i ? -0.5f : 0.5f, -0.5f, 0.35f));
}
void bulwark(const MeshAsset&m, const AlienPose&p, M4*o) {
  const auto&B = m.bones; M4 iv = inverse(p.w); float sw = sat(p.speed / 3); V3 h = B[0].head; float rear = p.attack; M3 r = rotX(-0.45f * rear + 0.06f * sw + 0.25f * p.limp) * rotZ(0.05f * sinf(p.time * 3.2f) * sw); M4 b = about(r, h, h + V3(0, 0.02f * sinf(p.time * 1.3f) + 0.15f * rear - 0.5f * p.limp, 0)); o[0] = b; o[1] = about(rotOf(b) * rotY(p.twist) * rotX(-p.pitch * 0.6f + 0.3f * rear), B[1].head, xfm(b, B[1].head));
  for (int s = 0; s < 2; s++) { int u = s ? 4 : 2; float q = s ? -1.f : 1.f; V3 f = local(iv, p.feet[s]); V3 g = V3(q * 0.52f, 0.62f, 1.25f); f = lerp(f, g, p.guard * (1 - rear)); f = lerp(f, V3(q * 0.9f, 2.7f, 1.1f), rear); leg(m, o, u, b, f, p.limp, V3(q * 0.7f, -0.9f, 0.8f)); }
  for (int s = 0; s < 2; s++) leg(m, o, 6 + s * 2, b, local(iv, p.feet[2 + s]), p.limp, V3(s ? -0.4f : 0.4f, -0.8f, -0.4f));
}
void seer(const MeshAsset&m, const AlienPose&p, M4*o) {
  const auto&B = m.bones; M3 r = rotX(-p.pitch * 0.8f + 0.9f * p.limp) * rotZ(0.06f * sinf(p.time * 1.1f)); M4 b = about(r, B[0].head, B[0].head); o[0] = b; V3 lag = transpose(rotOf(p.w)) * p.lag;
  for (int i = 0; i < 5; i++) { int u = 1 + i * 2; float t = p.time * (1.3f + 0.13f * i) + i * 1.7f; V3 a = xfm(b, B[u].head); V3 d1 = normalize(rotOf(b) * (B[u].tail - B[u].head) + V3(0.09f * sinf(t), 0, 0.09f * cosf(t * 1.1f)) - lag * 0.045f); M3 R1 = basisZY(d1, V3(0, 0, 1)) * transpose(basisZY(B[u].tail - B[u].head, V3(0, 0, 1))); o[u] = about(R1, B[u].head, a); V3 k = xfm(o[u], B[u + 1].head); V3 d2 = normalize(R1 * (B[u + 1].tail - B[u + 1].head) + V3(0.17f * sinf(t - 1), 0, 0.17f * cosf(t * 1.1f - 1)) - lag * 0.10f); o[u + 1] = about(basisZY(d2, V3(0, 0, 1)) * transpose(basisZY(B[u + 1].tail - B[u + 1].head, V3(0, 0, 1))), B[u + 1].head, k); }
}
void cantor(const MeshAsset&m, const AlienPose&p, M4*o) {
  const auto&B = m.bones; M4 iv = inverse(p.w); V3 h = B[0].head; float sw = sat(p.speed / 2.5f); M3 r = rotX(0.05f * sinf(p.time * 0.9f) - 0.22f * p.attack + 0.3f * p.limp) * rotZ(0.03f * sinf(p.time * 1.4f) * (0.4f + sw)); M4 b = about(r, h, h + V3(0.1f * sinf(p.time * 0.7f), 0.12f * sinf(p.time * 1.1f) + 0.5f * p.attack - 3.2f * p.limp, 0)); o[0] = b; o[1] = about(rotY(p.twist) * rotX(-p.pitch) * rotX(0.03f * sinf(p.time * 2)), B[1].head, xfm(b, B[1].head));
  for (int i = 0; i < 6; i++) { float s = i & 1 ? -1.f : 1.f; leg(m, o, 2 + i * 2, b, local(iv, p.feet[i]), p.limp * 0.7f, V3(s * 3.2f, -2.2f, (1 - i / 2) * 1.8f)); }
}
void pod(const MeshAsset&m, float open, M4*o) { o[0] = ident4(); for (int i = 1; i < 4; i++) { V3 h = m.bones[i].head; V3 out = normalize(flat(h)); V3 ax = cross(V3(0, 1, 0), out); o[i] = about(rotAxis(normalize(ax), open * 1.45f), h, h); } }
}
