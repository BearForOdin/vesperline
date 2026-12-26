#pragma pack_matrix(row_major)
#define PI 3.14159265
#define ZN 0.05
#define VMZ 0.02
cbuffer Frame : register(b0) {
  float4x4 VP, prevVP, invVP; float4x4 casVP[3];
  float4 camPos;    // w time
  float4 camR, camU, camF;       // right*tanX, up*tanY, forward (w: vm tan ratio, near blur, dt)
  float4 sunDir;    // w: wetness
  float4 sunCol;    // w: rain
  float4 sh[9];
  float4 screen;    // render w,h,1/w,1/h
  float4 outRes;    // output w,h,1/w,1/h
  float4 jitter;    // xy current (ndc), zw previous
  float4 fogA;      // density, height falloff, base height, anisotropy
  float4 fogCol;    // tint, w: ambient strength
  float4 misc;      // frame index, scan radius, wire mode, quality
  float4 scanC;     // scan centre, w: scan active
  float4 post;      // exposure, damage, shieldLow, slowmo
  float4 post2;     // scope, flash, saturation, contrast
  float4 grade;     // lift rgb, w: bloom
  float4 flashL;    // flashlight: on, cos inner, cos outer, intensity
  float4 casR;      // cascade world texel sizes
  float4 meanTex[12];
  float4 weather;   // lightning, wind, ember pulse, planet phase
};
SamplerState sLin : register(s0); SamplerState sPoint : register(s1); SamplerState sWrap : register(s2); SamplerState sAniso : register(s3); SamplerComparisonState sCmp : register(s4);
struct Inst { float4 w0,w1,w2; float4 p0,p1,p2; float4 tintA, tintB, glow; float4 par; uint4 id; }; // par: hit flash, dissolve, wet, seed ; id: bone, prevBone, flags, -
float ign(float2 p){ p += 5.588238*fmod(misc.x,64); return frac(52.9829189*frac(dot(p,float2(0.06711056,0.00583715)))); }
float3 hash3(float3 p){ p=frac(p*float3(.1031,.1030,.0973)); p+=dot(p,p.yxz+33.33); return frac((p.xxy+p.yxx)*p.zyx); }
float hash1(float3 p){ p=frac(p*.1031); p+=dot(p,p.zyx+31.32); return frac((p.x+p.y)*p.z); }
float vnoise(float3 x){ float3 i=floor(x),f=frac(x); f=f*f*(3-2*f); return lerp(lerp(lerp(hash1(i),hash1(i+float3(1,0,0)),f.x),lerp(hash1(i+float3(0,1,0)),hash1(i+float3(1,1,0)),f.x),f.y),lerp(lerp(hash1(i+float3(0,0,1)),hash1(i+float3(1,0,1)),f.x),lerp(hash1(i+float3(0,1,1)),hash1(i+float3(1,1,1)),f.x),f.y),f.z); }
float2 octE(float3 n){ n/=abs(n.x)+abs(n.y)+abs(n.z); float2 o=n.z>=0?n.xy:(1-abs(n.yx))*(n.xy>=0?1:-1); return o*0.5+0.5; }
float3 octD(float2 f){ f=f*2-1; float3 n=float3(f,1-abs(f.x)-abs(f.y)); float t=saturate(-n.z); n.xy+=n.xy>=0?-t:t; return normalize(n); }
float2 encV(float2 v){ return sign(v)*sqrt(saturate(abs(v)*4))*(127.0/255.0)+(128.0/255.0); }
float2 decV(float2 e){ e=(e-128.0/255.0)*(255.0/127.0); return sign(e)*e*e*0.25; }
bool isVM(float d){ return d>=0.3; }
float viewZ(float d){ return isVM(d) ? VMZ*0.7/max(d-0.3,1e-5) : ZN/max(d,1e-7); }
float3 rayOf(float2 uv,float d){ float2 n=float2(uv.x*2-1,1-uv.y*2)-jitter.xy; float k=isVM(d)?camR.w:1; return camF.xyz+camR.xyz*n.x*k+camU.xyz*n.y*k; }
float3 worldAt(float2 uv,float d){ return camPos.xyz+rayOf(uv,d)*viewZ(d); }
float3 shIrr(float3 n){ return max(0,sh[0].rgb*0.282095+0.488603*(sh[1].rgb*n.y+sh[2].rgb*n.z+sh[3].rgb*n.x)+1.092548*(sh[4].rgb*n.x*n.y+sh[5].rgb*n.y*n.z+sh[7].rgb*n.x*n.z)+sh[6].rgb*0.315392*(3*n.z*n.z-1)+sh[8].rgb*0.546274*(n.x*n.x-n.y*n.y)); }
float lum(float3 c){ return dot(c,float3(0.2126,0.7152,0.0722)); }
struct VSQ { float4 pos:SV_Position; float2 uv:TEXCOORD0; };
