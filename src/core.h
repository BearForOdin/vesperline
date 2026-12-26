// VESPERLINE - shared maths, noise, threading and binary IO.
// World space: left-handed, Y up, +Z forward, +X right. Column vectors: M * v.
#pragma once
#define _CRT_SECURE_NO_WARNINGS
#define NOMINMAX
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cmath>
#include <vector>
#include <string>
#include <functional>
#include <algorithm>
#include <thread>
#include <atomic>
#include <memory>
typedef uint8_t u8; typedef uint16_t u16; typedef uint32_t u32; typedef uint64_t u64; typedef int32_t i32;
constexpr float PI = 3.14159265f, TAU = 6.2831853f;

struct V2 { float x=0,y=0; V2(){} V2(float a,float b):x(a),y(b){} };
struct V3 { float x=0,y=0,z=0; V3(){} V3(float a,float b,float c):x(a),y(b),z(c){} explicit V3(float a):x(a),y(a),z(a){} float& operator[](int i){return (&x)[i];} float operator[](int i)const{return (&x)[i];} };
struct V4 { float x=0,y=0,z=0,w=0; V4(){} V4(float a,float b,float c,float d):x(a),y(b),z(c),w(d){} V4(V3 v,float d):x(v.x),y(v.y),z(v.z),w(d){} V3 xyz()const{return V3(x,y,z);} };
inline V2 operator+(V2 a,V2 b){return {a.x+b.x,a.y+b.y};} inline V2 operator-(V2 a,V2 b){return {a.x-b.x,a.y-b.y};} inline V2 operator*(V2 a,float s){return {a.x*s,a.y*s};}
inline float length(V2 a){return sqrtf(a.x*a.x+a.y*a.y);}
inline V3 operator+(V3 a,V3 b){return {a.x+b.x,a.y+b.y,a.z+b.z};} inline V3 operator-(V3 a,V3 b){return {a.x-b.x,a.y-b.y,a.z-b.z};}
inline V3 operator-(V3 a){return {-a.x,-a.y,-a.z};}
inline V3 operator*(V3 a,float s){return {a.x*s,a.y*s,a.z*s};} inline V3 operator*(float s,V3 a){return a*s;} inline V3 operator*(V3 a,V3 b){return {a.x*b.x,a.y*b.y,a.z*b.z};} inline V3 operator/(V3 a,float s){return a*(1.f/s);} inline V3 operator/(V3 a,V3 b){return {a.x/b.x,a.y/b.y,a.z/b.z};}
inline V3& operator+=(V3&a,V3 b){a=a+b;return a;} inline V3& operator-=(V3&a,V3 b){a=a-b;return a;} inline V3& operator*=(V3&a,float s){a=a*s;return a;}
inline float dot(V3 a,V3 b){return a.x*b.x+a.y*b.y+a.z*b.z;} inline V3 cross(V3 a,V3 b){return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
inline float length(V3 a){return sqrtf(dot(a,a));} inline float length2(V3 a){return dot(a,a);} inline float dist(V3 a,V3 b){return length(a-b);}
inline V3 normalize(V3 a){float l=length(a);return l>1e-9f?a*(1.f/l):V3(0,1,0);}
inline V3 vabs(V3 a){return {fabsf(a.x),fabsf(a.y),fabsf(a.z)};}
template<class T> inline T clampT(T v,T a,T b){return v<a?a:v>b?b:v;}
inline float clampf(float v,float a=0,float b=1){return v<a?a:v>b?b:v;} inline float sat(float v){return clampf(v,0,1);}
inline float lerp(float a,float b,float t){return a+(b-a)*t;} inline V3 lerp(V3 a,V3 b,float t){return a+(b-a)*t;}
inline float smooth(float a,float b,float x){float t=sat((x-a)/(b-a));return t*t*(3-2*t);}
inline float sgn(float v){return v<0?-1.f:1.f;} inline float sq(float x){return x*x;} inline float fract(float x){return x-floorf(x);}
inline V3 vmin(V3 a,V3 b){return {std::min(a.x,b.x),std::min(a.y,b.y),std::min(a.z,b.z)};} inline V3 vmax(V3 a,V3 b){return {std::max(a.x,b.x),std::max(a.y,b.y),std::max(a.z,b.z)};}
inline float damp(float a,float b,float rate,float dt){return lerp(b,a,expf(-rate*dt));} inline V3 damp(V3 a,V3 b,float rate,float dt){return lerp(b,a,expf(-rate*dt));}
inline float wrapPi(float a){while(a>PI)a-=TAU;while(a<-PI)a+=TAU;return a;}
inline V3 flat(V3 v){return {v.x,0,v.z};}
inline V3 dirYP(float yaw,float pitch){return {sinf(yaw)*cosf(pitch),sinf(pitch),cosf(yaw)*cosf(pitch)};}

struct M3 { V3 r[3]; }; // rows
inline V3 operator*(const M3&m,V3 v){return {dot(m.r[0],v),dot(m.r[1],v),dot(m.r[2],v)};}
inline M3 transpose(const M3&m){M3 o;for(int i=0;i<3;i++)for(int j=0;j<3;j++)o.r[i][j]=m.r[j][i];return o;}
inline M3 operator*(const M3&a,const M3&b){M3 t=transpose(b),o;for(int i=0;i<3;i++)for(int j=0;j<3;j++)o.r[i][j]=dot(a.r[i],t.r[j]);return o;}
inline M3 ident3(){M3 m;m.r[0]={1,0,0};m.r[1]={0,1,0};m.r[2]={0,0,1};return m;}
inline M3 fromCols(V3 x,V3 y,V3 z){M3 m;m.r[0]={x.x,y.x,z.x};m.r[1]={x.y,y.y,z.y};m.r[2]={x.z,y.z,z.z};return m;}
inline V3 colOf(const M3&m,int i){return {m.r[0][i],m.r[1][i],m.r[2][i]};}
inline M3 rotX(float a){float c=cosf(a),s=sinf(a);M3 m;m.r[0]={1,0,0};m.r[1]={0,c,-s};m.r[2]={0,s,c};return m;} // +a tips +Z down
inline M3 rotY(float a){float c=cosf(a),s=sinf(a);M3 m;m.r[0]={c,0,s};m.r[1]={0,1,0};m.r[2]={-s,0,c};return m;} // yaw: +Z -> (sin,0,cos)
inline M3 rotZ(float a){float c=cosf(a),s=sinf(a);M3 m;m.r[0]={c,-s,0};m.r[1]={s,c,0};m.r[2]={0,0,1};return m;}
inline M3 rotAxis(V3 k,float a){float c=cosf(a),s=sinf(a),t=1-c;M3 m;m.r[0]={t*k.x*k.x+c,t*k.x*k.y-s*k.z,t*k.x*k.z+s*k.y};m.r[1]={t*k.x*k.y+s*k.z,t*k.y*k.y+c,t*k.y*k.z-s*k.x};m.r[2]={t*k.x*k.z-s*k.y,t*k.y*k.z+s*k.x,t*k.z*k.z+c};return m;}
inline M3 basisZY(V3 z,V3 up){z=normalize(z);V3 x=cross(up,z);if(length2(x)<1e-8f)x=cross(V3(0.01f,0,1),z);x=normalize(x);return fromCols(x,cross(z,x),z);} // local +Z -> z
inline M3 ortho(M3 m){V3 z=normalize(colOf(m,2)),x=normalize(cross(colOf(m,1),z));return fromCols(x,cross(z,x),z);}
inline M3 lerpRot(const M3&a,const M3&b,float t){M3 o;for(int i=0;i<3;i++)o.r[i]=lerp(a.r[i],b.r[i],t);return ortho(o);}

struct M4 { float m[4][4]; };
inline M4 ident4(){M4 o={};for(int i=0;i<4;i++)o.m[i][i]=1;return o;}
inline M4 operator*(const M4&a,const M4&b){M4 o;for(int i=0;i<4;i++)for(int j=0;j<4;j++)o.m[i][j]=a.m[i][0]*b.m[0][j]+a.m[i][1]*b.m[1][j]+a.m[i][2]*b.m[2][j]+a.m[i][3]*b.m[3][j];return o;}
inline M4 mat(const M3&r,V3 t,float s=1){M4 o={};for(int i=0;i<3;i++){for(int j=0;j<3;j++)o.m[i][j]=r.r[i][j]*s;o.m[i][3]=t[i];}o.m[3][3]=1;return o;}
inline V4 mul4(const M4&m,V4 v){return {m.m[0][0]*v.x+m.m[0][1]*v.y+m.m[0][2]*v.z+m.m[0][3]*v.w,m.m[1][0]*v.x+m.m[1][1]*v.y+m.m[1][2]*v.z+m.m[1][3]*v.w,m.m[2][0]*v.x+m.m[2][1]*v.y+m.m[2][2]*v.z+m.m[2][3]*v.w,m.m[3][0]*v.x+m.m[3][1]*v.y+m.m[3][2]*v.z+m.m[3][3]*v.w};}
inline V3 xfm(const M4&m,V3 v){return mul4(m,V4(v,1)).xyz();} inline V3 xfmDir(const M4&m,V3 v){return mul4(m,V4(v,0)).xyz();}
inline M3 rotOf(const M4&m){M3 o;for(int i=0;i<3;i++)o.r[i]={m.m[i][0],m.m[i][1],m.m[i][2]};return o;} inline V3 posOf(const M4&m){return {m.m[0][3],m.m[1][3],m.m[2][3]};}
inline M4 translate(V3 t){M4 o=ident4();o.m[0][3]=t.x;o.m[1][3]=t.y;o.m[2][3]=t.z;return o;}
M4 inverse(const M4&m);

struct Rng { u32 s; Rng(u32 x=1):s(x*747796405u+2891336453u){} u32 u(){s=s*747796405u+2891336453u;u32 w=((s>>((s>>28)+4))^s)*277803737u;return (w>>22)^w;} float f(){return (u()>>8)*(1.f/16777216.f);} float r(float a,float b){return a+(b-a)*f();} int i(int n){return n>0?int(u()%u32(n)):0;} V3 dir(){float z=r(-1,1),a=r(0,TAU),q=sqrtf(1-z*z);return {q*cosf(a),z,q*sinf(a)};} bool chance(float p){return f()<p;} };
inline u32 hash3(int x,int y,int z){u32 h=u32(x)*374761393u+u32(y)*668265263u+u32(z)*2147483647u;h=(h^(h>>13))*1274126177u;return h^(h>>16);}
inline float hashf(int x,int y,int z){return (hash3(x,y,z)&0xffffff)*(1.f/16777216.f);}
inline thread_local bool gNoise=true; // off while baking occlusion, where fine noise is invisible
inline float vnoise(V3 p){if(!gNoise)return 0;int x=(int)floorf(p.x),y=(int)floorf(p.y),z=(int)floorf(p.z);float fx=p.x-x,fy=p.y-y,fz=p.z-z;fx=fx*fx*fx*(fx*(fx*6-15)+10);fy=fy*fy*fy*(fy*(fy*6-15)+10);fz=fz*fz*fz*(fz*(fz*6-15)+10);
 float a=lerp(hashf(x,y,z),hashf(x+1,y,z),fx),b=lerp(hashf(x,y+1,z),hashf(x+1,y+1,z),fx),c=lerp(hashf(x,y,z+1),hashf(x+1,y,z+1),fx),d=lerp(hashf(x,y+1,z+1),hashf(x+1,y+1,z+1),fx);return lerp(lerp(a,b,fy),lerp(c,d,fy),fz)*2-1;}
inline float fbm(V3 p,int o,float g=0.5f){float a=1,s=0,n=0;for(int i=0;i<o;i++){s+=a*vnoise(p);n+=a;a*=g;p=V3(p.x*1.6f+p.z*1.2f+7.1f,p.y*2.02f+3.7f,p.z*1.6f-p.x*1.2f+1.3f);}return s/n;}
inline float ridge(V3 p,int o){float a=1,s=0,n=0;for(int i=0;i<o;i++){float v=1-fabsf(vnoise(p));s+=a*v*v;n+=a;a*=0.5f;p=V3(p.x*1.6f+p.z*1.2f+7.1f,p.y*2.02f+3.7f,p.z*1.6f-p.x*1.2f+1.3f);}return s/n;}

template<class F> void parallelFor(int n,F f,int threads=0){ if(!threads)threads=std::max(1u,std::thread::hardware_concurrency()); threads=std::min(threads,n); if(threads<=1){for(int i=0;i<n;i++)f(i);return;} std::atomic<int> k{0}; std::vector<std::thread> t; for(int j=0;j<threads;j++)t.emplace_back([&]{for(int i;(i=k++)<n;)f(i);}); for(auto&x:t)x.join(); }

bool readAsset(const char*name,std::vector<u8>&out); // phone build: files packed inside the app, paths starting with "asset:"
inline bool (*gPakRead)(const std::string&,std::vector<u8>&)=nullptr; // set by pak.cpp in the one-file Windows build
inline std::vector<u8> readFile(const std::string&p){std::vector<u8> b; if(gPakRead&&gPakRead(p,b))return b;
#ifdef __ANDROID__
 if(p.compare(0,6,"asset:")==0){readAsset(p.c_str()+6,b);return b;}
#endif
 FILE*f=fopen(p.c_str(),"rb");if(!f)return b;fseek(f,0,SEEK_END);long n=ftell(f);fseek(f,0,SEEK_SET);b.resize(n);if(n)fread(b.data(),1,n,f);fclose(f);return b;}
inline bool writeFile(const std::string&p,const void*d,size_t n){FILE*f=fopen(p.c_str(),"wb");if(!f)return false;fwrite(d,1,n,f);fclose(f);return true;}
struct Writer { std::vector<u8> b; void raw(const void*p,size_t n){const u8*c=(const u8*)p;b.insert(b.end(),c,c+n);} template<class T> void put(const T&v){raw(&v,sizeof v);} template<class T> void vec(const std::vector<T>&v){put<u32>((u32)v.size());raw(v.data(),v.size()*sizeof(T));} };
struct Reader { const u8*p,*e; Reader(const std::vector<u8>&b):p(b.data()),e(b.data()+b.size()){} template<class T> T get(){T v{};if(p+sizeof v<=e){memcpy(&v,p,sizeof v);p+=sizeof v;}return v;} template<class T> void vec(std::vector<T>&v){u32 n=get<u32>();if(p+size_t(n)*sizeof(T)>e){v.clear();return;}v.resize(n);memcpy(v.data(),p,n*sizeof(T));p+=n*sizeof(T);} };

// ---- mesh asset shared by the baker and the game
#pragma pack(push,1)
struct Vtx { V3 p; u32 n; u8 ao, curv, mat, part; u8 bi[4]; u8 bw[4]; }; // 28 bytes, n = 10:10:10 unorm
#pragma pack(pop)
struct BoneDef { char name[16]; int parent; V3 head, tail; };
struct SubMesh { u32 part, first, count, lineFirst, lineCount; }; // part 0 = always visible, 1.. = upgrade parts
struct LodMesh { std::vector<Vtx> v; std::vector<u32> idx, lines; std::vector<SubMesh> subs; };
struct MeshAsset { std::vector<BoneDef> bones; std::vector<LodMesh> lod; V3 lo,hi; std::vector<V4> sockets; };
inline u32 packN(V3 n){auto q=[](float v){return (u32)clampf((v*0.5f+0.5f)*1023+0.5f,0,1023);};return q(n.x)|(q(n.y)<<10)|(q(n.z)<<20);}
bool loadMesh(const std::string&path,MeshAsset&m); void saveMesh(const std::string&path,const MeshAsset&m);
