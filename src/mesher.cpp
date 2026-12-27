// Turns SDF layers into skinned, AO/curvature-baked meshes (projected surface nets).
#include "sdf.h"
thread_local float gVox=0;
static V3 grad(const Sdf&f,V3 p,float e){ int b; const V3 k1(1,-1,-1),k2(-1,-1,1),k3(-1,1,-1),k4(1,1,1); return k1*f(p+k1*e,b)+k2*f(p+k2*e,b)+k3*f(p+k3*e,b)+k4*f(p+k4*e,b); }
static void meshLayer(const Model&m,const Layer&L,float vox,LodMesh&out){
 V3 ext=L.hi-L.lo; int nx=(int)ceilf(ext.x/vox)+2,ny=(int)ceilf(ext.y/vox)+2,nz=(int)ceilf(ext.z/vox)+2; V3 o=L.lo-V3(vox*0.61f);
 const int B=8; int bx=(nx+B-1)/B,by=(ny+B-1)/B; std::vector<u8> act(bx*by); std::vector<float> s0((nx+1)*(ny+1)),s1=s0; std::vector<int> v0(nx*ny,-1),v1(nx*ny,-1);
 auto P=[&](float i,float j,float k){return o+V3(i,j,k)*vox;}; const float NANF=1e30f; std::fill(s0.begin(),s0.end(),NANF); int kb=-1;
 auto val=[&](std::vector<float>&s,int i,int j,int k)->float{ float&r=s[j*(nx+1)+i]; if(r==NANF){int b;r=L.f(P((float)i,(float)j,(float)k),b); if(r==0)r=1e-7f;} return r; };
 float skip=(B*0.5f*1.7321f+1)*vox*1.3f; size_t base=out.v.size(); std::vector<u8> hid;
 for(int k=0;k<nz;k++){
  if(k/B!=kb){ kb=k/B; for(int j=0;j<by;j++)for(int i=0;i<bx;i++){int b;act[j*bx+i]=fabsf(L.f(P(i*B+B*0.5f,j*B+B*0.5f,kb*B+B*0.5f),b))<skip;} }
  std::fill(s1.begin(),s1.end(),NANF); std::fill(v1.begin(),v1.end(),-1);
  for(int j=0;j<ny;j++)for(int i=0;i<nx;i++){ if(!act[(j/B)*bx+i/B]){i=(i/B+1)*B-1;continue;}
   float c[8]={val(s0,i,j,k),val(s0,i+1,j,k),val(s0,i,j+1,k),val(s0,i+1,j+1,k),val(s1,i,j,k+1),val(s1,i+1,j,k+1),val(s1,i,j+1,k+1),val(s1,i+1,j+1,k+1)};
   int mask=0; for(int q=0;q<8;q++)if(c[q]<0)mask|=1<<q; if(mask==0||mask==255)continue;
   V3 a(0,0,0); int n=0; static const int E[12][2]={{0,1},{2,3},{4,5},{6,7},{0,2},{1,3},{4,6},{5,7},{0,4},{1,5},{2,6},{3,7}};
   for(auto&e:E){ if(((mask>>e[0])^(mask>>e[1]))&1){ float t=c[e[0]]/(c[e[0]]-c[e[1]]); V3 pa((float)(e[0]&1),(float)((e[0]>>1)&1),(float)(e[0]>>2)),pb((float)(e[1]&1),(float)((e[1]>>1)&1),(float)(e[1]>>2)); a+=lerp(pa,pb,t); n++; } }
   a=a/(float)n; V3 p=P(i+a.x,j+a.y,k+a.z),p0=p; int bn=0;
   for(int it=0;it<2;it++){ float d=L.f(p,bn); V3 g=grad(L.f,p,vox*0.25f); float gl=length(g); if(gl<1e-8f)break; p-=g*(clampf(d,-vox*0.5f,vox*0.5f)/gl); }
   V3 dv=p-p0; float dl=length(dv); if(dl>vox*0.9f)p=p0+dv*(vox*0.9f/dl);
   V3 nn=normalize(grad(L.f,p,vox*0.45f)); L.f(p,bn);
   Vtx v={}; v.p=p; v.n=packN(nn); v.mat=(u8)L.mat; v.part=(u8)L.part;
   if(m.bones.empty()||L.bone!=-1){ v.bi[0]=(u8)(L.bone>=0?L.bone:L.bone==-2?bn:0); v.bw[0]=255; }
   else { float bw[4]={0,0,0,0}; int bi[4]={0,0,0,0}; for(size_t b=0;b<m.bones.size();b++){ float d=sSeg(p,m.bones[b].head,m.bones[b].tail); float w=1.f/powf(d+0.012f,5.f); for(int q=0;q<4;q++)if(w>bw[q]){for(int z=3;z>q;z--){bw[z]=bw[z-1];bi[z]=bi[z-1];}bw[q]=w;bi[q]=(int)b;break;} }
    float s=bw[0]+bw[1]+bw[2]+bw[3]; int left=255; for(int q=3;q>0;q--){int w=(int)(bw[q]/s*255+0.5f);v.bw[q]=(u8)w;v.bi[q]=(u8)bi[q];left-=w;} v.bw[0]=(u8)left; v.bi[0]=(u8)bi[0]; }
   // ambient occlusion and curvature
   gNoise=false; float occ=1e9f; for(auto&q:m.layers)if(q.part==0&&&q!=&L){int b;occ=std::min(occ,q.f(p,b));} u8 h=occ<-std::max(vox*1.2f,m.bones.empty()?0.f:0.012f);
   auto all=[&](V3 x){float d=1e9f;int b;for(auto&q:m.layers)if(q.part==0||&q==&L)d=std::min(d,q.f(x,b));return d;};
   if(!h){ float R=m.aoR,o1=0,w=0; const float hs[4]={0.12f,0.3f,0.6f,1.0f}; for(int q=0;q<4;q++){float hh=hs[q]*R,ww=1.f/(1+q*0.6f);o1+=ww*sat((hh-all(p+nn*hh))/hh);w+=ww;}
    M3 T=basisZY(nn,fabsf(nn.y)>0.9f?V3(1,0,0):V3(0,1,0)); for(int q=0;q<5;q++){float an=q*TAU/5+0.3f;V3 dd=normalize(T*V3(cosf(an),sinf(an),0.75f));float hh=R*0.55f;o1+=0.45f*sat((hh*0.6f-all(p+dd*hh))/(hh*0.6f));w+=0.45f;}
    v.ao=(u8)(sat(1-1.25f*o1/w)*255);
    float r=m.curvR,cu=0; for(int q=0;q<3;q++){V3 e(0,0,0);e[q]=r;int b;cu+=L.f(p+e,b)+L.f(p-e,b);} cu=cu/(6*r); v.curv=(u8)(sat(cu*1.6f+0.5f)*255); } gNoise=true;
   v1[j*nx+i]=(int)(out.v.size()-base); out.v.push_back(v); hid.push_back(h);
   auto quad=[&](int A,int Bq,int C,int D){ if(A<0||Bq<0||C<0||D<0)return; if(hid[A]&&hid[Bq]&&hid[C]&&hid[D])return; V3 pa=out.v[base+A].p,pb=out.v[base+Bq].p,pc=out.v[base+C].p,pd=out.v[base+D].p; V3 n=cross(pc-pa,pd-pb)*-1.f;
     u32 nn=out.v[base+A].n,n2=out.v[base+C].n; auto un=[](u32 n){return V3((n&1023)/511.5f-1,((n>>10)&1023)/511.5f-1,((n>>20)&1023)/511.5f-1);}; V3 an=un(nn)+un(n2); if(dot(cross(pb-pa,pc-pa),an)+dot(cross(pc-pa,pd-pa),an)<0)std::swap(Bq,D),std::swap(pb,pd); (void)n;
     u32 q[4]={u32(base+A),u32(base+Bq),u32(base+C),u32(base+D)}; if(length2(pa-pc)<=length2(pb-pd)){u32 t[6]={q[0],q[1],q[2],q[0],q[2],q[3]};out.idx.insert(out.idx.end(),t,t+6);} else {u32 t[6]={q[0],q[1],q[3],q[1],q[2],q[3]};out.idx.insert(out.idx.end(),t,t+6);}
     for(int e=0;e<4;e++){u32 x=q[e],y=q[(e+1)&3];if(x<y){out.lines.push_back(x);out.lines.push_back(y);}} };
   int me=v1[j*nx+i]; bool s=mask&1;
   if(s!=(bool)(mask>>1&1)&&j>0)quad(me,v1[(j-1)*nx+i],v0[(j-1)*nx+i],v0[j*nx+i]);
   if(s!=(bool)(mask>>2&1)&&i>0)quad(me,v0[j*nx+i],v0[j*nx+i-1],v1[j*nx+i-1]);
   if(s!=(bool)(mask>>4&1)&&i>0&&j>0)quad(me,v1[j*nx+i-1],v1[(j-1)*nx+i-1],v1[(j-1)*nx+i]);
  }
  std::swap(s0,s1); std::swap(v0,v1);
 }
}
void simplifyMesh(LodMesh&M,float vox,float err,float cosN,int attr,float maxEdge);
void bakeModel(const Model&m,MeshAsset&out){
 out.bones=m.bones; out.sockets=m.sockets; out.lod.assign(m.lods.size(),{}); out.lo=V3(1e9f); out.hi=V3(-1e9f);
 int NL=(int)m.layers.size(),ND=(int)m.lods.size(); std::vector<LodMesh> tmp(NL*ND);
 parallelFor(NL*ND,[&](int q){ int l=q%NL,d=q/NL; float v=m.layers[l].vox*m.lods[d]; gVox=v; meshLayer(m,m.layers[l],v,tmp[q]); simplifyMesh(tmp[q],v,m.simp*(d?1.6f:1.f),d?0.90f:0.955f,d?26:14,v*48); });
 for(int d=0;d<ND;d++){ LodMesh&o=out.lod[d]; int maxPart=0; for(auto&l:m.layers)maxPart=std::max(maxPart,l.part);
  for(int part=0;part<=maxPart;part++){ SubMesh s={(u32)part,(u32)o.idx.size(),0,(u32)o.lines.size(),0};
   for(int l=0;l<NL;l++)if(m.layers[l].part==part){ LodMesh&t=tmp[d*NL+l]; std::vector<int> map(t.v.size(),-1); auto R=[&](u32 i){ if(map[i]<0){map[i]=(int)o.v.size();o.v.push_back(t.v[i]);out.lo=vmin(out.lo,t.v[i].p);out.hi=vmax(out.hi,t.v[i].p);} return (u32)map[i]; };
    for(u32 i:t.idx)o.idx.push_back(R(i)); for(u32 i:t.lines)o.lines.push_back(R(i)); }
   s.count=(u32)o.idx.size()-s.first; s.lineCount=(u32)o.lines.size()-s.lineFirst; if(s.count)o.subs.push_back(s); } }
}
