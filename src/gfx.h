// D3D11 renderer interface.
#pragma once
#include "core.h"
struct HWND__;
namespace gfx {
struct Inst { V4 w0,w1,w2,p0,p1,p2,tintA,tintB,glow,par; u32 id[4]; };
struct Prt { V3 p; float size; V3 v; float rot; V4 col; V4 par; };
enum { DF_SHADOW=1, DF_VM=2, DF_DYN=4, DF_NOMAIN=8 };
struct Frame {
 V3 pos; M3 rot; float fov=70*PI/180, vmFov=55*PI/180, time=0, dt=0.016f; int act=0; float actBlend=0; // camera, sky
 V3 sunDir, sunCol; float wet=0, rain=0, fogDensity=0.006f, fogFall=0.10f, fogBase=0, fogG=0.72f; V3 fogTint=V3(1.f); float exposure=1, wireA=1;
 float hurt=0, shield=0, slowmo=0, scope=0, flash=0, sat_=1, contrast=1; V3 grade=V3(0.f); float bloom=0.12f; bool torch=false; float lightning=0, wind=1; float scan=0; bool scanOn=false; V3 scanC; int wire=0; bool cut=false; };
struct Item { int mesh; M4 w, pw; u32 bone=0xffffffff, pbone=0xffffffff; V4 tintA=V4(.5f,.5f,.5f,1), tintB=V4(.2f,.2f,.2f,1), glow=V4(0.2f,0.8f,1,1), par=V4(0,0,1,0); u32 parts=1; int flags=DF_SHADOW; int lod=-1; float wire=0; float shell=0; };
bool init(HWND__*hwnd,int w,int h,const std::string&root);
void resize(int w,int h); void setScale(float s); float scale(); void setQuality(int q); int quality(); void setVsync(bool v);
int  mesh(const char*name); const MeshAsset& asset(int id);
void begin(); void clearUI(); u32 bones(const M4*m,int n); void draw(const Item&i); void light(V3 p,float r,V3 c,float soft=0); void prt(const Prt&p); void decal(V3 p,V3 n,float size,int type,float rot); void clearDecals();
void render(const Frame&f); void present(); bool shot(const std::string&file);
struct Stats { float gpu=0; int draws=0,tris=0; std::string passes; }; const Stats& stats();
extern int W,H; // output size
// interface drawing, in output pixels
struct Col { float r,g,b,a; Col(float r=1,float g=1,float b=1,float a=1):r(r),g(g),b(b),a(a){} Col al(float k)const{return Col(r,g,b,a*k);} };
enum Font { F_TINY, F_SMALL, F_BODY, F_HEAD, F_BIG, F_HUGE, F_COUNT };
void rect(float x,float y,float w,float h,Col a,float r=0); void rect2(float x,float y,float w,float h,Col top,Col bot,float r=0); void frame(float x,float y,float w,float h,Col a,float t=1,float r=0); void ring(float cx,float cy,float R,float th,Col a,float s=0,float e=1); void bar(float x,float y,float w,float h,float f,Col on,Col off,float skew=0,float seg=0); void line(float x0,float y0,float x1,float y1,Col a,float w=1.5f); void glow(float cx,float cy,float R,Col a,float p=2); void diamond(float cx,float cy,float rx,float ry,Col a,float th=0);
float text(float x,float y,int font,const char*s,Col c,int align=0,float track=0); float textW(int font,const char*s,float track=0); float lineH(int font);
void soft(float x,float y,float w,float h,Col a,float ex=0.35f,float ey=0.35f); // feathered backing
bool attach(void*win); void detach(); bool surfaceSize(int&w,int&h); void onLoad(void(*f)(float)); void clearScreen(float r,float g,float b); extern bool touchUI,profile; // phone build only
int vmLod(); extern bool triOn; std::string triReport();
}
