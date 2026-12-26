// The Halcyon Relay: one layout shared by the terrain baker, the renderer and the collision world.
#pragma once
#include "core.h"
struct Place { const char*mesh; float x,z,yaw,scale,dy; int tint; };          // dy = extra height above terrain
struct Flat { float x,z,r,soft,h; };
inline const std::vector<Flat>& flats(){ static std::vector<Flat> f={{0,0,17.5f,9,0.f},{-34,-13,8.5f,7,0.4f},{31,25,8.5f,7,0.9f},{29,-27,13,8,-0.2f},{-50,36,12,14,1.0f},{2,-46,12,9,0.3f},{8,48,10,10,1.6f}}; return f; }
inline std::vector<Place> levelPlaces(){ std::vector<Place> P; auto a=[&](const char*m,float x,float z,float deg=0,float s=1,float dy=0,int t=0){P.push_back({m,x,z,deg*PI/180,s,dy,t});};
 a("platform",0,0); a("tower",0,0,0,1,1.5f,1); a("ramp",0,12,0);a("ramp",0,-12,180);a("ramp",12,0,90);a("ramp",-12,0,-90);
 a("fabricator",-5.6f,5.6f,135,1,1.5f,2); a("fabricator",-35.6f,-13,90,1,0.03f,2); a("fabricator",31.4f,27.0f,205,1,0.03f,2);
 a("bunker",-34,-13,0); a("bunker",31,25,205);
 a("container",24,-22,12,1,0,3);a("container",27.6f,-23.4f,14,1,0,4);a("container",25.9f,-22.8f,28,1,2.66f,5);a("container",35,-30,78,1,0,4);a("container",33.5f,-19.5f,-35,1,0,3);a("container",22,-34,95,1,0,5);a("container",30.5f,-36.5f,100,1,0,3);
 a("wall",-7,-45,3);a("wall",-0.6f,-45.6f,-2);a("wall",11,-46.5f,8);a("wall",17,-45.2f,14); a("wall",-52,-20,82);a("wall",-51.2f,-13.6f,88);a("wall",50,8,84);a("wall",49.4f,14.4f,94);
 const float B[][3]={{6.4f,7.2f,38},{-6.8f,-6.9f,40},{7.1f,-6.6f,-42},{-16,-20,12},{-11.5f,-21,-6},{17,17,-40},{19.5f,13,-70},{-20,14,30},{-17,17.5f,55},{4,26,4},{-1,27.5f,-12},{16,-13,60},{38,6,85},{37.5f,1.5f,96},{-41,4,70},{-26,30,-28},{-4,-33,10},{8,-31,-8},{44,-8,20},{-30,-32,-35},{12,40,16},{20,37,30}}; for(auto&b:B)a("barrier",b[0],b[1],b[2]);
 const float C[][4]={{-29,-8,20,1},{-28.2f,-9.6f,50,0.8f},{25.5f,20,33,1},{27,18.7f,8,0.85f},{19.6f,-25,15,1},{20.4f,-26.4f,40,0.8f},{5.9f,-5.2f,24,0.9f},{-14.6f,8,64,1},{13.5f,-8.6f,12,1},{38.6f,-24,70,1},{38.2f,-25.5f,20,0.85f},{-40,-20,10,1},{3,-42,33,1},{-24.5f,24,12,1},{41,17,49,1}}; for(auto&c:C)a("crate",c[0],c[1],c[2],c[3],c[0]==5.9f?1.5f:0.f,2+((int)(c[2]))%2);
 a("generator",-42.5f,-10,90,1,0,1);a("generator",38.5f,31,25,1,0,1);a("generator",18.4f,-19,100,1,0,1);a("generator",-9.6f,-15.8f,0,1,0,1);
 a("pipes",-24.4f,-17.8f,8);a("pipes",-18.5f,-18.4f,3);a("pipes",21,31.4f,-25);a("pipes",10.4f,-38.6f,-8);
 const float Lm[][3]={{8.0f,8.0f,45},{-8.0f,-8.0f,225},{8.0f,-8.0f,135},{-26,-16,90},{-20,3,10},{22,20,200},{16.5f,-22,120},{30,-15,180},{4,-41,0},{-46,-6,90},{42,22,-90}}; for(auto&l:Lm)a("lamp",l[0],l[1],l[2],1,fabsf(l[0])==8.0f?1.5f:0.f);
 a("wreck",-51,37,128,1,-0.9f,1);
 const float S[][4]={{-14,62,20,1.15f},{4,66,140,1.4f},{22,61,250,1.0f},{58,40,80,1.1f},{62,-2,10,1.25f},{-64,6,200,1.1f},{44,-52,300,1.05f},{-38,-56,120,1.2f}}; for(auto&s:S)a("spire",s[0],s[1],s[2],s[3],-0.6f);
 const float T[][4]={{-7,54,0,1},{11,55,60,1.2f},{17,52,200,0.9f},{-22,57,300,1.1f},{53,33,30,1},{55,3,99,1.1f},{-57,-2,10,0.9f},{38,-49,44,1},{-33,-51,0,1.1f},{52,-14,120,0.8f}}; for(auto&s:T)a("spire2",s[0],s[1],s[2],s[3],-0.3f);
 Rng r(4242); static const char*RK[]={"rock0","rock1","rock2","rock3"}; auto freeSpot=[&](float x,float z,float rad){ for(auto&p:P){ float pr=!strcmp(p.mesh,"platform")?19.f:!strcmp(p.mesh,"bunker")?8.5f:!strcmp(p.mesh,"wreck")?13.f:!strcmp(p.mesh,"container")?4.f:2.2f; if(sq(p.x-x)+sq(p.z-z)<sq(pr+rad))return false; } return true; };
 for(int i=0;i<46;i++){ float an=r.r(0,TAU),d=r.r(22,62); float x=cosf(an)*d,z=sinf(an)*d; int k=r.chance(0.45f)?0:r.chance(0.4f)?1:2; float s=r.r(0.65f,1.25f); if(freeSpot(x,z,2.4f*s))a(RK[k],x,z,r.r(0,360),s,-0.45f*s); }
 for(int i=0;i<54;i++){ float an=i*TAU/54+r.r(-0.05f,0.05f),d=r.r(70,84); a(RK[r.chance(0.5f)?2:1],cosf(an)*d,sinf(an)*d,r.r(0,360),r.r(1.5f,3.2f),-1.2f); }
 for(int i=0;i<150;i++){ float an=r.r(0,TAU),d=r.r(16,66); float x=cosf(an)*d,z=sinf(an)*d; if(freeSpot(x,z,0.4f))a("rock3",x,z,r.r(0,360),r.r(0.25f,0.8f),-0.12f); }
 return P; }
constexpr int TN=513; constexpr float TS=0.5f, THALF=128.f;                 // near terrain grid
constexpr int FN=257; constexpr float FS=9.375f, FHALF=1200.f;              // far terrain grid
