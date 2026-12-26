#include "common.hlsli"
StructuredBuffer<Inst> insts : register(t0); StructuredBuffer<float4> bones : register(t1);
Texture2DArray tAlb : register(t2); Texture2DArray tNrm : register(t3); Texture2DArray tArm : register(t4);
Texture2D tMask : register(t5); Texture2D tTN : register(t6);
cbuffer Draw : register(b1) { uint instBase; uint drawFlags; float wireAlpha; float pad0; float4x4 drawVP; float4x4 drawPrev; };  // flags 1 = viewmodel, 2 = flat preview
struct MatDef { float4 a, b, c, d; }; // a: colour, metal | b: worn colour, rough | c: wear, tex, scale, normal | d: emissive, sss, dirt, tint slot
cbuffer Mats : register(b2) { MatDef mats[32]; };
struct VIn { float3 p:POSITION; float4 n:NORMAL; uint4 a:ATTR; uint4 bi:BIDX; float4 bw:BWGT; uint iid:SV_InstanceID; };
struct VOut { float4 pos:SV_Position; float3 rp:TEXCOORD0; float3 rn:TEXCOORD1; float3 r0:TEXCOORD2; float3 r1:TEXCOORD3; float2 ac:TEXCOORD4; float4 cur:TEXCOORD5; float4 prv:TEXCOORD6; float3 wp:TEXCOORD7; nointerpolation uint2 mi:TEXCOORD8; };
void skin(VIn i,uint base,out float4 a,out float4 b,out float4 c){ a=b=c=0; [unroll] for(int k=0;k<4;k++){ uint o=base+i.bi[k]*3; a+=bones[o]*i.bw[k]; b+=bones[o+1]*i.bw[k]; c+=bones[o+2]*i.bw[k]; } }
float3 x34(float4 a,float4 b,float4 c,float4 v){ return float3(dot(a,v),dot(b,v),dot(c,v)); }
VOut vsMain(VIn i){ VOut o; uint ii=instBase+i.iid; Inst I=insts[ii]; float3 n=i.n.xyz*2-1; float3 p=i.p; o.rp=p; o.rn=n; float3x3 R=float3x3(I.w0.xyz,I.w1.xyz,I.w2.xyz); float3 q=p; float4 a,b,c;
  if(I.id.x!=0xffffffff){ skin(i,I.id.x,a,b,c); p=x34(a,b,c,float4(i.p,1)); R=mul(R,float3x3(a.xyz,b.xyz,c.xyz)); skin(i,I.id.y,a,b,c); q=x34(a,b,c,float4(i.p,1)); }
  float3 w=x34(I.w0,I.w1,I.w2,float4(p,1)); float3 pw=x34(I.p0,I.p1,I.p2,float4(q,1)); o.wp=w; o.r0=R[0]; o.r1=R[1]; o.ac=float2(i.a.x,i.a.y)/255.0; o.mi=uint2(i.a.z,ii);
  o.pos=mul(drawVP,float4(w,1)); o.cur=o.pos; o.prv=mul(drawPrev,float4(pw,1));
  if(drawFlags&1)o.pos.z=0.3*o.pos.w+0.7*VMZ;
  return o; }
struct GOut { float4 alb:SV_Target0; float4 nrm:SV_Target1; float4 mat:SV_Target2; };
float lodOf(float3 p,float s){ float3 dx=ddx(p)*s*1024,dy=ddy(p)*s*1024; return 0.5*log2(max(max(dot(dx,dx),dot(dy,dy)),1e-6))-0.6; }
struct TriS { float3 alb; float3 dn; float3 arm; };
TriS tri1(float3 p,float3 n,float layer,float s,float lod,float r){ float3 w=pow(abs(n),5); w/=w.x+w.y+w.z; TriS o; float2 uv; int ax; if(r<w.x){uv=p.zy;ax=0;} else if(r<w.x+w.y){uv=p.xz;ax=1;} else {uv=p.xy;ax=2;} uv*=s; uv.y=-uv.y;
  o.alb=tAlb.SampleLevel(sWrap,float3(uv,layer),lod).rgb; float2 t=tNrm.SampleLevel(sWrap,float3(uv,layer),lod).rg*2-1; t.y=-t.y; o.arm=tArm.SampleLevel(sWrap,float3(uv,layer),lod).rgb; o.dn=ax==0?float3(0,t.y,t.x):ax==1?float3(t.x,0,t.y):float3(t.x,t.y,0); return o; }
void scanClip(float3 wp,float2 sp){ if(scanC.w>0){ float d=distance(wp,scanC.xyz); d+=1.2*vnoise(wp*0.9); if(d>misc.y)discard; } }
GOut psMain(VOut i,bool ff:SV_IsFrontFace){ GOut o; Inst I=insts[i.mi.y]; MatDef M=mats[i.mi.x]; if(!(drawFlags&3))scanClip(i.wp,i.pos.xy);
  float3 n=normalize(i.rn); if(i.mi.x==21&&((drawFlags&1)||ign(i.pos.xy)>0.30))discard; float s=M.c.z; float sc=length(I.w0.xyz); float r=ign(i.pos.xy); float3 sp=i.rp*sc+I.par.w*3.7; float lod=lodOf(sp,s); TriS t=tri1(sp,n,M.c.y,s,lod,r);
  float ao=i.ac.x,cu=(i.ac.y-0.5)*2; float4 mt=meanTex[(uint)M.c.y];
  uint slot=(uint)M.d.w; float3 base=M.a.rgb; if(slot==1)base=I.tintA.rgb; else if(slot==2)base=I.tintB.rgb; else if(slot==3)base=I.glow.rgb;
  if(i.mi.x==20)base=frac((i.rp.x+i.rp.y+i.rp.z)*2.6)<0.5||sc<0.5?base:float3(0.025,0.025,0.027); float3 tex=t.alb/max(mt.rgb,0.02); float tl=lum(t.alb)/max(lum(mt.rgb),0.02); float3 alb=base*lerp(1,lerp(tl.xxx,tex,0.45),0.85); float rough=saturate(M.b.w*lerp(1,t.arm.g/max(mt.w,0.05),0.8)); float metal=M.a.w;
  float nz=t.arm.r*0.5+tl*0.35; float wear=saturate((cu*2.6-0.42+(nz-0.6)*1.2)*M.c.x*2.2); wear=smoothstep(0.25,0.75,wear)*step(0.001,M.c.x);
  alb=lerp(alb,M.b.rgb*lerp(1,tl,0.6),wear); metal=lerp(metal,M.c.x>0.01&&M.d.y<0.1?0.95:metal,wear); rough=lerp(rough,0.36,wear*0.8);
  float dirt=saturate((1-ao)*1.5-0.15+0.3*(0.6-tl))*M.d.z; alb=lerp(alb,float3(0.060,0.052,0.046),dirt*0.75); rough=lerp(rough,0.92,dirt*0.8); metal*=1-dirt*0.8;
  float3 nr=normalize(n+t.dn*M.c.w); float3 w=normalize(float3(dot(i.r0,nr),dot(i.r1,nr),dot(cross(i.r0,i.r1)/max(length(i.r0),1e-4),nr)));
  float em=M.d.x; if(em>0){ if(i.mi.x==13){ float pulse=0.72+0.28*sin(camPos.w*2.1+dot(i.wp,float3(1.3,2.1,0.7))); float v=saturate(tl*0.9); base=I.glow.rgb; alb=lerp(base*float3(0.55,0.16,0.10),base,v*pulse); em*=lerp(0.35,1.15,v)*pulse*I.glow.w; } else if(i.mi.x==22){ float2 u=i.rp.xy; float ln=step(0.5,frac(u.y*28))*step(0.25,frac(u.x*9+floor(u.y*28)*0.37)); alb=I.glow.rgb*(0.12+0.5*ln); em*=I.glow.w; } else { alb=base; em*=I.glow.w; } rough=0.5; metal=0; }
  float wet=sunCol.w*saturate(w.y*0.7+0.45)*I.par.z; alb*=1-0.35*wet*(1-metal); rough=lerp(rough,0.16,wet*0.75);
  if(I.par.x>0){ alb=lerp(alb,1,I.par.x*0.6); em=max(em,I.par.x*0.25); }
  if(I.par.y>0){ float q=vnoise(i.rp*22/max(sc,0.3))*0.65+vnoise(i.rp*61/max(sc,0.3))*0.35; float e=q-I.par.y*1.08; if(e<0)discard; if(e<0.07){alb=lerp(float3(1,0.28,0.05),float3(1,0.7,0.3),1-e/0.07);em=0.62;} }
  o.alb=float4(saturate(alb),saturate(ao*lerp(1,t.arm.r,0.6))); o.nrm=float4(octE(w),rough,M.d.y); float2 v=i.cur.xy/i.cur.w-jitter.xy-(i.prv.xy/i.prv.w); v*=float2(0.5,-0.5); o.mat=float4(metal,saturate(em),I.id.z&1?encV(v):(128.0/255.0).xx); 
  if(I.id.z&1){ if(all(abs(o.mat.zw-128.0/255.0)<0.002))o.mat.z=129.0/255.0; } return o; }
// ---- shadows
struct SOut { float4 pos:SV_Position; float3 rp:TEXCOORD0; nointerpolation float2 dis:TEXCOORD1; };
SOut vsShadow(VIn i){ SOut o; Inst I=insts[instBase+i.iid]; float3 p=i.p; o.rp=p; if(I.id.x!=0xffffffff){ float4 a,b,c; skin(i,I.id.x,a,b,c); p=x34(a,b,c,float4(p,1)); } float3 w=x34(I.w0,I.w1,I.w2,float4(p,1)); o.pos=mul(drawVP,float4(w,1)); o.pos.z=max(o.pos.z,0.0001); o.dis=float2(I.par.y,length(I.w0.xyz)); return o; }
void psShadow(SOut i){ if(i.dis.x>0){ float q=vnoise(i.rp*22/max(i.dis.y,0.3))*0.65+vnoise(i.rp*61/max(i.dis.y,0.3))*0.35; if(q<i.dis.x*1.08)discard; } }
// ---- terrain
struct TIn { float3 p:POSITION; float4 n:NORMAL; }; struct TOut { float4 pos:SV_Position; float3 wp:TEXCOORD0; float3 n:TEXCOORD1; };
TOut vsTerrain(TIn i){ TOut o; o.wp=i.p; o.n=i.n.xyz*2-1; o.pos=mul(drawVP,float4(i.p,1)); return o; }
float4 vsTerrainShadow(TIn i):SV_Position{ float4 p=mul(drawVP,float4(i.p,1)); p.z=max(p.z,0.0001); return p; }
float ripple(float2 p,float t){ float2 c=floor(p); float r=0; [unroll] for(int y=0;y<2;y++)[unroll] for(int x=0;x<2;x++){ float2 q=c+float2(x,y); float3 h=hash3(float3(q,3)); float tt=frac(t*0.9+h.z); float d=length(p-q-h.xy*0.6-0.2+0.0); r+=sin(clamp((d-tt*0.8)*28,-3.14,3.14))*(1-tt)*smoothstep(0.8,0.1,d); } return r; }
GOut psTerrain(TOut i){ GOut o; scanClip(i.wp,i.pos.xy); float3 p=i.wp; bool nearT=pad0<0.5; float3 n; float4 mk; float2 muv=(p.xz+128)/256.0; muv=(muv*512+0.5)/513; if(nearT){ n=normalize(tTN.Sample(sLin,muv).xyz*2-1); mk=tMask.Sample(sLin,muv); } else { n=normalize(i.n); mk=float4(0,0.5,0,1); }
  float dist_=distance(p,camPos.xyz); float r=ign(i.pos.xy); float mac=tArm.SampleLevel(sWrap,float3(p.xz*0.021,2),2.5).b; float mac2=tAlb.SampleLevel(sWrap,float3(p.xz*0.0057+0.3,1),1).g/max(meanTex[1].g,0.02);
  float rockW=smoothstep(0.865,0.77,n.y+(mac-0.5)*0.16); float gravW=smoothstep(0.38,0.62,mk.g+(mac-0.5)*0.55); float3 alb,dn,arm; float layer; float cs=nearT?1:0.22;
  if(rockW>r){ float s=0.16*cs; TriS t=tri1(p,n,0,s,lodOf(p,s),frac(r*7.31+0.37)); alb=t.alb*lerp(1.5,2.3,mac2*0.5); dn=t.dn*1.15; arm=t.arm; layer=0; }
  else { layer=gravW>frac(r*3.77+0.11)?2:1; float s=(layer>1.5?0.36:0.42)*cs; float2 uv=p.xz*s; if(layer>1.5)uv=mul(uv,float2x2(0.8,-0.6,0.6,0.8)); uv.y=-uv.y; alb=tAlb.Sample(sAniso,float3(uv,layer)).rgb; float2 t=tNrm.Sample(sAniso,float3(uv,layer)).rg*2-1; t.y=-t.y; if(layer>1.5)t=mul(t,float2x2(0.8,0.6,-0.6,0.8)); arm=tArm.Sample(sAniso,float3(uv,layer)).rgb; dn=float3(t.x,0,t.y)*1.1; float g=lum(alb); alb=lerp(g.xxx*float3(0.98,0.98,1.03),alb,0.22)*(layer>1.5?0.95:0.78); }
  alb*=lerp(0.72,1.2,saturate(mac2*0.55)); alb*=float3(0.94,0.96,1.03); float rough=arm.g; float ao=mk.a*lerp(1,arm.r,0.8);
  float wetG=saturate(sunDir.w); float damp=saturate(wetG*0.55+mk.r*0.9)*(1-rockW*0.4); alb*=lerp(1,0.50,damp); rough=lerp(rough,0.42,damp*0.8); float lvl=mk.r*(0.72+0.7*wetG)-0.40+(0.5-arm.b)*0.42*(1-rockW); float pud=smoothstep(0.0,0.10,lvl)*step(rockW,r+0.4)*(nearT?1:0);
  if(pud>0){ float2 rp=0; if(sunCol.w>0.01&&dist_<22){ float e=0.03; float a=ripple(p.xz*2.6,camPos.w),b=ripple((p.xz+float2(e,0))*2.6,camPos.w),c=ripple((p.xz+float2(0,e))*2.6,camPos.w); rp=float2(a-b,a-c)*0.9*sunCol.w; } dn=lerp(dn,float3(rp.x,0,rp.y),pud); alb*=lerp(1,0.42,pud); rough=lerp(rough,0.045,pud); n=normalize(lerp(n,float3(0,1,0),pud)); ao=lerp(ao,1,pud*0.6); }
  float em=0; if(mk.b>0.02){ float cr=tArm.SampleLevel(sWrap,float3(p.xz*0.16,0),1).b; float c2=vnoise(p*1.7); float v=saturate(mk.b*1.25-0.15); float crack=smoothstep(0.30,0.16,cr+0.18*c2)*v; alb=lerp(alb,alb*float3(0.55,0.42,0.42),v); if(crack>0.02){ float pu=0.7+0.3*sin(camPos.w*1.7+p.x*0.6+p.z*0.8); alb=lerp(alb,float3(1,0.30,0.07),saturate(crack*2)); em=crack*0.42*pu; } }
  float3 w=normalize(n+dn*lerp(1,0.35,saturate(dist_/160))); o.alb=float4(saturate(alb),ao); o.nrm=float4(octE(w),rough,0); o.mat=float4(0,em,(128.0/255.0).xx); return o; }
// ---- wireframe: the same meshes drawn as glowing edges
struct WOut { float4 pos:SV_Position; float3 wp:TEXCOORD0; float3 c:TEXCOORD1; float a:TEXCOORD2; };
WOut vsWire(VIn i){ WOut o; Inst I=insts[instBase+i.iid]; float3 p=i.p; float3 n=i.n.xyz*2-1; if(I.id.x!=0xffffffff){ float4 a,b,c; skin(i,I.id.x,a,b,c); p=x34(a,b,c,float4(p,1)); } float3 w=x34(I.w0,I.w1,I.w2,float4(p,1)); o.wp=w; o.pos=mul(drawVP,float4(w,1)); if(drawFlags&1)o.pos.z=0.3*o.pos.w+0.7*VMZ; o.pos.z*=1.0015; o.c=lerp(float3(0.30,0.85,1.0),I.glow.rgb,0.55); o.a=0.35+0.65*saturate((i.a.y/255.0-0.45)*4); return o; }
WOut vsWireT(TIn i){ WOut o; o.wp=i.p; o.pos=mul(drawVP,float4(i.p+float3(0,0.015,0),1)); o.c=float3(0.18,0.55,0.75); o.a=0.55; return o; }
float4 psWire(WOut i):SV_Target{ float d=distance(i.wp,scanC.xyz); float a=wireAlpha*i.a; float3 c=i.c; if(scanC.w>0&&!(drawFlags&3)){ float e=d+1.2*vnoise(i.wp*0.9)-misc.y; if(e<-2.5)discard; float edge=exp(-abs(e)*0.55); a*=smoothstep(-2.5,0,e)*(0.42+2.6*edge)*smoothstep(150,40,d); c=lerp(c,float3(1,0.95,0.85),edge*0.7); } else if(!(drawFlags&3)) a*=smoothstep(170,30,distance(i.wp,camPos.xyz)); return float4(c*a*1.6,0); }
// ---- energy shells
struct EOut { float4 pos:SV_Position; float3 wp:TEXCOORD0; float3 n:TEXCOORD1; float3 rp:TEXCOORD2; nointerpolation uint ii:TEXCOORD3; };
EOut vsShell(VIn i){ EOut o; uint ii=instBase+i.iid; Inst I=insts[ii]; float3 p=i.p,n=i.n.xyz*2-1; float inflate=0.035/max(length(I.w0.xyz),0.01); float3x3 R=float3x3(I.w0.xyz,I.w1.xyz,I.w2.xyz); p+=n*inflate; o.rp=i.p; if(I.id.x!=0xffffffff){ float4 a,b,c; skin(i,I.id.x,a,b,c); p=x34(a,b,c,float4(p,1)); R=mul(R,float3x3(a.xyz,b.xyz,c.xyz)); } float3 w=x34(I.w0,I.w1,I.w2,float4(p,1)); o.wp=w; o.n=normalize(mul(R,n)); o.pos=mul(drawVP,float4(w,1)); o.ii=ii; return o; }
float4 psShell(EOut i):SV_Target{ Inst I=insts[i.ii]; float3 v=normalize(camPos.xyz-i.wp); float f=pow(1-saturate(abs(dot(v,normalize(i.n)))),2.2); float3 q=i.rp*9; float w=vnoise(q+camPos.w*1.4)*0.6+vnoise(q*2.3-camPos.w*2)*0.4; float band=smoothstep(0.06,0.0,abs(w-0.5)); float s=I.par.x; return float4(I.glow.rgb*(f*0.9+band*0.55*(0.25+s))*I.glow.w,0); }
