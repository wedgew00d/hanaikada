#pragma once
#include "shared.h"
float fr(float z){return z-floorf(z);}
float fl(float z){return floorf(z);}
float cl(float z){return sat(z);}
float ab(float z){return fabsf(z);}
float bell(float z){return 1.f/(1.f+z*(1.f+.51f*z));}
float seed(unsigned i,unsigned k){
 unsigned h=(i+1)*2654435769u+1013904223u*k;
 h=(h^(h>>16))*2246822519u;
 h=(h^(h>>13))*3266489917u;
 return ((h^(h>>16))>>8)*(1.f/16777216.f);
}
struct Sample{
 int idx,j;
 float r1,r2,r3,grp,grp2,phase0;
 Sample(int idx,int j,int m):idx(idx),j(j){
  unsigned g=j/(m==8?32:m==11?8:m==12?60:1);
  r1=seed(j,1);r2=seed(j,2);r3=seed(j,3);
  grp=seed(g,4);grp2=seed(g,5);phase0=seed(g,6);
 }
};
vector<Sample> waterIDs;
bool waterOn=true,locked=false;
void sampleWater(G& g,const Sample& particle,float t,V eye,int enabled){
 int mat=g.m,j=particle.j;
 float rx=g.p.x,x=rx,y=g.p.y,z=g.p.z,op=g.a,cr=g.c.x,cg=g.c.y,cb0=g.c.z,ex=eye.x,ez=eye.z;
 float r1=particle.r1,r2=particle.r2,r3=particle.r3,grp=particle.grp,grp2=particle.grp2,phase0=particle.phase0;
 #include "water.inc"
 g.p=V(x,y,z);g.c=V(ca,cb,cc);g.a=a;
 if(u>0){
  g.n=unit(V(gx,1,gz));
  V dir=unit(V(cos(theta),-gx*cos(theta)-gz*sin(theta),sin(theta)));
  g.u=dir*u;g.v=cross(g.n,dir)*v;g.rad=min(u,v)*(mat==4?.32:mat==10?.55:.71);
 }
}
