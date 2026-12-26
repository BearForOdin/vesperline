// GLSL ES 3.00 programs for the phone renderer. One forward pass, tiled light lists, two shadow maps, analytic fog.
#pragma once
static const char*GL_COMMON=R"(#version 300 es
precision highp float; precision highp int; precision highp sampler2D; precision highp sampler2DArray; precision highp sampler2DShadow; precision highp samplerCube; precision highp sampler3D; precision highp usampler2D;
#define PI 3.14159265
#define ZN 0.05
#define VMZ 0.02
#define sat(x) clamp(x,0.,1.)
#define MUL(M,v) vec4(dot(M[0],v),dot(M[1],v),dot(M[2],v),dot(M[3],v))
layout(std140) uniform Frame { vec4 VP[4]; vec4 cas0[4]; vec4 cas1[4]; vec4 camPos,camR,camU,camF,sunDir,sunCol; vec4 sh[9]; vec4 screen,outRes,fogA,fogCol,misc,scanC,post,post2,grade,flashL,casR,weather,skyP; vec4 meanTex[12]; };
float ign(vec2 p){ return fract(52.9829189*fract(dot(p,vec2(0.06711056,0.00583715)))); }
vec3 hash3(vec3 p){ p=fract(p*vec3(.1031,.1030,.0973)); p+=dot(p,p.yxz+33.33); return fract((p.xxy+p.yxx)*p.zyx); }
float hash1(vec3 p){ p=fract(p*.1031); p+=dot(p,p.zyx+31.32); return fract((p.x+p.y)*p.z); }
float vnoise(vec3 x){ vec3 i=floor(x),f=fract(x); f=f*f*(3.-2.*f); return mix(mix(mix(hash1(i),hash1(i+vec3(1,0,0)),f.x),mix(hash1(i+vec3(0,1,0)),hash1(i+vec3(1,1,0)),f.x),f.y),mix(mix(hash1(i+vec3(0,0,1)),hash1(i+vec3(1,0,1)),f.x),mix(hash1(i+vec3(0,1,1)),hash1(i+vec3(1,1,1)),f.x),f.y),f.z); }
vec3 shIrr(vec3 n){ return max(vec3(0),sh[0].rgb*0.282095+0.488603*(sh[1].rgb*n.y+sh[2].rgb*n.z+sh[3].rgb*n.x)+1.092548*(sh[4].rgb*n.x*n.y+sh[5].rgb*n.y*n.z+sh[7].rgb*n.x*n.z)+sh[6].rgb*0.315392*(3.*n.z*n.z-1.)+sh[8].rgb*0.546274*(n.x*n.x-n.y*n.y)); }
float lum(vec3 c){ return dot(c,vec3(0.2126,0.7152,0.0722)); }
vec4 glPos(vec4 p){ p.z=2.*p.z-p.w; return p; }
)";
// ---- lighting shared by meshes and ground
static const char*GL_LIGHT=R"(
uniform sampler2DShadow tSh0,tSh1; uniform samplerCube tEnv; uniform usampler2D tTile; layout(std140) uniform Lights { vec4 lgt[128]; };
float pcf0(vec3 q){ vec2 t=vec2(1./casR.z); float z=q.z; float s=texture(tSh0,vec3(q.xy+t*vec2(-0.9,-0.4),z))+texture(tSh0,vec3(q.xy+t*vec2(0.4,-0.9),z))+texture(tSh0,vec3(q.xy+t*vec2(0.9,0.4),z))+texture(tSh0,vec3(q.xy+t*vec2(-0.4,0.9),z)); return s*0.25; }
float sunShadow(vec3 p,vec3 n){ vec4 a=vec4(p+n*casR.x*1.2,1.); vec3 q=vec3(dot(cas0[0],a),dot(cas0[1],a),dot(cas0[2],a)); float m=max(abs(q.x),abs(q.y)); float s0=1.,s1=1.; if(m<0.98)s0=pcf0(vec3(q.xy*0.5+0.5,q.z-0.00018)); float k=smoothstep(0.86,0.97,m); if(k>0.){ a=vec4(p+n*casR.y*1.2,1.); q=vec3(dot(cas1[0],a),dot(cas1[1],a),dot(cas1[2],a)); if(max(abs(q.x),abs(q.y))<0.98)s1=texture(tSh1,vec3(q.xy*0.5+0.5,q.z-0.0004)); } return mix(s0,s1,k); }
vec3 brdf(vec3 n,vec3 v,vec3 l,vec3 dc,vec3 f0,float a,out float nl){ nl=sat(dot(n,l)); vec3 h=normalize(v+l); float nh=sat(dot(n,h)),nv=sat(abs(dot(n,v)))+1e-4,vh=sat(dot(v,h)); float a2=a*a; float q=nh*nh*(a2-1.)+1.; float D=a2/(PI*q*q); float k=a*0.5; float V=0.25/((nv*(1.-k)+k)*(nl*(1.-k)+k)); float e=1.-vh,e2=e*e; vec3 F=f0+(1.-f0)*e2*e2*e; return dc/PI+min(D*V,40.)*F; }
vec3 envB(vec3 f0,float r,float nv){ const vec4 c0=vec4(-1,-0.0275,-0.572,0.022),c1=vec4(1,0.0425,1.04,-0.04); vec4 q=r*c0+c1; float a=min(q.x*q.x,exp2(-9.28*nv))*q.x+q.y; vec2 ab=vec2(-1.04,1.04)*a+q.zw; return f0*ab.x+ab.y; }
vec4 fogOf(vec3 rd,float len){ float k=fogA.y,y0=max(camPos.y-fogA.z,0.),ry=abs(rd.y)<1e-3?1e-3:rd.y; float od=fogA.x*exp(-y0*k)*(1.-exp(-clamp(ry*k*len,-6.,40.)))/(ry*k); od=clamp(od,0.,len>1300.?1.1:6.); float e=exp(-od); float mk=dot(rd,sunDir.xyz),g=fogA.w; float b=1.+g*g-2.*g*mk; float ph=(1.-g*g)/(b*sqrt(b))*0.25+0.10; vec3 amb=shIrr(vec3(rd.x*0.6,0.55,rd.z*0.6))*0.62*fogCol.rgb; vec3 sc=sunCol.rgb*fogCol.rgb*ph*0.32*0.8; return vec4((1.-e)*(sc+amb+weather.x*vec3(0.5,0.6,0.8)*0.5),e); }
vec3 shade(vec3 p,vec3 n,vec3 g,vec3 alb,float rough,float metal,float AO,float sss,bool vm){ vec3 ray=p-camPos.xyz; vec3 v=normalize(-ray); vec3 dx=dFdx(n),dy=dFdy(n); float va=min(0.5*(dot(dx,dx)+dot(dy,dy)),0.16); rough=sqrt(sqrt(sat(pow(rough,4.)+va*va+va*0.18))); rough=max(rough,0.045); AO=AO*mix(1.,AO,0.25);
  vec3 dc=alb*(1.-metal); vec3 f0=mix(vec3(0.04),alb,metal); float a=rough*rough,nv=sat(dot(n,v)); vec3 c=vec3(0); float nl; vec3 L=sunDir.xyz; vec3 b=brdf(n,v,L,dc,f0,a,nl); float s=0.; if(nl>0.||sss>0.2)s=sunShadow(vm?camPos.xyz+camF.xyz*0.2:p,vm?vec3(0):g); c+=b*nl*sunCol.rgb*s;
  if(sss>0.2){ float wr=sat((dot(n,L)+0.45)/1.45); c+=dc/PI*(wr-nl)*sunCol.rgb*mix(0.35,1.,s)*vec3(1.0,0.55,0.42)*0.8; float q=sat(dot(-v,L)); q*=q; c+=dc*q*q*sunCol.rgb*s*0.12*(1.-nv); }
  c+=dc*shIrr(n)*AO*mix(1.,1.12,sss); vec3 rf=reflect(-v,n); vec3 e=textureLod(tEnv,rf,sqrt(rough)*5.2).rgb; float so=sat(pow(nv+AO,exp2(-16.*rough-1.))-1.+AO); so*=sat(1.15+min(rf.y,0.)*0.8); c+=e*envB(f0,rough,nv)*so; c+=weather.x*vec3(0.7,0.8,1)*dc*sat(n.y*0.5+0.6)*0.9*AO;
  uvec4 tl=texelFetch(tTile,ivec2(clamp(gl_FragCoord.xy*screen.zw,0.,0.9999)*vec2(24,14)),0); for(int i=0;i<NL;i++){ uint k=(tl[i>>2]>>uint((i&3)*8))&255u; if(k>63u)break; vec4 g0=lgt[k*2u],g1=lgt[k*2u+1u]; vec3 d=g0.xyz-p; float d2=dot(d,d); float f=d2/(g0.w*g0.w); f=sat(1.-f*f); if(f<=0.)continue; float at=f*f/(d2+0.04+g1.w); vec3 l=d*inversesqrt(d2); float nn; vec3 q=brdf(n,v,l,dc,f0,max(a,0.03),nn); c+=q*nn*g1.rgb*at*mix(1.,AO,0.5); if(sss>0.2)c+=dc/PI*sat(0.4-dot(n,l)*0.4)*g1.rgb*at*0.35; }
  if(flashL.x>0.&&!vm){ vec3 lp=camPos.xyz+normalize(camR.xyz)*0.16-normalize(camU.xyz)*0.12; vec3 d=lp-p; float d2=dot(d,d); vec3 l=d*inversesqrt(d2); float cs=dot(-l,camF.xyz); float t=smoothstep(flashL.z,flashL.y,cs); if(t>0.){ float ring=1.-0.22*smoothstep(0.985,0.975,cs)*smoothstep(0.955,0.968,cs); float nn; vec3 q=brdf(n,v,l,dc,f0,a,nn); c+=q*nn*t*ring*flashL.w/(d2*0.6+1.5)*vec3(1,0.97,0.9); } } return c; }
layout(location=0) out vec4 oC; void outc(vec3 c,vec3 wp,bool vm){ if(!vm){ vec3 r=wp-camPos.xyz; float l=length(r); vec4 f=fogOf(r/l,l); c=c*f.w+f.rgb; } oC=vec4(min(c,vec3(60))*skyP.z,1); }
void scanClip(vec3 wp){ if(scanC.w>0.){ float d=distance(wp,scanC.xyz)+1.2*vnoise(wp*0.9); if(d>misc.y)discard; } }
uniform sampler2DArray tAlb,tNrm,tArm;
float lodOf(vec3 p,float s){ vec3 dx=dFdx(p)*s*1024.,dy=dFdy(p)*s*1024.; return 0.5*log2(max(max(dot(dx,dx),dot(dy,dy)),1e-6))-0.6; }
struct TriS { vec3 alb,dn,arm; };
TriS samp(int ax,vec3 p,float layer,float lod){ TriS o; vec2 uv=ax==0?p.zy:ax==1?p.xz:p.xy; uv.y=-uv.y; o.alb=textureLod(tAlb,vec3(uv,layer),lod).rgb; vec2 t=textureLod(tNrm,vec3(uv,layer),max(lod-1.,0.)).rg*2.-1.; t.y=-t.y; o.arm=textureLod(tArm,vec3(uv,layer),max(lod-1.,0.)).rgb; o.dn=ax==0?vec3(0,t.y,t.x):ax==1?vec3(t.x,0,t.y):vec3(t,0); return o; }
TriS tri2(vec3 p,vec3 n,float layer,float s,float lod){ vec3 w=abs(n); w=w*w*w*w; p*=s; int a=w.x>w.y?(w.x>w.z?0:2):(w.y>w.z?1:2); w/=w.x+w.y+w.z; vec3 r=w; r[a]=-1.; int b=r.x>r.y?(r.x>r.z?0:2):(r.y>r.z?1:2); TriS o=samp(a,p,layer,lod); float k=w[b]/(w[a]+w[b]); k=sat((k-0.12)/0.76); if(k>0.01){ TriS q=samp(b,p,layer,lod); o.alb=mix(o.alb,q.alb,k); o.dn=mix(o.dn,q.dn,k); o.arm=mix(o.arm,q.arm,k); } return o; }
)";
static const char*GL_MESHIN=R"(
layout(location=0) in vec3 aP; layout(location=1) in vec4 aN; layout(location=2) in uvec4 aA; layout(location=3) in uvec4 aB; layout(location=4) in vec4 aW;
layout(location=5) in vec4 iW0; layout(location=6) in vec4 iW1; layout(location=7) in vec4 iW2; layout(location=8) in vec4 iTA; layout(location=9) in vec4 iTB; layout(location=10) in vec4 iGl; layout(location=11) in vec4 iPar; layout(location=12) in uvec4 iId;
uniform vec4 uM[4]; uniform float uVM; uniform sampler2D tBone;
vec4 bn(uint o){ return texelFetch(tBone,ivec2(int(o&1023u),int(o>>10)),0); }
void skin(out vec4 a,out vec4 b,out vec4 c){ a=b=c=vec4(0); for(int k=0;k<4;k++){ float w=aW[k]; if(w<=0.)continue; uint o=iId.x+aB[k]*3u; a+=bn(o)*w; b+=bn(o+1u)*w; c+=bn(o+2u)*w; } }
vec3 x34(vec4 a,vec4 b,vec4 c,vec4 v){ return vec3(dot(a,v),dot(b,v),dot(c,v)); }
)";
static const char*GL_MATS=R"(
layout(std140) uniform Mats { vec4 mats[128]; };
)";
static const char*VS_MESH=R"(
out vec3 rp,rn,r0,r1,wp; out vec2 ac; flat out uint mi; flat out vec4 vB,vG,vPar;
void main(){ vec3 n=aN.xyz*2.-1.; vec3 p=aP; rp=p; rn=n; vec3 a0=iW0.xyz,a1=iW1.xyz,a2=iW2.xyz; vec3 R0=a0,R1=a1; if(iId.x!=0xffffffffu){ vec4 a,b,c; skin(a,b,c); p=x34(a,b,c,vec4(aP,1)); R0=a0.x*a.xyz+a0.y*b.xyz+a0.z*c.xyz; R1=a1.x*a.xyz+a1.y*b.xyz+a1.z*c.xyz; }
  vec3 w=x34(iW0,iW1,iW2,vec4(p,1)); wp=w; r0=R0; r1=R1; ac=vec2(aA.xy)/255.; mi=aA.z; int m=int(aA.z)*4; int slot=int(mats[m+3].w); vec3 base=mats[m].rgb; if(slot==1)base=iTA.rgb; else if(slot==2)base=iTB.rgb; else if(slot==3)base=iGl.rgb; vB=vec4(base,length(a0)); vG=iGl; vPar=iPar;
  vec4 q=MUL(uM,vec4(w,1)); if(uVM>0.5)q.z=0.3*q.w+0.7*VMZ; gl_Position=glPos(q); }
)";
static const char*FS_MESH=R"(
in vec3 rp,rn,r0,r1,wp; in vec2 ac; flat in uint mi; flat in vec4 vB,vG,vPar; uniform float uVM;
void main(){ bool vm=uVM>0.5; if(mi==21u)discard; if(!vm)scanClip(wp); int m=int(mi)*4; vec4 A=mats[m],B=mats[m+1],C=mats[m+2],D=mats[m+3];
  vec3 n=normalize(rn); float sc=vB.w; vec3 sp=rp*sc+vPar.w*3.7; TriS t=tri2(sp,n,C.y,C.z,lodOf(sp,C.z)); float ao=ac.x,cu=(ac.y-0.5)*2.; vec4 mt=meanTex[int(C.y)]; vec3 base=vB.rgb;
  if(mi==20u)base=fract((rp.x+rp.y+rp.z)*2.6)<0.5||sc<0.5?base:vec3(0.025,0.025,0.027); vec3 tex=t.alb/max(mt.rgb,vec3(0.02)); float tl=lum(t.alb)/max(lum(mt.rgb),0.02); vec3 alb=base*mix(vec3(1),mix(vec3(tl),tex,0.45),0.85); float rough=sat(B.w*mix(1.,t.arm.g/max(mt.w,0.05),0.8)); float metal=A.w;
  float nz=t.arm.r*0.5+tl*0.35; float wear=sat((cu*2.6-0.42+(nz-0.6)*1.2)*C.x*2.2); wear=smoothstep(0.25,0.75,wear)*step(0.001,C.x);
  alb=mix(alb,B.rgb*mix(1.,tl,0.6),wear); metal=mix(metal,C.x>0.01&&D.y<0.1?0.95:metal,wear); rough=mix(rough,0.36,wear*0.8);
  float dirt=sat((1.-ao)*1.5-0.15+0.3*(0.6-tl))*D.z; alb=mix(alb,vec3(0.060,0.052,0.046),dirt*0.75); rough=mix(rough,0.92,dirt*0.8); metal*=1.-dirt*0.8;
  vec3 nr=normalize(n+t.dn*C.w); vec3 r2=cross(r0,r1)/max(length(r0),1e-4); vec3 w=normalize(vec3(dot(r0,nr),dot(r1,nr),dot(r2,nr))),gn=normalize(vec3(dot(r0,n),dot(r1,n),dot(r2,n)));
  float em=D.x; vec3 emC=alb; if(em>0.){ if(mi==13u){ float pulse=0.72+0.28*sin(camPos.w*2.1+dot(wp,vec3(1.3,2.1,0.7))); float v=sat(tl*0.9); base=vG.rgb; alb=mix(base*vec3(0.55,0.16,0.10),base,v*pulse); em*=mix(0.35,1.15,v)*pulse*vG.w; } else if(mi==22u){ vec2 u=rp.xy; float ln=step(0.5,fract(u.y*28.))*step(0.25,fract(u.x*9.+floor(u.y*28.)*0.37)); alb=vG.rgb*(0.12+0.5*ln); em*=vG.w; } else { alb=base; em*=vG.w; } rough=0.5; metal=0.; }
  float wet=sunCol.w*sat(w.y*0.7+0.45)*vPar.z; alb*=1.-0.35*wet*(1.-metal); rough=mix(rough,0.16,wet*0.75);
  if(vPar.x>0.){ alb=mix(alb,vec3(1),vPar.x*0.6); em=max(em,vPar.x*0.25); }
  if(vPar.y>0.){ float q=vnoise(rp*22./max(sc,0.3))*0.65+vnoise(rp*61./max(sc,0.3))*0.35; float e=q-vPar.y*1.08; if(e<0.)discard; if(e<0.07){alb=mix(vec3(1,0.28,0.05),vec3(1,0.7,0.3),1.-e/0.07);em=0.62;} }
  alb=sat(alb); em=sat(em); vec3 c=shade(wp,w,gn,alb,rough,metal,sat(ao*mix(1.,t.arm.r,0.6)),D.y,vm); if(em>0.004)c+=alb*(exp2(em*6.2)-1.); outc(c,wp,vm); }
)";
static const char*VS_SHADOW=R"(
void main(){ vec3 p=aP; if(iId.x!=0xffffffffu){ vec4 a,b,c; skin(a,b,c); p=x34(a,b,c,vec4(p,1)); } vec3 w=x34(iW0,iW1,iW2,vec4(p,1)); vec4 q=MUL(uM,vec4(w,1)); q.z=max(q.z,0.0001); if(iPar.y>0.45)q.x=9.; gl_Position=glPos(q); }
)";
static const char*FS_NONE="void main(){}\n";
static const char*VS_TERR=R"(
layout(location=0) in vec3 aP; layout(location=1) in vec4 aN; uniform vec4 uM[4]; out vec3 wp,vn; void main(){ wp=aP; vn=aN.xyz*2.-1.; vec4 q=MUL(uM,vec4(aP,1)); 
#ifdef SHADOW
  q.z=max(q.z,0.0001);
#endif
  gl_Position=glPos(q); }
)";
static const char*FS_TERR=R"(
in vec3 wp,vn; uniform float uFar; uniform sampler2D tMask,tTN;
float ripple(vec2 p,float t){ vec2 c=floor(p); float r=0.; for(int y=0;y<2;y++)for(int x=0;x<2;x++){ vec2 q=c+vec2(x,y); vec3 h=hash3(vec3(q,3)); float tt=fract(t*0.9+h.z); float d=length(p-q-h.xy*0.6-0.2); r+=sin(clamp((d-tt*0.8)*28.,-3.14,3.14))*(1.-tt)*smoothstep(0.8,0.1,d); } return r; }
void main(){ scanClip(wp); vec3 p=wp; bool nearT=uFar<0.5; vec3 n; vec4 mk; vec2 muv=(p.xz+128.)/256.; muv=(muv*512.+0.5)/513.; vec4 tn=texture(tTN,muv),tm=texture(tMask,muv); if(nearT){ n=normalize(tn.xyz*2.-1.); mk=tm; } else { n=normalize(vn); mk=vec4(0,0.5,0,1); } vec3 gn=n;
  float dist_=distance(p,camPos.xyz); float mac=textureLod(tArm,vec3(p.xz*0.021,2),1.5).b; float mac2=textureLod(tAlb,vec3(p.xz*0.0057+0.3,1),1.).g/max(meanTex[1].g,0.02); float cs=nearT?1.:0.22;
  float rockW=smoothstep(0.865,0.77,n.y+(mac-0.5)*0.16); float gravW=smoothstep(0.38,0.62,mk.g+(mac-0.5)*0.55); vec3 alb,dn,arm; float lr=lodOf(p,0.16*cs);
  { vec2 u1=p.xz*0.42*cs,u2=p.xz*0.36*cs; u2=vec2(u2.x*0.8+u2.y*0.6,-u2.x*0.6+u2.y*0.8); u1.y=-u1.y;u2.y=-u2.y; vec3 a1=texture(tAlb,vec3(u1,1)).rgb,a2=texture(tAlb,vec3(u2,2)).rgb,m1=texture(tArm,vec3(u1,1)).rgb,m2=texture(tArm,vec3(u2,2)).rgb; vec2 n1=texture(tNrm,vec3(u1,1)).rg*2.-1.,n2=texture(tNrm,vec3(u2,2)).rg*2.-1.; n1.y=-n1.y;n2.y=-n2.y; n2=vec2(n2.x*0.8-n2.y*0.6,n2.x*0.6+n2.y*0.8); float g=sat((gravW-0.5)*2.6+(m2.b-m1.b)*1.6+0.5); alb=mix(a1*0.78,a2*0.95,g); arm=mix(m1,m2,g); vec2 t=mix(n1,n2,g); dn=vec3(t.x,0,t.y)*1.1; float l=lum(alb); alb=mix(l*vec3(0.98,0.98,1.03),alb,0.22); }
  float rk=sat((rockW-0.5)*2.2+(0.5-arm.b)*0.8+0.5)*step(0.004,rockW); if(rk>0.01){ TriS t=tri2(p,n,0.,0.16*cs,lr); alb=mix(alb,t.alb*mix(1.5,2.3,mac2*0.5),rk); dn=mix(dn,t.dn*1.15,rk); arm=mix(arm,t.arm,rk); }
  alb*=mix(0.72,1.2,sat(mac2*0.55)); alb*=vec3(0.94,0.96,1.03); float rough=arm.g; float ao=mk.a*mix(1.,arm.r,0.8);
  float wetG=sat(sunDir.w); float damp=sat(wetG*0.55+mk.r*0.9)*(1.-rk*0.4); alb*=mix(1.,0.50,damp); rough=mix(rough,0.42,damp*0.8); float lvl=mk.r*(0.72+0.7*wetG)-0.40+(0.5-arm.b)*0.42*(1.-rk); float pud=smoothstep(0.0,0.10,lvl)*(1.-rk)*(nearT?1.:0.);
  if(pud>0.){ vec2 r=vec2(0); if(sunCol.w>0.01&&dist_<16.){ float e=0.03; float a=ripple(p.xz*2.6,camPos.w),b=ripple((p.xz+vec2(e,0))*2.6,camPos.w),c=ripple((p.xz+vec2(0,e))*2.6,camPos.w); r=vec2(a-b,a-c)*0.9*sunCol.w; } dn=mix(dn,vec3(r.x,0,r.y),pud); alb*=mix(1.,0.42,pud); rough=mix(rough,0.045,pud); n=normalize(mix(n,vec3(0,1,0),pud)); ao=mix(ao,1.,pud*0.6); }
  float em=0.; vec3 ec=vec3(0); if(mk.b>0.02){ float cr=textureLod(tArm,vec3(p.xz*0.16,0),0.).b; float c2=vnoise(p*1.7); float v=sat(mk.b*1.25-0.15); float crack=smoothstep(0.30,0.16,cr+0.18*c2)*v; alb=mix(alb,alb*vec3(0.55,0.42,0.42),v); if(crack>0.02){ float pu=0.7+0.3*sin(camPos.w*1.7+p.x*0.6+p.z*0.8); alb=mix(alb,vec3(1,0.30,0.07),sat(crack*2.)); em=crack*0.42*pu; } }
  vec3 w=normalize(n+dn*mix(1.,0.35,sat(dist_/160.))); alb=sat(alb); vec3 c=shade(p,w,gn,alb,rough,0.,sat(ao),0.,false); if(em>0.004)c+=alb*(exp2(em*6.2)-1.); outc(c,p,false); }
)";
static const char*VS_FULL="out vec2 uv; void main(){ vec2 q=vec2(float((gl_VertexID<<1)&2),float(gl_VertexID&2)); uv=q; gl_Position=vec4(q*2.-1.,-1.,1.); }\n";
static const char*FS_SKY=R"(
in vec2 uv; uniform sampler2D tSky;
vec3 skyCol(vec3 d){ vec2 u=vec2(atan(d.x,d.z)/(2.*PI)+0.5,acos(clamp(d.y,-1.,1.))/PI*skyP.w); u.y=min(u.y,0.997); vec3 c=(exp2(textureLod(tSky,u,0.).rgb*skyP.y)-1.)/skyP.x; float cl=sat(lum(c)/max(fogCol.w,1e-3)*0.9);
  vec3 P=normalize(vec3(-0.62,0.40,0.68)); float cr=cos(0.235); float ca=dot(d,P); if(ca>cr-0.012){ vec3 X=normalize(cross(vec3(0.25,1,0.1),P)),Y=cross(P,X); vec2 q=vec2(dot(d,X),dot(d,Y))/sin(0.235); float rr=dot(q,q); vec3 n=normalize(X*q.x+Y*q.y-P*sqrt(sat(1.-rr))); float lit=sat(dot(n,weather.w>0.5?normalize(vec3(0.7,0.35,-0.55)):sunDir.xyz)*1.15+0.12); float lat=dot(n,normalize(Y+X*0.25)); float bands=0.5+0.5*sin(lat*21.+1.6*vnoise(vec3(lat*7.,q.x*2.2,1))+0.8*vnoise(vec3(lat*26.,q.x*5.,3))); vec3 pc=mix(vec3(0.42,0.24,0.27),vec3(0.80,0.60,0.52),bands)*(0.75+0.5*vnoise(vec3(lat*55.,q.x*3.,9))); float edge=smoothstep(1.0,0.985,rr); float atm=smoothstep(1.1,0.97,rr)*smoothstep(0.6,1.0,rr); vec3 g=pc*lit*fogCol.w*1.9; float vis=(1.-smoothstep(0.7,2.2,cl))*sat(d.y*3.2+0.05); c=mix(c,c*0.55+g,edge*vis*0.82); c+=vec3(0.5,0.3,0.42)*atm*lit*fogCol.w*0.5*vis; }
  vec3 Mo=normalize(vec3(0.55,0.52,0.62)); float cm=dot(d,Mo); if(cm>0.9955){ vec3 X=normalize(cross(vec3(0,1,0),Mo)),Y=cross(Mo,X); vec2 q=vec2(dot(d,X),dot(d,Y))/0.052; float cut=q.x*0.8+q.y*0.55-0.25+0.22*(vnoise(vec3(q*4.,1))-0.5)*2.; float rr=length(q); float body=smoothstep(1.0,0.96,rr)*smoothstep(0.02,-0.02,cut); vec3 h=hash3(vec3(floor(q*5.5),2)); vec2 f=fract(q*5.5)-0.5-(h.xy-0.5)*0.5; float deb=step(0.02,cut)*smoothstep(0.26*h.z,0.2*h.z,length(f))*step(0.42,h.x)*smoothstep(1.75,0.9,rr); vec3 n=normalize(X*q.x+Y*q.y-Mo*sqrt(sat(1.-rr*rr))); float l=body>0.?sat(dot(n,normalize(vec3(0.7,0.35,-0.45)))*1.3+0.08):0.7; float cr2=0.7+0.5*vnoise(vec3(q*6.,4)); float vis=(1.-smoothstep(0.8,2.4,cl)); c=mix(c,c*0.6+vec3(0.85,0.82,0.80)*l*cr2*fogCol.w*2.4,max(body,deb)*vis*0.9); }
  float bolt=weather.x; c+=vec3(0.75,0.82,1.0)*bolt*(0.6+0.8*vnoise(d*5.))*smoothstep(-0.1,0.4,d.y); return c; }
void main(){ vec2 n=uv*2.-1.; vec3 d=normalize(camF.xyz+camR.xyz*n.x+camU.xyz*n.y); vec3 s; if(misc.z>1.5)s=mix(vec3(0.004,0.011,0.020),vec3(0.010,0.034,0.055),pow(sat(1.-abs(d.y)),5.))/max(post.x,0.1); else { s=skyCol(d); if(scanC.w>0.)s*=smoothstep(60.,140.,misc.y); vec4 f=fogOf(d,1400.); s=s*f.w+f.rgb; } oC=vec4(min(s,vec3(30))*skyP.z,1); }
)";
static const char*VS_WIRE=R"(
uniform float uZ; out vec3 wp,vc; out float va; void main(){ vec3 p=aP; if(iId.x!=0xffffffffu){ vec4 a,b,c; skin(a,b,c); p=x34(a,b,c,vec4(p,1)); } vec3 w=x34(iW0,iW1,iW2,vec4(p,1)); wp=w; vec4 q=MUL(uM,vec4(w,1)); if(uVM>0.5)q.z=0.3*q.w+0.7*VMZ; q.z*=1.0015; gl_Position=glPos(q); vc=mix(vec3(0.30,0.85,1.0),iGl.rgb,0.55); va=0.35+0.65*sat((float(aA.y)/255.-0.45)*4.); }
)";
static const char*VS_WIRET="layout(location=0) in vec3 aP; uniform vec4 uM[4]; out vec3 wp,vc; out float va; void main(){ wp=aP; gl_Position=glPos(MUL(uM,vec4(aP+vec3(0,0.015,0),1))); vc=vec3(0.18,0.55,0.75); va=0.55; }\n";
static const char*FS_WIRE=R"(
in vec3 wp,vc; in float va; uniform float uA; uniform float uVM; layout(location=0) out vec4 oC; void main(){ float d=distance(wp,scanC.xyz); float a=uA*va; vec3 c=vc; if(scanC.w>0.&&uVM<0.5){ float e=d+1.2*vnoise(wp*0.9)-misc.y; if(e<-2.5)discard; float edge=exp(-abs(e)*0.55); a*=smoothstep(-2.5,0.,e)*(0.42+2.6*edge)*smoothstep(150.,40.,d); c=mix(c,vec3(1,0.95,0.85),edge*0.7); } else if(uVM<0.5)a*=smoothstep(170.,30.,distance(wp,camPos.xyz)); oC=vec4(c*a*1.6*skyP.z,0); }
)";
static const char*VS_SHELL=R"(
out vec3 wp,vn,rp; flat out vec4 vG; flat out float vs; void main(){ vec3 n=aN.xyz*2.-1.,p=aP+n*0.035/max(length(iW0.xyz),0.01); rp=aP; vec3 m=n; if(iId.x!=0xffffffffu){ vec4 a,b,c; skin(a,b,c); p=x34(a,b,c,vec4(p,1)); m=vec3(dot(a.xyz,n),dot(b.xyz,n),dot(c.xyz,n)); } vec3 w=x34(iW0,iW1,iW2,vec4(p,1)); wp=w; vn=normalize(vec3(dot(iW0.xyz,m),dot(iW1.xyz,m),dot(iW2.xyz,m))); vG=iGl; vs=iPar.x; gl_Position=glPos(MUL(uM,vec4(w,1))); }
)";
static const char*FS_SHELL="in vec3 wp,vn,rp; flat in vec4 vG; flat in float vs; layout(location=0) out vec4 oC; void main(){ vec3 v=normalize(camPos.xyz-wp); float f=pow(1.-sat(abs(dot(v,normalize(vn)))),2.2); vec3 q=rp*9.; float w=vnoise(q+camPos.w*1.4)*0.6+vnoise(q*2.3-camPos.w*2.)*0.4; float band=smoothstep(0.06,0.0,abs(w-0.5)); oC=vec4(vG.rgb*(f*0.9+band*0.55*(0.25+vs))*vG.w*skyP.z,0); }\n";
// ---- particles, rain, decals
static const char*VS_PART=R"(
layout(location=0) in vec4 iA; layout(location=1) in vec4 iB; layout(location=2) in vec4 iC; layout(location=3) in vec4 iD; uniform sampler2D tHgt;
out vec2 uv; out vec3 wp; out float vz,gy; flat out vec4 col,par; flat out vec2 ex; flat out vec3 lit0;
void main(){ vec2 c=vec2(float(gl_VertexID&1),float(gl_VertexID>>1)); vec2 q=c*2.-1.; vec3 R=normalize(camR.xyz),U=normalize(camU.xyz),w,P=iA.xyz,V=iB.xyz; float S=iA.w; int ty=int(iD.x); ex=vec2(S,length(V));
  if(ty==1||ty==3||ty==5){ float l=length(V); vec3 d=V/max(l,1e-4); vec3 v=normalize(P-camPos.xyz); vec3 s=normalize(cross(d,v)); w=P+d*(ty==5?(c.y*l):(q.y*(l*0.5+S)))+s*q.x*S; } else { float cs=cos(iB.w),sn=sin(iB.w); vec2 r=vec2(q.x*cs-q.y*sn,q.x*sn+q.y*cs); w=P+(R*r.x+U*r.y)*S; }
  if(ty==6){ vec3 n=normalize(V); vec3 a=normalize(cross(abs(n.y)>0.9?vec3(1,0,0):vec3(0,1,0),n)),b=cross(n,a); w=P+(a*q.x+b*q.y)*S+n*0.02; }
  vec4 g=MUL(VP,vec4(w,1)); uv=c; col=iC; par=iD; wp=w; vz=g.w; gy=texelFetch(tHgt,clamp(ivec2((P.xz+128.)*2.),ivec2(0),ivec2(512)),0).r; lit0=shIrr(-camF.xyz)*0.85+weather.x*0.6; gl_Position=glPos(g); }
)";
static const char*FS_PART=R"(
in vec2 uv; in vec3 wp; in float vz,gy; flat in vec4 col,par; flat in vec2 ex; flat in vec3 lit0; uniform sampler2D tAtlas; layout(location=0) out vec4 oC;
void main(){ int ty=int(par.x); vec2 q=uv*2.-1.; float r2=dot(q,q); float soft=sat((wp.y-gy)/max(par.z*0.6,0.01)+0.15)*sat((vz-0.15)*2.5); vec4 o=vec4(0); float age=par.y;
  if(ty==0||ty==7){ int k=int(par.w); vec2 u=(vec2(k&3,(k>>2)&3)+uv*0.96+0.02)*0.25; vec4 t=textureLod(tAtlas,u,0.); float a=sat(t.r-age*0.55*t.g)*col.a*soft; if(a<0.004)discard; vec3 n=normalize(normalize(camR.xyz)*(t.b*2.-1.)+normalize(camU.xyz)*(t.a*2.-1.)-camF.xyz*0.7); vec3 lit=sunCol.rgb*(sat(dot(n,sunDir.xyz)*0.6+0.4)*0.24)+lit0*(0.8+0.3*n.y); vec3 c=col.rgb*lit; if(ty==7){ float hot=sat(1.-age*2.2); c+=vec3(1,0.36,0.09)*hot*hot*t.r*col.a*22.; } o=vec4(c*a,a); }
  else if(ty==1){ float w=sat(1.-abs(q.x)); float e=sat(1.-q.y*q.y); o=vec4(col.rgb*w*w*e*col.a*sat((vz-0.15)*8.),0); }
  else if(ty==2){ float g=pow(sat(1.-r2),2.5); o=vec4(col.rgb*g*col.a*sat((vz-0.15)*2.5),0); }
  else if(ty==3){ float asp=ex.y/max(ex.x*2.,1e-3)+1.; vec2 z=vec2(q.x,max(abs(q.y)*asp-(asp-1.),0.)); float g=length(z); float core=smoothstep(0.42,0.12,g); float ha=pow(sat(1.-g),2.2); o=vec4((mix(col.rgb,vec3(1),0.75)*core*2.6+col.rgb*ha)*col.a*sat((vz-0.15)*8.),0); }
  else if(ty==4){ int k=int(par.w); vec2 u=(vec2(k&3,(k>>2)&3)+uv*0.96+0.02)*0.25; vec4 t=textureLod(tAtlas,u,0.); float a=sat((t.r*1.35-age)*2.2)*soft; vec3 c=mix(vec3(1,0.16,0.02),vec3(1,0.72,0.32),sat(t.r*1.5-age*1.3)); o=vec4(c*col.rgb*a*col.a,a*0.35); }
  else if(ty==5){ float n=vnoise(wp*2.1+camPos.w*7.); float w=abs(q.x+(n-0.5)*par.w); float core=smoothstep(0.16,0.03,w),ha=pow(sat(1.-w),3.); o=vec4((mix(col.rgb,vec3(1),0.7)*core*3.+col.rgb*ha)*col.a,0); }
  else if(ty==6){ float r=sqrt(r2),th=par.w; float ring=smoothstep(th,0.,abs(r-0.9+th*0.5))*step(r,1.); o=vec4(col.rgb*ring*col.a,0); }
  else if(ty==8){ float r=sqrt(r2),a=atan(q.y,q.x); float sp=pow(sat(cos(a*3.+par.w*6.28)*0.5+0.5),6.)*0.8+pow(sat(cos(a*2.+par.w*17.)*0.5+0.5),9.)*0.7; float g=sat(1.-r); g=g*g*(0.55+sp*1.7); float z=sat(1.-r*2.4); o=vec4((col.rgb*g*2.+z*z*4.)*col.a,0); }
  oC=vec4(o.rgb*skyP.z,o.a); }
)";
static const char*VS_RAIN=R"(
out vec2 uv; flat out vec4 col; void main(){ vec2 c=vec2(float(gl_VertexID&1),float(gl_VertexID>>1)); float I=float(gl_InstanceID); vec3 h=hash3(vec3(I*0.731,I*0.177,I*0.913)); vec3 box=vec3(20,14,20); float sp=17.+h.x*6.; vec3 vel=vec3(weather.y*3.5,-sp,weather.y*1.6); vec3 p=h*box+vel*camPos.w; p=camPos.xyz+(fract((p-camPos.xyz)/box)-0.5)*box; vec3 d=normalize(vel); vec3 s=normalize(cross(d,p-camPos.xyz)); float dz=dot(p-camPos.xyz,camF.xyz); vec3 w=p+d*(c.y-0.5)*0.85+s*(c.x*2.-1.)*max(0.004,dz*0.0016); vec4 g=MUL(VP,vec4(w,1)); gl_Position=glPos(g); uv=c; vec3 l=shIrr(vec3(0,1,0))*1.9+sunCol.rgb*0.05+weather.x*0.8; col=vec4(l,0.62*sunCol.w*smoothstep(0.5,2.,g.w)*smoothstep(11.,7.,g.w)); }
)";
static const char*FS_RAIN="in vec2 uv; flat in vec4 col; layout(location=0) out vec4 oC; void main(){ float a=(1.-abs(uv.x*2.-1.))*sin(uv.y*3.14)*col.a; oC=vec4(col.rgb*a*skyP.z,a*0.4); }\n";
static const char*VS_DECAL=R"(
layout(location=0) in vec4 iA; layout(location=1) in vec4 iB; layout(location=2) in vec4 iC; layout(location=3) in vec4 iD; uniform sampler2D tHgt; uniform int uN; out vec2 q; flat out vec2 k;
void main(){ int cell=gl_VertexID/6,v=gl_VertexID%6; ivec2 c=ivec2(cell%uN,cell/uN)+ivec2(v==1||v==2||v==4?1:0,v==2||v==4||v==5?1:0); q=vec2(c)/float(uN)*2.-1.; vec3 n=normalize(iB.xyz); vec3 a=normalize(cross(abs(n.y)>0.9?vec3(1,0,0):vec3(0,1,0),n)),b=cross(n,a); vec3 p=iA.xyz+(a*q.x+b*q.y)*iA.w+n*0.008; if(uN>1&&n.y>0.6){ vec2 g=clamp((p.xz+128.)*2.,0.,511.9); ivec2 i=ivec2(g); vec2 f=fract(g); float h=mix(mix(texelFetch(tHgt,i,0).r,texelFetch(tHgt,i+ivec2(1,0),0).r,f.x),mix(texelFetch(tHgt,i+ivec2(0,1),0).r,texelFetch(tHgt,i+ivec2(1),0).r,f.x),f.y); if(abs(h-iA.y)<0.7)p.y=h+0.02; }
  float cs=cos(iB.w),sn=sin(iB.w); q=vec2(q.x*cs-q.y*sn,q.x*sn+q.y*cs); k=vec2(iB.w,iC.a); p=camPos.xyz+(p-camPos.xyz)*0.992; gl_Position=glPos(MUL(VP,vec4(p,1))); }
)";
static const char*FS_DECAL="in vec2 q; flat in vec2 k; uniform int uN; layout(location=0) out vec4 oC; void main(){ float r=length(q); if(r>1.)discard; float an=atan(q.y,q.x); float N=vnoise(vec3(q*3.1,k.x*9.)); float al,m=0.10; if(uN==1){ al=smoothstep(0.30,0.20,r)+0.55*smoothstep(0.95,0.25,r+N*0.35); if(r>0.2&&r<0.33)m=0.4+0.6*N; } else al=smoothstep(1.0,0.25,r+0.38*N+0.10*sin(an*9.+N*7.))*0.90; oC=vec4(vec3(1.-sat(al)*k.y*(1.-m)),1); }\n";
// ---- post
static const char*FS_DOWN0="in vec2 uv; uniform sampler2D tA; uniform vec4 bl; layout(location=0) out vec4 oC; void main(){ vec2 t=bl.xy; vec3 a=textureLod(tA,uv+t*vec2(-1,-1),0.).rgb,b=textureLod(tA,uv+t*vec2(1,-1),0.).rgb,c=textureLod(tA,uv+t*vec2(-1,1),0.).rgb,d=textureLod(tA,uv+t,0.).rgb; float k=1./skyP.z; a*=k;b*=k;c*=k;d*=k; float wa=1./(1.+lum(a)),wb=1./(1.+lum(b)),wc=1./(1.+lum(c)),wd=1./(1.+lum(d)); vec3 s=(a*wa+b*wb+c*wc+d*wd)/(wa+wb+wc+wd); oC=vec4(min(s,vec3(40))*skyP.z,1); }\n";
static const char*FS_DOWN="in vec2 uv; uniform sampler2D tA; uniform vec4 bl; layout(location=0) out vec4 oC; void main(){ vec2 t=bl.xy; vec3 s=textureLod(tA,uv,0.).rgb*4.; s+=textureLod(tA,uv+t*vec2(-1,-1),0.).rgb+textureLod(tA,uv+t*vec2(1,-1),0.).rgb+textureLod(tA,uv+t*vec2(-1,1),0.).rgb+textureLod(tA,uv+t,0.).rgb; oC=vec4(s/8.,1); }\n";
static const char*FS_UP="in vec2 uv; uniform sampler2D tA; uniform vec4 bl; layout(location=0) out vec4 oC; void main(){ vec2 t=bl.xy; vec3 s=textureLod(tA,uv+t*vec2(-1,0),0.).rgb+textureLod(tA,uv+t*vec2(1,0),0.).rgb+textureLod(tA,uv+t*vec2(0,-1),0.).rgb+textureLod(tA,uv+t*vec2(0,1),0.).rgb; s*=2.; s+=textureLod(tA,uv+t*vec2(-.7,-.7),0.).rgb+textureLod(tA,uv+t*vec2(.7,-.7),0.).rgb+textureLod(tA,uv+t*vec2(-.7,.7),0.).rgb+textureLod(tA,uv+t*.7,0.).rgb; oC=vec4(s/12.*bl.z,1); }\n";
static const char*FS_FINAL=R"(
in vec2 uv; uniform sampler2D tA,tB; uniform sampler3D tLut; uniform vec4 bl; uniform vec4 rays; layout(location=0) out vec4 oC;
vec3 enc(vec3 c){ return mix(c*12.92,1.055*pow(max(c,vec3(1e-5)),vec3(1./2.4))-0.055,step(vec3(0.0031308),c)); }
void main(){ vec2 q=uv-0.5,t=bl.zw; float asp=outRes.x*outRes.w,r2=dot(q,q); vec3 c=textureLod(tA,uv,0.).rgb; float hurt=post.y; float ca=(0.006*hurt+0.0035*post2.y+0.003*post.w)*r2*4.; if(ca>0.0012){ c.r=textureLod(tA,uv+q*ca,0.).r; c.b=textureLod(tA,uv-q*ca,0.).b; }
  float n=(textureLod(tA,uv+vec2(t.x,0),0.).g+textureLod(tA,uv-vec2(t.x,0),0.).g+textureLod(tA,uv+vec2(0,t.y),0.).g+textureLod(tA,uv-vec2(0,t.y),0.).g)*0.25; c*=clamp(1.+bl.x*(c.g-n)/max(c.g+0.04*skyP.z,max(n,1e-4)),0.6,1.5); vec3 bm=textureLod(tB,uv,0.).rgb; c+=bm*grade.w; c/=skyP.z;
  float sc=post2.x; if(sc>0.01){ vec2 s=vec2(q.x*asp,q.y); float r=length(s); c*=mix(1.,smoothstep(0.455,0.44,r),sc); c+=sc*bm*0.05*smoothstep(0.46,0.40,r); }
  c*=post.x*(1.-r2*0.85); c=textureLod(tLut,(log2(max(c,vec3(0))+0.0009765625)+10.)*(31.0/(16.*32.))+0.5/32.,0.).rgb; c*=c;
  if(hurt+post.z+post2.y>0.002){ float l=lum(c); c=mix(c,vec3(l),0.55*hurt); c=mix(c,vec3(0.42,0.015,0.01)*(0.35+l),sat(r2*3.2-0.12)*hurt); float sh_=post.z; if(sh_>0.){ vec2 g=uv*vec2(asp,1)*17.; vec2 s2=vec2(1,1.732); vec2 a=mod(g,s2)-s2*0.5,b=mod(g+s2*0.5,s2)-s2*0.5; vec2 hq=abs(dot(a,a)<dot(b,b)?a:b); float hx=max(hq.x,dot(hq,vec2(0.5,0.866))); c+=vec3(0.35,0.8,1.0)*(0.10+0.55*smoothstep(0.42,0.49,hx))*sat(r2*3.6-0.85)*sh_; } c=mix(c,vec3(1),sat(post2.y)*0.85); }
  float gr=ign(gl_FragCoord.xy+37.*fract(misc.x*0.618))-0.5; oC=vec4(enc(sat(c+gr*0.020*(c+0.03))),1); }
)";
static const char*VS_UI="layout(location=0) in vec4 aR; layout(location=1) in vec4 aU; layout(location=2) in vec4 aC; layout(location=3) in vec4 aD; layout(location=4) in vec4 aE; out vec2 q,px; flat out vec4 vU,vC,vD,vE; flat out vec2 sz; void main(){ vec2 c=vec2(float(gl_VertexID&1),float(gl_VertexID>>1)); vec2 p=aR.xy+c*aR.zw; q=c; px=c*aR.zw; sz=aR.zw; vU=aU; vC=aC; vD=aD; vE=aE; gl_Position=vec4(p*outRes.zw*vec2(2,-2)+vec2(-1,1),0,1); }\n";
static const char*FS_UI=R"(
in vec2 q,px; flat in vec4 vU,vC,vD,vE; flat in vec2 sz; uniform sampler2D tFont; layout(location=0) out vec4 oC;
float sdRR(vec2 p,vec2 h,float r){ vec2 d=abs(p)-h+r; return length(max(d,vec2(0)))+min(max(d.x,d.y),0.)-r; }
void main(){ float ty=vE.x; if(ty>8.5){ vec2 e=min(q,1.-q); vec2 k=smoothstep(vec2(0),vE.yz,e); oC=vec4(vC.rgb,vC.a*k.x*k.y); return; } vec4 c=mix(vC,vD,q.y); float a=1.; vec2 h=sz*0.5,p=px-h;
  if(ty<0.5){ a=textureLod(tFont,mix(vU.xy,vU.zw,q),0.).r; } else if(ty<1.5){ a=sat(0.5-sdRR(p,h,vE.y)); } else if(ty<2.5){ float d=sdRR(p,h-0.5,vE.y); a=sat(vE.z*0.5+0.5-abs(d+vE.z*0.5)); }
  else if(ty<3.5){ float r=length(p),R=h.x-1.; float d=abs(r-R+vE.y*0.5)-vE.y*0.5; float an=atan(p.x,-p.y)/6.2831853; an=an<0.?an+1.:an; float s=vE.z,e=vE.w; bool in_=s<=e?(an>=s&&an<=e):(an>=s||an<=e); a=in_?sat(0.5-d):0.; }
  else if(ty<4.5){ float sk=vE.z; float x=px.x-(1.-q.y)*sk; float w=sz.x-abs(sk); float e=min(x,w-x); a=sat(e+0.5)*sat(min(px.y,sz.y-px.y)+0.5); float f=x/w; c=f<=vE.y?vC:vD; if(vE.w>0.){ float s=fract(f*vE.w); a*=smoothstep(0.,0.03*vE.w/max(w,1.)*40.,min(s,1.-s)); } }
  else if(ty<5.5){ vec2 u=vU.xy,v=vU.zw; vec2 pa=px-u,ba=v-u; float t=sat(dot(pa,ba)/max(dot(ba,ba),1e-4)); a=sat(vE.y*0.5+0.5-length(pa-ba*t)); } else if(ty<6.5){ float r=length(p)/h.x; a=pow(sat(1.-r),vE.y); } else { float k=abs(p.x)/h.x+abs(p.y)/h.y; float w=2./h.x; a=sat((1.-k)/w*1.4)*(vE.y>0.?sat((k-1.+vE.y/h.x*1.6)/w*1.4+1.):1.); }
  oC=vec4(c.rgb,c.a*a); }
)";
