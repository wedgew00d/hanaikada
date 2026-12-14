// Water and moving train samples. Output rows are index, P, N, U, radii, color, alpha.
#include "shared.h"
struct G {V p,u,v,n,c;float rad,a;int m;};
#include "water.h"
#include "rail.h"
int main(int argc,char**argv){
 if(argc<2)return 2;
 const int f=atoi(argv[1]);
 bool onlyWater=argc==3&&string(argv[2])=="--water-only";
 const V eye(sin(.22)*cos(.52),sin(.52),cos(.22)*cos(.52));
 FILE *input=fopen("river.bin","rb");
 if(!input)return 1;
 Pose pose=trainPose((f%720)/60.f);
 Packed g;int counts[16]={},id=0;
 while(fread(&g,sizeof g,1,input)){
  int i=id++,part=g.mat>>4;g.mat&=15;
  G s={V(g.x,g.y,g.z)/2048,O,O,Y,V(g.r,g.g,g.b),0,g.a/255.f,g.mat};
  if(g.mat==4||g.mat==8||g.mat>=10){
   Sample item(i,counts[g.mat]++,g.mat);
   sampleWater(s,item,(f%720)/720.f,eye,1);
  }else{
   if(onlyWater||(!part&&!(s.p.y>2.49&&s.p.y<3.15&&abs(s.p.z+.45)<1.15&&g.mat<=2)))continue;
   V n=unoct(g.nx/127.5f-1,g.ny/127.5f-1),t=basis(n);
   float th=g.theta*TAU/255-PI;V u=t*cos(th)+cross(n,t)*sin(th);
   float a=exp2f(g.sx/22.f-10),b=exp2f(g.sy/22.f-10);
   s.n=n;s.u=u*a;s.v=cross(n,u)*b;s.rad=min(a,b)*thickness(g.mat);
   applyRail(s,part,pose);
  }
  V axis=unit(s.u);
  float row[]={float(i),s.p.x,s.p.y,s.p.z,s.n.x,s.n.y,s.n.z,
   axis.x,axis.y,axis.z,norm(s.u),norm(s.v),s.rad,s.c.x,s.c.y,s.c.z,s.a};
  fwrite(row,sizeof(row),1,stdout);
 }
 fclose(input);
}
