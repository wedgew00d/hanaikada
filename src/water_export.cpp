// Evaluate the water pose only. Output rows are index, P, N, U, radii, color, alpha.
#include "shared.h"
struct G {V p,u,v,n,c;float rad,a;int m;};
#include "water.h"
int main(int argc,char**argv){
 if(argc!=2)return 2;
 const int f=atoi(argv[1]);
 const V eye(sin(.22)*cos(.52),sin(.52),cos(.22)*cos(.52));
 FILE *input=fopen("river.bin","rb");
 if(!input)return 1;
 Packed g;int counts[16]={},id=0;
 while(fread(&g,sizeof g,1,input)){
  int i=id++;
  if(g.mat!=4&&g.mat!=8&&g.mat<10)continue;
  G s={V(g.x,g.y,g.z)/2048,O,O,Y,V(g.r,g.g,g.b),0,g.a/255.f,g.mat};
  Sample item(i,counts[g.mat]++,g.mat);
  sampleWater(s,item,(f%720)/720.f,eye,1);
  V axis=unit(s.u);
  float row[]={float(i),s.p.x,s.p.y,s.p.z,s.n.x,s.n.y,s.n.z,
   axis.x,axis.y,axis.z,norm(s.u),norm(s.v),s.rad,s.c.x,s.c.y,s.c.z,s.a};
  fwrite(row,sizeof(row),1,stdout);
 }
 fclose(input);
}
