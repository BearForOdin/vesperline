// Signed distance field sculpting kit. Negative inside. Everything in metres.
#pragma once
#include "core.h"
inline float smin(float a,float b,float k){ float h=std::max(k-fabsf(a-b),0.f)/k; return std::min(a,b)-h*h*k*0.25f; }
inline float smax(float a,float b,float k){ return -smin(-a,-b,k); }
inline float cham(float a,float b,float r){ return std::max(std::max(a,b),(a+b+r)*0.70710678f); }   // chamfered intersection
inline float sSphere(V3 p,V3 c,float r){return length(p-c)-r;}
inline float sEll(V3 p,V3 c,V3 r){ p=p-c; float k0=length(p/r),k1=length(p/(r*r)); return k1<1e-6f?-std::min(r.x,std::min(r.y,r.z)):k0*(k0-1)/k1; }
inline float sBox(V3 p,V3 c,V3 h,float r=0){ V3 q=vabs(p-c)-(h-V3(r)); return length(vmax(q,V3(0.f)))+std::min(std::max(q.x,std::max(q.y,q.z)),0.f)-r; }
inline float sCap(V3 p,V3 a,V3 b,float r){ V3 pa=p-a,ba=b-a; float h=sat(dot(pa,ba)/dot(ba,ba)); return length(pa-ba*h)-r; }
inline float sCone(V3 p,V3 a,V3 b,float r1,float r2){ V3 pa=p-a,ba=b-a; float h=sat(dot(pa,ba)/dot(ba,ba)); return length(pa-ba*h)-lerp(r1,r2,h); }
inline float sSeg(V3 p,V3 a,V3 b){ return sCap(p,a,b,0); }
inline float sCylZ(V3 p,V3 c,float r,float hl,float b=0){ p=p-c; float dx=sqrtf(p.x*p.x+p.y*p.y)-r+b,dy=fabsf(p.z)-hl+b; return std::min(std::max(dx,dy),0.f)+sqrtf(sq(std::max(dx,0.f))+sq(std::max(dy,0.f)))-b; }
inline float sCylY(V3 p,V3 c,float r,float hl,float b=0){ p=p-c; return sCylZ({p.x,p.z,p.y},{0,0,0},r,hl,b); }
inline float sCylX(V3 p,V3 c,float r,float hl,float b=0){ p=p-c; return sCylZ({p.z,p.y,p.x},{0,0,0},r,hl,b); }
inline float sCylAB(V3 p,V3 a,V3 b,float r,float bev=0){ V3 m=(a+b)*0.5f,d=b-a; float l=length(d); d=d/l; V3 q=p-m; float z=dot(q,d); float x=length(q-d*z); float dx=x-r+bev,dy=fabsf(z)-l*0.5f+bev; return std::min(std::max(dx,dy),0.f)+sqrtf(sq(std::max(dx,0.f))+sq(std::max(dy,0.f)))-bev; }
inline float sTorY(V3 p,V3 c,float R,float r){ p=p-c; float q=sqrtf(p.x*p.x+p.z*p.z)-R; return sqrtf(q*q+p.y*p.y)-r; }
inline float sTorZ(V3 p,V3 c,float R,float r){ p=p-c; return sTorY({p.x,p.z,p.y},{0,0,0},R,r); }
inline float sTorX(V3 p,V3 c,float R,float r){ p=p-c; return sTorY({p.y,p.x,p.z},{0,0,0},R,r); }
inline float sPlane(V3 p,V3 c,V3 n){ return dot(p-c,n); }
inline V3 rz(V3 p,V3 c,float a){ p=p-c; float s=sinf(a),k=cosf(a); return V3(p.x*k-p.y*s,p.x*s+p.y*k,p.z)+c; }
inline V3 rx(V3 p,V3 c,float a){ p=p-c; float s=sinf(a),k=cosf(a); return V3(p.x,p.y*k-p.z*s,p.y*s+p.z*k)+c; }
inline V3 ry(V3 p,V3 c,float a){ p=p-c; float s=sinf(a),k=cosf(a); return V3(p.x*k+p.z*s,p.y,-p.x*s+p.z*k)+c; }
inline V3 mx(V3 p){ p.x=fabsf(p.x); return p; }
inline float rep(float v,float s,int n){ float i=clampf(roundf(v/s),(float)-n,(float)n); return v-s*i; }             // 2n+1 copies centred on 0
inline float groove(float d,float g,float depth,float w){ return std::max(d,-(std::max(fabsf(g)-w,-d-depth))); }        // cut a line where g==0
// oriented box between two points, with half width/height
inline float sBoxAB(V3 p,V3 a,V3 b,V3 up,float hw,float hh,float r){ V3 z=b-a; float l=length(z); z=z/l; V3 x=normalize(cross(up,z)),y=cross(z,x); V3 q=p-(a+b)*0.5f; return sBox({dot(q,x),dot(q,y),dot(q,z)},{0,0,0},{hw,hh,l*0.5f},r); }

extern thread_local float gVox;                                                              // voxel size of the mesh being made
inline float thin(float h){ return std::max(h,gVox*0.72f); }                                // half thickness that a coarse mesh can still hold in one piece

typedef std::function<float(V3,int&)> Sdf;
struct Layer { int mat, part, bone; float vox; Sdf f; V3 lo, hi; };    // bone >=0 rigid, -1 automatic skin weights, -2 chosen by f
struct Model { std::string name; std::vector<BoneDef> bones; std::vector<Layer> layers; std::vector<V4> sockets; float aoR=0.12f, curvR=0.008f, simp=0.11f; std::vector<float> lods={1,2,4};
 int bone(const char*n,int parent,V3 h,V3 t){ BoneDef b={}; strncpy(b.name,n,15); b.parent=parent; b.head=h; b.tail=t; bones.push_back(b); return (int)bones.size()-1; } };
void bakeModel(const Model&m,MeshAsset&out);
// keep the nearer of two pieces and remember which bone it belongs to
inline void put(float&d,int&b,float nd,int nb){ if(nd<d){d=nd;b=nb;} }

// material ids, mirrored in shaders/common.hlsli and gfx.cpp's table
enum Mat { M_ARMOR, M_ARMOR2, M_SUIT, M_DARK, M_STEEL, M_VISOR, M_GLOW, M_RUBBER, M_GUN, M_GUN2, M_BONE, M_FLESH, M_CHITIN, M_EMBER, M_ROCK, M_CONCRETE, M_TREAD, M_PAINT, M_RUST, M_LAMP, M_HAZARD, M_GLASS, M_SCREEN, M_GROUND, M_GRAVEL, M_MEMBRANE, M_COUNT };
