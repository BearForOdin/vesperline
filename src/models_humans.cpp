// The three operatives (Kade / Rook / Sorel) and the first-person arms.
#include "sdf.h"
struct Pl { V3 c, n; };
static inline float poly(V3 p,std::initializer_list<Pl> L,float k){ float d=-1e9f; for(auto&q:L)d=d<-1e8f?dot(p-q.c,normalize(q.n)):smax(d,dot(p-q.c,normalize(q.n)),k); return d; }
// joints, right side (+X); the left is mirrored
static const V3 J_SH(0.205f,1.475f,-0.02f),J_EL(0.325f,1.215f,-0.035f),J_WR(0.41f,0.975f,0.015f),J_HT(0.45f,0.865f,0.045f),J_HIP(0.10f,0.97f,0),J_KN(0.125f,0.53f,0.02f),J_AN(0.135f,0.11f,-0.03f),J_TO(0.15f,0.04f,0.16f);
enum { PELVIS,SPINE,CHEST,HEAD,UARM_R,FARM_R,HAND_R,UARM_L,FARM_L,HAND_L,THIGH_R,SHIN_R,FOOT_R,THIGH_L,SHIN_L,FOOT_L };
static V3 L_(V3 v){v.x=-v.x;return v;}
void humanBones(Model&m){ m.bone("pelvis",-1,{0,1.0f,0},{0,1.11f,0}); m.bone("spine",0,{0,1.12f,0},{0,1.27f,0}); m.bone("chest",1,{0,1.29f,-0.01f},{0,1.5f,-0.01f}); m.bone("head",2,{0,1.57f,0},{0,1.80f,0.02f});
 m.bone("uarmR",2,J_SH,J_EL);m.bone("farmR",4,J_EL,J_WR);m.bone("handR",5,J_WR,J_HT);m.bone("uarmL",2,L_(J_SH),L_(J_EL));m.bone("farmL",7,L_(J_EL),L_(J_WR));m.bone("handL",8,L_(J_WR),L_(J_HT));
 m.bone("thighR",0,J_HIP,J_KN);m.bone("shinR",10,J_KN,J_AN);m.bone("footR",11,J_AN,J_TO);m.bone("thighL",0,L_(J_HIP),L_(J_KN));m.bone("shinL",13,L_(J_KN),L_(J_AN));m.bone("footL",14,L_(J_AN),L_(J_TO)); }
static float body(V3 P,float bulk){ V3 p=mx(P); float d;
 d=sEll(p,{0,1.37f,-0.005f},{0.168f*bulk,0.195f,0.118f*bulk}); d=smin(d,sEll(p,{0,1.14f,0},{0.132f*bulk,0.15f,0.098f*bulk}),0.08f); d=smin(d,sEll(p,{0,1.0f,-0.008f},{0.155f*bulk,0.105f,0.112f*bulk}),0.07f);
 d=smin(d,sEll(p,{0.075f,1.415f,0.07f},{0.085f,0.06f,0.055f}),0.04f); d=smin(d,sEll(p,{0.07f,0.945f,-0.06f},{0.085f,0.09f,0.075f}),0.05f);
 d=smin(d,sCone(p,{0.03f,1.56f,-0.03f},{0.17f,1.50f,-0.025f},0.06f,0.05f),0.05f); d=smin(d,sCap(p,{0,1.5f,-0.01f},{0,1.63f,0.005f},0.058f),0.04f);
 float a=sSphere(p,J_SH,0.073f*bulk); a=smin(a,sCone(p,J_SH,J_EL,0.056f*bulk,0.044f*bulk),0.05f); a=smin(a,sEll(p,lerp(J_SH,J_EL,0.5f)+V3(0,0,0.02f),{0.045f,0.08f,0.045f}),0.04f);
 a=smin(a,sCone(p,J_EL,J_WR,0.047f*bulk,0.032f*bulk),0.03f); a=smin(a,sEll(p,lerp(J_EL,J_WR,0.3f)+V3(0.008f,0,0),{0.047f,0.075f,0.047f}),0.03f); d=smin(d,a,0.035f);
 float l=sCone(p,J_HIP,J_KN,0.092f*bulk,0.06f*bulk); l=smin(l,sEll(p,lerp(J_HIP,J_KN,0.35f)+V3(0.012f,0,0.022f),{0.078f*bulk,0.17f,0.082f*bulk}),0.04f); l=smin(l,sCone(p,J_KN,J_AN,0.058f*bulk,0.04f*bulk),0.03f); l=smin(l,sEll(p,lerp(J_KN,J_AN,0.3f)+V3(0.004f,0,-0.03f),{0.055f*bulk,0.12f,0.055f*bulk}),0.03f); d=smin(d,l,0.04f);
 return d; }
static float handTP(V3 p){ V3 z=normalize(J_HT-J_WR),x=normalize(cross(V3(0,0,1),z)),y=cross(z,x); V3 q=p-J_WR; q={dot(q,x),dot(q,y),dot(q,z)}; float d=sBox(q,{0,0,0.05f},{0.019f,0.041f,0.05f},0.016f);
 for(int i=0;i<4;i++){float yy=0.032f-i*0.021f; float l=0.036f-(i==3?0.008f:0)-(i==0?0.004f:0); V3 a(0.004f,yy,0.095f),b=a+V3(-0.01f,0,l),c=b+V3(-0.028f,0,0.012f); d=smin(d,sCap(q,a,b,0.0115f),0.006f); d=smin(d,sCap(q,b,c,0.0105f),0.004f);} 
 d=smin(d,sCap(q,{-0.005f,0.035f,0.03f},{-0.032f,0.05f,0.075f},0.013f),0.012f); return d; }

Model makeHuman(int ch){ // 0 Kade: vanguard  1 Rook: heavy  2 Sorel: scout
 Model m; m.name=ch==0?"kade":ch==1?"rook":"sorel"; humanBones(m); m.aoR=0.16f; m.curvR=0.007f; m.lods={1,2,4,8};
 float bulk=ch==1?1.14f:ch==2?0.93f:1.0f; V3 lo(-0.62f,-0.02f,-0.42f),hi(0.62f,2.02f,0.36f); const float V=0.0062f;
 auto side=[](V3 P,int r){return P.x>=0?r:r+3;};
 // ---- undersuit: woven, ribbed at the flex points
 m.layers.push_back({M_SUIT,0,-1,0.0085f,[=](V3 P,int&){ V3 p=mx(P); float d=body(P,bulk); float rib=smooth(1.24f,1.20f,p.y)*smooth(1.05f,1.09f,p.y)*smooth(0.2f,0.16f,p.x); float kn=smooth(0.10f,0.05f,fabsf(p.y-J_KN.y))*smooth(0.05f,0.07f,p.x); float el=smooth(0.06f,0.03f,length(p-J_EL)-0.03f);
   d-=0.0026f*sinf(p.y*210)*std::max(rib,std::max(kn,el)); d+=0.0022f*fbm(P*16.f,3); return d; },lo,hi});
 // ---- gloves and boots
 m.layers.push_back({M_DARK,0,-2,V,[=](V3 P,int&b){ V3 p=mx(P); float d=1e9f; b=0; put(d,b,handTP(p),side(P,HAND_R));
   V3 q=p-J_AN; float f=sBox(p,{0.143f,0.042f,0.045f},{0.049f,0.04f,0.128f},0.03f); f=smin(f,sCone(p,J_AN+V3(0,0.0f,0),J_AN+V3(0,0.15f,0.005f),0.056f,0.06f),0.05f); f=smin(f,sEll(p,{0.146f,0.05f,0.12f},{0.052f,0.05f,0.075f}),0.03f); f=std::max(f,-p.y+0.004f);
   float sole=fabsf(p.y-0.024f); f=groove(f,sole,0.006f,0.0035f); f=std::max(f,-(std::max(std::max(fabsf(rep(p.z-0.04f,0.034f,4))-0.006f,p.y-0.013f),-0.02f+0.0f*q.x))); 
   put(d,b,f,q.y>0.03f?side(P,SHIN_R):side(P,FOOT_R)); return d; },lo,hi});
 // ---- primary armour hulls
 m.layers.push_back({M_ARMOR,0,-2,V,[=](V3 P,int&b){ V3 p=mx(P); float d=1e9f; b=CHEST; const float k=0.012f; float by=body(P,bulk);
   { // cuirass
    float w=0.200f*bulk,z=(ch==1?0.03f:ch==2?-0.018f:0.f); float c=poly(p,{{{0.05f,1.41f,0.182f+z},{0.24f,0.16f,1}},{{0.05f,1.285f,0.166f+z},{0.22f,-0.62f,0.9f}},{{w,1.36f,0},{1,0.12f,0.18f}},{{0.13f,1.49f,0.115f+z},{0.3f,0.9f,0.8f}},{{0.1f,1.545f,0},{0.42f,1,-0.05f}},{{0,1.4f,-0.155f-z*0.6f},{0.18f,0.02f,-1}},{{0,ch==2?1.265f:1.225f,0},{0.25f,-1,0}},{{0.17f,1.3f,0.13f+z},{0.8f,-0.1f,0.75f}}},k);
    c=smax(c,-sCylY(p,{0,1.55f,-0.005f},0.088f,0.12f),0.012f); c=smax(c,-sSphere(p,J_SH+V3(0.055f,-0.012f,0),0.088f*bulk),0.01f);
    c=groove(c,p.x-(0.062f+0.35f*sat(1.44f-p.y)*0.4f),0.009f,0.0042f); c=groove(c,(p.z<0.04f?1.f:p.y-1.352f+p.x*0.25f),0.009f,0.0042f); c=groove(c,p.z-0.02f,0.010f,0.0045f);
    if(ch==0){ c=std::min(c,sBox(rx(p,{0,1.43f,0.19f},0.18f),{0.105f,1.43f,0.192f},{0.030f,0.018f,0.012f},0.004f)); c=smax(c,-sBox(p,{0,1.40f,0.2f},{0.034f,0.05f,0.018f},0.004f),0.004f); }
    if(ch==1){ c=std::min(c,poly(p,{{{0,1.40f,0.232f},{0.12f,0.12f,1}},{{0.115f,1.4f,0},{1,0,0.5f}},{{0,1.475f,0.1f},{0,1,0.5f}},{{0,1.315f,0.1f},{0,-1,0.45f}},{{0,1.4f,0.1f},{0,0,-1}}},0.01f)); c=smax(c,-sBox(p,{0.052f,1.40f,0.245f},{0.026f,0.036f,0.014f},0.004f),0.004f); }
    if(ch==2){ c=groove(c,p.y-1.44f+0.6f*p.x,0.008f,0.004f); }
    put(d,b,c,CHEST); }
   { // collar
    float r=ch==1?0.142f:0.108f; float c=std::max(fabsf(sCylY(rx(p,{0,1.56f,0},ch==1?-0.16f:-0.10f),{0,1.555f,-0.01f},r,0.2f))-0.013f,fabsf(p.y-1.565f-(ch==1?0.03f:0.f)+0.25f*p.z)-(ch==1?0.06f:0.034f)); c=smax(c,-(sBox(p,{0,1.62f,0.13f},{0.05f,0.055f,0.06f},0.01f)),0.008f); put(d,b,c-0.003f,CHEST); }
   { // shoulders
    V3 c=J_SH+V3(0.035f,0.022f,0); V3 q=rz(p,c,-0.36f); float s;
    if(ch==0){ s=poly(q,{{c+V3(0,0.075f,0),{0.1f,1,0}},{c+V3(0.078f,0,0),{1,0.05f,0}},{c+V3(0.052f,0.052f,0),{1,1,0}},{c+V3(0,0,0.092f),{0.05f,0.12f,1}},{c+V3(0,0,-0.092f),{0.05f,0.12f,-1}},{c+V3(-0.075f,0,0),{-1,0,0}},{c+V3(0.05f,-0.095f,0),{-0.25f,-1,0}},{c+V3(0.055f,0,0.075f),{1,0.2f,0.9f}},{c+V3(0.055f,0,-0.075f),{1,0.2f,-0.9f}}},0.009f); s=smax(s,-sBox(q,c+V3(-0.02f,-0.06f,0),{0.077f,0.105f,0.077f},0.02f),0.008f); s=groove(s,q.y-(c.y-0.028f),0.008f,0.004f); s=std::min(s,sBox(q,c+V3(0.081f,-0.055f,0),{0.008f,0.026f,0.045f},0.005f)); }
    else if(ch==1){ c=c+V3(0.022f,0.012f,0); q=rz(p,c,-0.28f); s=poly(q,{{c+V3(0,0.098f,0),{0.15f,1,0}},{c+V3(0.108f,0,0),{1,0.08f,0}},{c+V3(0.07f,0.07f,0),{1,1,0}},{c+V3(0,0,0.128f),{0.05f,0.18f,1}},{c+V3(0,0,-0.128f),{0.05f,0.18f,-1}},{c+V3(-0.095f,0,0),{-1,0,0}},{c+V3(0.05f,-0.135f,0),{-0.2f,-1,0}},{c+V3(0.08f,0,0.1f),{1,0.1f,1}},{c+V3(0.08f,0,-0.1f),{1,0.1f,-1}}},0.012f); s=smax(s,-sBox(q,c+V3(-0.03f,-0.09f,0),{0.108f,0.145f,0.105f},0.03f),0.01f); s=groove(s,q.y-(c.y-0.02f),0.01f,0.005f); s=groove(s,fabsf(q.z-c.z)-0.062f,0.01f,0.005f); s=std::min(s,sCylAB(q,c+V3(0.09f,-0.02f,-0.03f),c+V3(0.128f,-0.02f,-0.03f),0.02f,0.004f)); }
    else { s=smax(sEll(q,c+V3(-0.005f,-0.012f,0),{0.08f,0.082f,0.086f}),-(q.y-(c.y-0.055f)),0.01f); s=smax(s,-sEll(q,c+V3(-0.012f,-0.03f,0),{0.074f,0.082f,0.08f}),0.006f); s=groove(s,q.y-(c.y+0.012f)-0.25f*(q.x-c.x),0.007f,0.0036f); }
    put(d,b,s,side(P,UARM_R)); }
   { // gauntlets
    V3 a=lerp(J_EL,J_WR,0.20f),e=lerp(J_EL,J_WR,0.93f); V3 z=normalize(e-a),x=normalize(cross(V3(0,0,1),z)),y=cross(z,x); V3 q=p-lerp(a,e,0.5f); q={dot(q,x),dot(q,y),dot(q,z)}; float t=q.z/0.095f; float r=lerp(0.058f,0.049f,t*0.5f+0.5f)*bulk; float g=std::max(fabsf(q.x),fabsf(q.y)); g=smax(g-r*0.94f,(fabsf(q.x)+fabsf(q.y))*0.7071f-r*1.08f,0.008f); g=smax(g,fabsf(q.z)-0.093f,0.008f); g=groove(g,q.z-0.045f,0.007f,0.0038f); g=groove(g,q.x-0.0f,0.006f,0.0034f+(q.y<0?0:-1)); g=std::min(g,sBox(q,{0.052f*bulk,0,-0.02f},{0.012f,0.024f,0.05f},0.005f)); if(ch==1)g=std::min(g,sBox(q,{0.063f*bulk,0,-0.03f},{0.012f,0.04f,0.075f},0.006f)); put(d,b,g,side(P,FARM_R)); }
   { // thighs, knees, shins
    V3 tc=lerp(J_HIP,J_KN,0.45f); float t=std::max(by-0.026f*bulk,0.f)>0.03f?by:by-0.024f*bulk; float r=poly(p,{{tc+V3(0,0.135f,0),{0.35f,1,0.1f}},{tc+V3(0,-0.125f,0),{0,-1,0.15f}},{tc+V3(-0.055f,0,0),{-1,0,-0.35f}},{tc+V3(0,0,-0.045f),{0.3f,0,-1}}},0.02f); float th=smax(t,r,0.01f); th=smax(th,poly(p,{{tc+V3(0.03f,0,0.112f*bulk),{0.35f,0.05f,1}},{tc+V3(0.104f*bulk,0,0),{1,0,0.1f}}},0.02f),0.012f); th=groove(th,p.y-(tc.y-0.045f)-0.3f*(p.x-tc.x),0.008f,0.004f); put(d,b,th,side(P,THIGH_R));
    V3 kc=J_KN+V3(0.002f,0.0f,0.062f*bulk); V3 kq=rx(p,kc,0.08f); float kn=poly(kq,{{kc+V3(0,0,0.034f),{0.28f,0.25f,1}},{kc+V3(0,0,0.034f),{0.28f,-0.45f,1}},{kc+V3(0.046f,0,0),{1,0.1f,0.2f}},{kc+V3(-0.046f,0,0),{-1,0.1f,0.2f}},{kc+V3(0,0.066f,0),{0,1,0.2f}},{kc+V3(0,-0.062f,0),{0,-1,0.2f}},{kc+V3(0,0,-0.03f),{0,0,-1}}},0.01f); kn=groove(kn,fabsf(kq.y-kc.y)-0.03f,0.006f,0.0034f); put(d,b,kn,side(P,SHIN_R));
    V3 sc=lerp(J_KN,J_AN,0.52f); float sh=smax(by-0.022f*bulk,poly(p,{{sc+V3(0,0.135f,0),{0,1,0.2f}},{sc+V3(0,-0.15f,0),{0,-1,0.1f}},{sc+V3(0,0,-0.028f),{0,0,-1}}},0.015f),0.01f); float ridge_=poly(p,{{sc+V3(0,0,0.082f*bulk),{0.55f,0.06f,1}},{sc+V3(0,0,0.082f*bulk),{-0.55f,0.06f,1}},{sc+V3(0,0.125f,0),{0,1,0}},{sc+V3(0,-0.15f,0),{0,-1,0}},{sc+V3(0.064f*bulk,0,0),{1,0,0}},{sc+V3(-0.06f*bulk,0,0),{-1,0,0}},{sc+V3(0,0,-0.02f),{0,0,-1}}},0.01f); sh=smin(sh,ridge_,0.008f); sh=groove(sh,p.y-(sc.y-0.05f),0.007f,0.0036f); put(d,b,sh,side(P,SHIN_R)); 
    float tc2=sBox(rx(p,{0.146f,0.075f,0.13f},-0.3f),{0.146f,0.066f,0.128f},{0.05f,0.03f,0.052f},0.022f); put(d,b,tc2,side(P,FOOT_R)); }
   { // belt plates
    float w=0.165f*bulk; float t=poly(p,{{{0.04f,1.02f,0.140f*bulk},{0.35f,0.1f,1}},{{0.075f,1,0},{1,0,0}},{{0,1.055f,0},{0,1,0}},{{0,0.925f,0},{0.7f,-1,0}},{{0,1,0.05f},{0,0,-1}}},0.01f); put(d,b,t,PELVIS); float s=poly(p,{{{w+0.022f,1,0},{1,0.1f,0}},{{w-0.03f,1,0},{-1,0,0}},{{0,1.05f,0},{0,1,0}},{{0,ch==1?0.84f:0.885f,0},{0,-1,0}},{{0,1,0.075f},{0,-0.25f,1}},{{0,1,-0.075f},{0,-0.25f,-1}}},0.01f); s=groove(s,p.y-0.965f,0.007f,0.0036f); put(d,b,s,PELVIS); }
   return d; },lo,hi});
 // ---- secondary: abdomen, pack, helmet shell
 m.layers.push_back({M_ARMOR2,0,-2,V,[=](V3 P,int&b){ V3 p=mx(P); float d=1e9f; b=CHEST; float by=body(P,bulk);
   for(int i=0;i<2;i++){ float yc=1.185f-i*0.062f; float s=smax(by-0.016f,fabsf(p.y-yc-0.12f*p.x)-0.025f,0.008f); s=smax(s,p.x-0.092f,0.01f); s=smax(s,-p.z,0.01f); put(d,b,s,SPINE); }
   { float z=ch==1?-0.045f:0.f,h=ch==2?0.75f:1.f; V3 c(0,1.385f,-0.205f+z); float w=ch==1?0.135f:0.105f; float k=poly(p,{{c+V3(w,0,0),{1,0.04f,-0.12f}},{c+V3(0,0.125f*h,0),{0,1,-0.25f}},{c+V3(0,-0.15f*h,0),{0,-1,-0.3f}},{c+V3(0,0,-0.055f),{0.12f,0.02f,-1}},{c+V3(0,0,0.08f),{0,0,1}},{c+V3(w*0.75f,0,-0.045f),{0.9f,0,-1}}},0.01f); k=smax(k,-sBox({p.x,rep(p.y-c.y+0.02f,0.026f,2),p.z},{0.052f,0,c.z-0.062f},{0.028f,0.0062f,0.018f},0.003f),0.003f); k=groove(k,p.x-0.012f,0.012f,0.007f); put(d,b,k,CHEST);
     if(ch==1){ float t=sCylAB(p,{0.10f,1.30f,-0.27f},{0.10f,1.53f,-0.25f},0.052f,0.012f); t=groove(t,fabsf(p.y-1.42f)-0.055f,0.006f,0.004f); put(d,b,t,CHEST);} if(ch!=1){ float t=sCylAB(p,{0.088f,1.265f,-0.2f},{0.088f,1.5f,-0.19f},0.03f,0.008f); put(d,b,t,CHEST);} }
   { // helmets
    float h;
    if(ch==0){ V3 c(0,1.705f,0.01f); h=poly(p,{{c+V3(0,0.128f,0),{0.12f,1,-0.05f}},{c+V3(0.06f,0.105f,0),{0.8f,1,0}},{c+V3(0.098f,0,0),{1,0.02f,0.05f}},{c+V3(0,0.07f,0.105f),{0.25f,0.75f,1}},{c+V3(0.02f,0.0f,0.142f),{0.35f,0.02f,1}},{c+V3(0,-0.06f,0.132f),{0.45f,-0.65f,1}},{c+V3(0.075f,-0.03f,0.085f),{1,-0.15f,0.8f}},{c+V3(0,0,-0.128f),{0.2f,0.1f,-1}},{c+V3(0,0.085f,-0.095f),{0.1f,1,-0.9f}},{c+V3(0,-0.108f,0),{0.05f,-1,-0.12f}}},0.011f);
      h=smax(h,-poly(p,{{c+V3(0,0.048f,0),{0,1,0}},{c+V3(0,-0.006f,0),{-0.28f,-1,0}},{c+V3(0.085f,0,0),{1,0,0}},{c+V3(0,0,0.085f),{0,0,-1}}},0.004f),0.004f); h=smax(h,-sBox({rep(p.x,0.018f,1),p.y,p.z},{0,1.635f,0.15f},{0.0045f,0.016f,0.02f},0.002f),0.003f); h=groove(h,p.x-0.04f+(p.y>1.76f||p.z<-0.02f?0:1),0.006f,0.0034f); h=std::min(h,sBox(p,{0.101f,1.70f,-0.015f},{0.012f,0.034f,0.034f},0.006f)); }
    else if(ch==1){ V3 c(0,1.70f,0.012f); h=poly(p,{{c+V3(0,0.112f,0),{0.05f,1,-0.05f}},{c+V3(0.075f,0.085f,0),{0.9f,1,0}},{c+V3(0.114f,0,0),{1,0,0.02f}},{c+V3(0,0.06f,0.122f),{0.12f,0.7f,1}},{c+V3(0,0,0.14f),{0.12f,-0.08f,1}},{c+V3(0.09f,0,0.105f),{1,0,1}},{c+V3(0,0,-0.12f),{0.1f,0.05f,-1}},{c+V3(0,-0.11f,0),{0,-1,0}}},0.014f); h=smax(h,-sBox(p,{0,1.722f,0.15f},{0.088f,0.0155f,0.04f},0.004f),0.004f); h=smax(h,-sBox({p.x-0.045f,rep(p.y-1.648f,0.017f,1),p.z},{0,0,0.15f},{0.022f,0.0042f,0.02f},0.002f),0.003f); h=groove(h,p.x-0.052f,0.007f,0.004f+(p.y>1.745f?0:-1)); h=std::min(h,sCylAB(p,{0.10f,1.70f,0.0f},{0.132f,1.70f,0.0f},0.036f,0.006f)); }
    else { V3 c(0,1.70f,0.012f); h=sEll(p,c+V3(0,0.015f,-0.012f),{0.093f,0.118f,0.122f}); h=smin(h,sEll(p,c+V3(0,-0.055f,0.05f),{0.055f,0.05f,0.075f}),0.04f); h=smax(h,-(p.y-1.592f),0.01f); h=smax(h,-sEll(p,{0.0f,1.712f,0.108f},{0.074f,0.030f,0.045f}),0.006f); h=groove(h,p.z-0.035f-0.4f*(p.y-1.70f),0.007f,0.0036f); h=groove(h,p.x-0.024f+(p.z<0.05f||p.y>1.75f?0:1),0.005f,0.003f); h=std::min(h,sBox(rx(p,{0.09f,1.72f,-0.03f},0.35f),{0.092f,1.735f,-0.035f},{0.009f,0.016f,0.062f},0.005f)); }
    put(d,b,h,HEAD); }
   return d; },lo,hi});
 // ---- polymer: pouches, straps, joints, visor frame
 m.layers.push_back({M_DARK,0,-2,V,[=](V3 P,int&b){ V3 p=mx(P); float d=1e9f; b=PELVIS; float by=body(P,bulk);
   put(d,b,p.x<0.25f?smax(by-0.018f,fabsf(p.y-1.055f)-0.021f,0.006f):1e9f,PELVIS); /* the belt stops at the hips: without the limit it also cuts slices out of the forearms */
   for(int i=0;i<2;i++){ V3 c(0.098f*bulk+i*0.052f*bulk,1.045f,0.112f*bulk-i*0.055f); V3 q=ry(p,c,0.55f+i*0.45f); float g=sBox(q,c,{0.024f,0.036f,0.021f},0.007f); g=groove(g,q.y-c.y-0.012f,0.004f,0.003f); put(d,b,g,PELVIS);} 
   { V3 c(0.07f,1.03f,-0.125f); float g=sBox(p,c,{0.045f,0.038f,0.028f},0.009f); g=groove(g,p.y-c.y-0.012f,0.004f,0.003f); put(d,b,g,PELVIS);} 
   { V3 a=lerp(J_SH,J_EL,0.62f); V3 z=normalize(J_EL-J_SH); float q=dot(p-a,z); float t=smax(by-0.013f,fabsf(q)-0.018f,0.006f); put(d,b,p.x>0.2f?t:1e9f,side(P,UARM_R)); }
   { V3 e=J_EL+V3(0.01f,0,-0.03f); float g=sEll(p,e,{0.043f*bulk,0.05f*bulk,0.036f}); put(d,b,g,side(P,FARM_R)); }
   { V3 a=lerp(J_HIP,J_KN,0.80f); float t=smax(by-0.012f,fabsf(p.y-a.y)-0.017f,0.006f); put(d,b,p.y<0.8f&&p.x<0.25f?t:1e9f,side(P,THIGH_R)); }
   { float g=sTorZ(p,{0.0f,1.395f,0},0.0f,0.0f); (void)g; }
   if(ch==0){ V3 c(0.198f*bulk,0.83f,0.005f); float g=sBox(rz(p,c,0.06f),c,{0.02f,0.085f,0.036f},0.008f); if(P.x<0)g=1e9f; put(d,b,g,THIGH_R); }
   put(d,b,smax(sCylY(p,{0,1.56f,0},0.074f,0.05f,0.01f),-1e3f,0.01f),HEAD);
   if(ch==2){ // scarf-cowl
     float r=sTorY(rx(p,{0,1.545f,0},-0.14f),{0,1.555f,-0.005f},0.095f,0.034f); r+=0.009f*sinf(atan2f(P.x,P.z)*5+P.y*55)+0.006f*fbm(P*22.f,2); put(d,b,r,CHEST); float t=sBox(rx(P,{-0.07f,1.42f,-0.17f},-0.05f+0.05f*sinf(P.y*22)),{-0.08f,1.33f,-0.262f},{0.055f,0.2f,0.007f},0.006f)+0.005f*sinf(P.x*90+P.y*6); put(d,b,t,CHEST); }
   return d; },lo,hi});
 // ---- bare metal: bolts, pistons, rails
 m.layers.push_back({M_STEEL,0,-2,V*0.85f,[=](V3 P,int&b){ V3 p=mx(P); float d=1e9f; b=CHEST; put(d,b,sCylAB(p,{0.17f,1.30f,-0.08f},{0.14f,1.08f,-0.085f},0.011f,0.002f),SPINE); put(d,b,sCylAB(p,{0.155f,1.17f,-0.083f},{0.14f,1.08f,-0.085f},0.0165f,0.003f),SPINE);
   put(d,b,sCylAB(p,J_KN+V3(-0.062f*bulk,0,0),J_KN+V3(0.074f*bulk,0,0),0.026f,0.005f),side(P,SHIN_R)); put(d,b,sCylAB(p,J_EL+V3(-0.04f,-0.012f,0),J_EL+V3(0.055f*bulk,0.012f,0),0.021f,0.004f),side(P,FARM_R));
   put(d,b,sCylAB(p,{0.128f,0.36f,-0.095f},{0.133f,0.16f,-0.082f},0.0085f,0.002f),side(P,SHIN_R)); if(ch!=2)put(d,b,sTorY(p,{0,1.555f,-0.005f},ch==1?0.118f:0.089f,0.0095f),CHEST);
   if(ch==0){ put(d,b,sCylAB(P,{-0.112f,1.745f,-0.03f},{-0.112f,1.90f,-0.055f},0.0042f),HEAD); put(d,b,sBox(P,{-0.112f,1.735f,-0.03f},{0.009f,0.02f,0.012f},0.003f),HEAD); }
   if(ch==1){ put(d,b,sTorX(p,{0.262f,1.505f,-0.03f},0.024f,0.006f),side(P,UARM_R)); }
   return d; },lo,hi});
 // ---- visors
 m.layers.push_back({M_VISOR,0,HEAD,0.0045f,[=](V3 P,int&){ V3 p=mx(P); if(ch==0){ V3 c(0,1.705f,0.01f); float v=poly(p,{{c+V3(0.02f,0.0f,0.127f),{0.35f,0.02f,1}},{c+V3(0.075f,0,0.08f),{1,-0.1f,0.8f}},{c+V3(0,0.055f,0),{0,1,0}},{c+V3(0,-0.02f,0),{0,-1,0}},{c+V3(0.088f,0,0),{1,0,0}},{c+V3(0,0,0.03f),{0,0,-1}}},0.004f); v=groove(v,p.x-0.0f,0.006f,0.004f); v=groove(v,p.y-1.728f+0.0f*p.x,0.004f,0.0022f); return v; }
   if(ch==1)return sBox(p,{0,1.722f,0.10f},{0.094f,0.02f,0.022f},0.004f); return sEll(p,{0,1.712f,0.07f},{0.08f,0.036f,0.07f}); },{-0.13f,1.62f,-0.02f},{0.13f,1.82f,0.2f}});
 // ---- lights
 m.layers.push_back({M_GLOW,0,-2,0.0042f,[=](V3 P,int&b){ V3 p=mx(P); float d=1e9f; b=CHEST; if(ch==0){ put(d,b,sBox(p,{0,1.40f,0.183f},{0.024f,0.0065f,0.008f},0.003f),CHEST); put(d,b,sBox(p,{0,1.42f,0.183f},{0.024f,0.0035f,0.008f},0.002f),CHEST); put(d,b,sBox(p,{0.114f,1.70f,0.002f},{0.002f,0.02f,0.0035f},0.001f),HEAD);} 
   if(ch==1){ put(d,b,sBox(p,{0.052f,1.40f,0.224f},{0.02f,0.007f,0.012f},0.003f),CHEST); put(d,b,sCylAB(p,{0.12f,1.70f,0.0f},{0.135f,1.70f,0.0f},0.009f,0.002f),HEAD);} 
   if(ch==2){ put(d,b,sBox(rz(p,{0.09f,1.44f,0.16f},0.54f),{0.085f,1.44f,0.1575f},{0.03f,0.0035f,0.012f},0.002f),CHEST); put(d,b,sSphere(P,{0.036f,1.712f,0.138f},0.0105f),HEAD);} 
   put(d,b,sBox(p,{0,1.36f,ch==1?-0.302f:-0.257f},{0.0045f,0.062f,0.0045f},0.002f),CHEST); return d; },lo,hi});
 // ---- upgrade tier plates: extra hulls that appear as armour is improved
 m.layers.push_back({M_ARMOR,1,-2,V,[=](V3 P,int&b){ V3 p=mx(P); float d=1e9f; b=CHEST; V3 c=J_SH+V3(0.075f,0.095f,0); V3 q=rz(p,c,-0.42f); float s=poly(q,{{c+V3(0,0.02f,0),{0,1,0}},{c+V3(0,-0.012f,0),{0,-1,0}},{c+V3(0.085f,0,0),{1,0.3f,0}},{c+V3(-0.075f,0,0),{-1,0.4f,0}},{c+V3(0,0,0.085f),{0.3f,0.3f,1}},{c+V3(0,0,-0.085f),{0.3f,0.3f,-1}}},0.007f); s=groove(s,fabsf(q.z-c.z)-0.04f,0.006f,0.0035f); put(d,b,s,side(P,UARM_R));
   V3 t=lerp(J_HIP,J_KN,0.42f)+V3(0.112f*bulk,0,0.012f); float u=poly(p,{{t+V3(0.014f,0,0),{1,0.08f,0}},{t+V3(-0.02f,0,0),{-1,0,0}},{t+V3(0,0.1f,0),{0,1,0.2f}},{t+V3(0,-0.1f,0),{0,-1,0.3f}},{t+V3(0,0,0.052f),{0.4f,0,1}},{t+V3(0,0,-0.052f),{0.4f,0,-1}}},0.007f); if(ch==0&&P.x>0)u=1e9f; put(d,b,u,side(P,THIGH_R)); return d; },lo,hi});
 m.layers.push_back({M_ARMOR2,2,-2,V,[=](V3 P,int&b){ V3 p=mx(P); float d=1e9f; b=CHEST; float z=(ch==1?0.055f:ch==2?-0.018f:0.f); V3 c(0.105f,1.315f,0.158f+z); V3 q=ry(p,c,0.24f); float s=poly(q,{{c+V3(0,0,0.022f),{0.1f,-0.4f,1}},{c+V3(0.05f,0,0),{1,0,0.3f}},{c+V3(-0.045f,0,0),{-1,0,0.3f}},{c+V3(0,0.035f,0),{0,1,0.3f}},{c+V3(0,-0.055f,0),{0.3f,-1,0.3f}},{c+V3(0,0,-0.03f),{0,0,-1}}},0.006f); put(d,b,s,CHEST);
   float n=sBoxAB(p,{0.10f,1.56f,-0.17f},{0.165f,1.72f,-0.24f},{0,0,1},0.022f,0.010f,0.005f); put(d,b,n,CHEST); return d; },lo,hi});
 m.layers.push_back({M_GLOW,2,CHEST,0.0042f,[=](V3 P,int&){ V3 p=mx(P); return sBoxAB(p,{0.112f,1.59f,-0.192f},{0.158f,1.703f,-0.241f},{0,0,1},0.006f,0.0085f,0.003f); },{-0.25f,1.5f,-0.32f},{0.25f,1.8f,-0.1f}});
 return m; }

// ------------------------------------------------------------------ first-person arms
// Bones: 0 right hand (grip space), 1 right forearm, 2 left hand (support space), 3 left forearm.
static float finger(V3 p,V3 a,V3 b,V3 c,V3 e,float r){ float d=sCone(p,a,b,r*1.04f,r); d=smin(d,sCone(p,b,c,r,r*0.95f),0.004f); d=smin(d,sCone(p,c,e,r*0.95f,r*0.86f),0.004f); return d; }
Model makeArms(int ch){ Model m; m.name=ch==0?"arms_kade":ch==1?"arms_rook":"arms_sorel"; m.aoR=0.05f; m.curvR=0.003f; m.lods={1.35f,2.4f}; float w=ch==1?1.12f:ch==2?0.94f:1.f;
 V3 wr(0.018f,-0.012f,-0.082f),er(0.055f,-0.105f,-0.34f),wl(-0.030f,-0.062f,-0.055f),el(-0.13f,-0.17f,-0.285f);
 m.bone("handR",-1,{0,0,0},{0,0,0.05f}); m.bone("farmR",-1,wr,er); m.bone("handL",-1,{0,0,0},{0,0,0.05f}); m.bone("farmL",-1,wl,el);
 V3 lo(-0.12f,-0.24f,-0.40f),hi(0.14f,0.13f,0.14f); V3 lo2(-0.24f,-0.28f,-0.36f),hi2(0.10f,0.10f,0.12f);
 // right hand wraps a vertical grip; index finger rides the receiver
 auto RH=[=](V3 p){ float d=sBox(rz(ry(p,{0.022f,0.002f,-0.034f},-0.5f),{0.022f,0.002f,-0.034f},0.06f),{0.026f,0.002f,-0.034f},{0.0165f*w,0.043f,0.034f},0.014f); d=smin(d,sCone(p,{0.018f,-0.004f,-0.052f},wr,0.032f*w,0.030f*w),0.02f);
  for(int i=0;i<3;i++){ float y=0.010f-i*0.0215f; float r=0.0112f*w-(i==2?0.001f:0); d=smin(d,finger(p,{0.034f,y+0.002f,-0.008f},{0.031f,y,0.030f},{0.0f,y-0.001f,0.0405f},{-0.024f,y-0.002f,0.020f},r),0.004f); }
  d=smin(d,finger(p,{0.034f,0.034f,-0.008f},{0.034f,0.037f,0.036f},{0.024f,0.037f,0.062f},{0.006f,0.037f,0.068f},0.0106f*w),0.005f);
  d=smin(d,finger(p,{0.012f,0.030f,-0.045f},{-0.014f,0.041f,-0.028f},{-0.027f,0.041f,0.004f},{-0.029f,0.038f,0.028f},0.0122f*w),0.009f); return d; };
 // left hand cradles a horizontal fore-end from below
 auto LH=[=](V3 p){ float d=sBox(rz(p,{-0.008f,-0.043f,-0.012f},0.35f),{-0.008f,-0.046f,-0.012f},{0.036f,0.0155f*w,0.041f},0.013f); d=smin(d,sCone(p,{-0.016f,-0.05f,-0.035f},wl,0.030f*w,0.030f*w),0.02f);
  for(int i=0;i<4;i++){ float z=0.030f-i*0.0215f; float r=0.0110f*w-(i==3?0.001f:0); d=smin(d,finger(p,{0.020f,-0.041f,z},{0.041f,-0.024f,z+0.004f},{0.041f,0.006f,z+0.006f},{0.027f,0.021f,z+0.006f},r),0.004f); }
  d=smin(d,finger(p,{-0.034f,-0.044f,0.0f},{-0.047f,-0.024f,0.018f},{-0.043f,0.002f,0.032f},{-0.034f,0.018f,0.044f},0.0122f*w),0.009f); return d; };
 auto fore=[=](V3 p,V3 a,V3 b){ return sCone(p,a,b,0.029f*w,0.046f*w); };
 auto local=[](V3 p,V3 a,V3 b,V3 up){ V3 z=normalize(b-a),x=normalize(cross(up,z)),y=cross(z,x); V3 q=p-a; return V3(dot(q,x),dot(q,y),dot(q,z)); };
 m.layers.push_back({M_RUBBER,0,-2,0.0023f,[=](V3 p,int&b){ float d=1e9f; b=0; float h=RH(p); h-=0.0006f*sinf(p.y*900)*smooth(0.03f,0.02f,fabsf(p.z-0.02f)); put(d,b,h,0); put(d,b,fore(p,wr,er)+0.0012f*sinf(dot(p-wr,normalize(er-wr))*420),1); return d; },lo,hi});
 m.layers.push_back({M_RUBBER,0,-2,0.0023f,[=](V3 p,int&b){ float d=1e9f; b=2; put(d,b,LH(p),2); put(d,b,fore(p,wl,el)+0.0012f*sinf(dot(p-wl,normalize(el-wl))*420),3); return d; },lo2,hi2});
 // armour plates over knuckles, back of hand and forearm
 auto cuff=[=](V3 p,V3 a,V3 b,V3 up){ V3 q=local(p,a,b,up); float t=sat((q.z-0.035f)/0.2f); float r=lerp(0.040f,0.056f,t)*w; float g=std::max(fabsf(q.x),fabsf(q.y))-r*0.95f; g=smax(g,(fabsf(q.x)+fabsf(q.y))*0.7071f-r*1.06f,0.005f); g=smax(g,-(q.z-0.03f-(q.y>0?0.012f:0)),0.004f); g=smax(g,q.z-0.30f,0.004f); g=groove(g,q.z-0.075f,0.0045f,0.0016f); g=groove(g,q.z-0.165f+fabsf(q.x)*0.4f,0.0045f,0.0016f); g=groove(g,q.x-0.018f*w+(q.z<0.075f||q.z>0.165f||q.y<0?1:0),0.004f,0.0014f);
   g=std::min(g,sBox(q,{0,r+0.003f,0.118f},{0.016f*w,0.007f,0.034f},0.003f)); g=smax(g,-sBox({q.x,q.y,rep(q.z-0.118f,0.011f,2)},{0,r+0.011f,0},{0.010f,0.004f,0.0026f},0.001f),0.001f); return g; };
 m.layers.push_back({M_ARMOR,0,-2,0.0021f,[=](V3 p,int&b){ float d=1e9f; b=0; put(d,b,cuff(p,wr,er,{0.5f,1,0}),1); V3 c(0.045f,0.006f,-0.034f); V3 q=ry(p,c,-0.5f); float h=sBox(q,c,{0.0055f,0.035f,0.027f},0.004f); h=smax(h,-(0.7f*(q.y-c.y)+(q.z-c.z)*-1.f+0.045f)*0.8f,0.003f); h=groove(h,q.y-c.y-0.014f,0.0025f,0.0011f); put(d,b,h,0);
   for(int i=0;i<4;i++){ float y=0.036f-i*0.0215f; V3 k(0.0435f*lerp(1.f,w,0.5f),y,0.008f+(i==0?0.004f:0)); put(d,b,sBox(ry(p,k,-0.08f),k,{0.0042f,0.0082f,0.0125f},0.003f),0); } return d; },lo,hi});
 m.layers.push_back({M_ARMOR,0,-2,0.0021f,[=](V3 p,int&b){ float d=1e9f; b=2; put(d,b,cuff(p,wl,el,{-0.7f,0.8f,0}),3); V3 c(-0.012f,-0.0625f,-0.014f); V3 q=rz(p,c,0.35f); float h=sBox(q,c,{0.028f,0.005f,0.032f},0.004f); h=groove(h,q.x-c.x-0.008f,0.0025f,0.0011f); put(d,b,h,2);
   for(int i=0;i<4;i++){ float z=0.032f-i*0.0215f; V3 k(0.0445f,-0.012f,z+0.004f); put(d,b,sBox(k+(p-k),k,{0.0042f*w+0.001f,0.0125f,0.0082f},0.003f),2); } return d; },lo2,hi2});
 m.layers.push_back({M_GLOW,0,3,0.0016f,[=](V3 p,int&){ V3 q=local(p,wl,el,{-0.7f,0.8f,0}); float t=sat((q.z-0.035f)/0.2f),r=lerp(0.040f,0.056f,t)*w; return sBox(q,{0.028f*w,r*0.80f+0.0f,0.205f},{0.0018f,0.0045f,0.024f},0.001f); },lo2,hi2});
 m.layers.push_back({M_STEEL,0,-2,0.0021f,[=](V3 p,int&b){ float d=1e9f; b=1; V3 q=local(p,wr,er,{0.5f,1,0}); put(d,b,sCylAB(q,{0.049f*w,0,0.055f},{0.058f*w,0,0.15f},0.0052f,0.001f),1); q=local(p,wr,er,{0.5f,1,0}); put(d,b,sTorZ(q,{0,0,0.026f},0.031f*w,0.0035f),1); return d; },lo,hi});
 m.layers.push_back({M_STEEL,0,3,0.0021f,[=](V3 p,int&){ V3 q=local(p,wl,el,{-0.7f,0.8f,0}); return std::min(sCylAB(q,{-0.049f*w,0,0.055f},{-0.058f*w,0,0.15f},0.0052f,0.001f),sTorZ(q,{0,0,0.026f},0.031f*w,0.0035f)); },lo2,hi2});
 return m; }
