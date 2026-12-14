#include "shared.h"
#include <omp.h>
struct G {V p,u,v,n,c;float rad,a;int m,part;};
#include "water.h"
#include "rail.h"
vector<int> railIDs;bool trainOn=true;
vector<G> data3;
int res=1080;
float yaw=.604,el=.387,span=14.56;
V target(0,3.401,0);
float table[1025];
void load(){
 FILE *f=fopen("river.bin","rb");Packed k;int counts[16]={};
 while(fread(&k,sizeof k,1,f)){
  V n=unoct(k.nx/127.5f-1,k.ny/127.5f-1),t=basis(n);
  float th=k.theta*TAU/255-PI;V u=t*cos(th)+cross(n,t)*sin(th);
  float a=exp2f(k.sx/22.f-10),b=exp2f(k.sy/22.f-10);
  int part=k.mat>>4;k.mat&=15;
  if(part||(k.mat<=2&&k.y>2.49*2048&&k.y<3.15*2048&&abs(k.z+.45*2048)<1.15*2048))railIDs.push_back(data3.size());
  if(k.mat==4||k.mat==8||k.mat>=10)waterIDs.emplace_back(data3.size(),counts[k.mat]++,k.mat);
  data3.push_back({V(k.x,k.y,k.z)/2048,u*a,cross(n,u)*b,n,V(k.r,k.g,k.b),min(a,b)*thickness(k.mat),k.a/255.f,k.mat,part});
 }
 fclose(f);for(int i=0;i<=1024;i++)table[i]=exp(-.5*i/128.);
}
V background(float x,float y){
 float f=.78*expf(-sq((x+.217)*1.99)-sq((y+.193)*2.41))+.26*expf(-sq(x*1.82)-sq(y*1.73));
 float shadow=expf(-sq(x*3.44)-sq((y-.293)*10.46));
 return (V(4,10,18)+V(25,48,49)*f+V(8,13,13)*expf(-sq((y-.265)*6.01)-sq(x*2.31)))*(1-shadow*.879);
}
V filter(V color,V bright,float vign){
 V c=color+bright*.291;
 auto channel=[](float x){
  x=x*1.109-7; if(x>181)x=181+74*(1-expf((181-x)/74));return x;
 };
 return V(channel(c.x),channel(c.y),channel(c.z))*vign+V(2,4,6);
}
vector<u8> frame(int id){
 float phase=(id%720)*TAU/720;
 float a=yaw+.22*sin(phase),b=el-.072*sin(phase-.351),w=span*(1+.032*sin(phase+.57));
 if(locked){a=yaw;b=el;w=span;}
 V eye(sin(a)*cos(b),sin(b),cos(a)*cos(b)),right(cos(a),0,-sin(a)),down=cross(right,eye);
 float D=32,f=res*D/w,h=res*.5;
 vector<V> img(res*res);
 for(int j=0;j<res;j++)for(int i=0;i<res;i++)img[i+j*res]=background((i+.5-h)/res,(j+.5-h)/res);
 const int bins=32768;int sum[bins]={}; int n=data3.size();
 vector<int> idx(n);vector<uint16_t> key(n);
 vector<G> river(waterIDs.size()+railIDs.size());vector<int> mapWater(n,-1);
 for(int j=0;j<int(waterIDs.size());j++){
  const Sample& s=waterIDs[j];river[j]=data3[s.idx];
  sampleWater(river[j],s,(id%720)/720.f,eye,waterOn?1:0);mapWater[s.idx]=j;
 }
 Pose pose=trainPose((id%720)/60.f,trainOn);
 int slot=waterIDs.size();
 for(auto i:railIDs){
  G& g=river[slot];g=data3[i];applyRail(g,g.part,pose);mapWater[i]=slot++;
 }
 auto animate=[&](int k,const G &s,V &p,V &c,float &alpha){
  if(!s.part&&s.m==2&&p.y>2.82){
   float bend=sat((p.y-2.82)*.283);p.x+=.051*bend*sin(p.x*1.63+p.z+p.y+phase*2);
   p.y+=.026*bend*sin(p.z*2.43+p.y+phase*3);
  }
  if(s.m==7||s.m==6){
   float t=phase+k%2048;float mag=s.m==7?1:.42;
   p.x+=mag*(.66*sin(t)+.38*cos(2*t));p.z+=mag*.47*cos(t*2);
   if(s.m==7){p.y=fmodf(p.y+7.128-phase*7.128/TAU,7.128);alpha*=sat((7.128-p.y)*1.9)*sat((p.y-.19)*2.36)*(.812+.186*cos(t*6));}
   else{p.y+=mag*.81*sin(t*2);alpha*=.5+.496*sin(t*3);}
  }
 };
 for(int i=0;i<n;i++){
  const auto &g=mapWater[i]<0?data3[i]:river[mapWater[i]]; V p=g.p;
  if((!g.part&&g.m==2&&p.y>2.82)||g.m==6||g.m==7){
   V tmp;float a=1;animate(i,g,p,tmp,a);
  }
  if(w<9){V q=p-target;float edge=(32-dot(q,eye))*w/64+0.3;
   if(g.m!=5&&(abs(dot(q,right))>edge||abs(dot(q,down))>edge)){key[i]=65535;continue;}}
  int d=int(16384+dot(eye,p)*1400);key[i]=d;sum[d]++;
 }
 for(int j=1;j<bins;j++)sum[j]+=sum[j-1];
 idx.resize(sum[bins-1]);
 for(int i=n-1;i>=0;i--)if(key[i]!=65535)idx[--sum[key[i]]]=i;
 V halfV=unit(eye+unit(V(.558,1.1,-.861)));
 for(int k:idx){
  const auto& s=mapWater[k]<0?data3[k]:river[mapWater[k]];if(s.a<.002f)continue;V p=s.p,c=s.c;float alpha=s.a;
  if((!s.part&&s.m==2&&p.y>2.82)||s.m==6||s.m==7)
   animate(k,s,p,c,alpha);
  if(s.m==1){float a=sat(dot(halfV,s.n));float l=sq(sq(sq(sq(sq(a)))));c+=V(38,34,31)*l;}
  if(s.m==5)alpha*=.949+.049*sin(phase*3+p.x);
  V q=p-target;float along=dot(q,eye),depth=D-along,scale=f/depth;
  float x=dot(q,right)/depth,y=dot(q,down)/depth;
  float cx=h+f*x-.5f,cy=h+f*y-.5f;
  V ax=(right+eye*x)*scale,ay=(down+eye*y)*scale;
  V u(dot(ax,s.u),dot(ax,s.v),dot(ax,s.n)*s.rad);
  V v(dot(ay,s.u),dot(ay,s.v),dot(ay,s.n)*s.rad);
  float blur=sq(.37f)+sq(max(0.f,abs(along-.65f)-2.92f)*.144f*res/1080);
  float A=dot(u,u),B=dot(u,v),C=dot(v,v);
  float before=A*C-B*B;
  A+=blur;C+=blur;
  float inv=1/(A*C-B*B);
  alpha*=min(1.f,sqrt(max(.00001f,before)*inv));
  int x0=max(0,int(ceilf(cx-2.823f*sqrtf(A)))),x1=min(res-1,int(cx+2.823f*sqrtf(A)));
  int y0=max(0,int(ceilf(cy-2.823f*sqrtf(C)))),y1=min(res-1,int(cy+2.823f*sqrtf(C)));
  A*=inv*128;B*=inv*256;C*=inv*128;
  for(int j=y0;j<=y1;j++){
   float dy=j-cy,aa=dy*dy*A,bb=dy*B;V* row=img.data()+j*res;
   for(int i=x0;i<=x1;i++){
    float dx=i-cx;int e=int(dx*(dx*C-bb)+aa);
    if(unsigned(e)<1024)row[i]+= (c-row[i])*(alpha*table[e]);
   }
  }
 }
 int m=(res+3)/4;
 vector<V> glow(m*m),tmp(m*m),wide(m*m);
 for(int j=0;j<res;j++)for(int i=0;i<res;i++){
  V c=img[j*res+i];glow[(j/4)*m+i/4]+=c*(sat((dot(c,V(.38,.51,.11))-144)/91)*.0625);
 }
 for(int it=0;it<6;it++){
  int r=max(1,int(res*(it<2?.0024:.0069)));
  for(int j=0;j<m;j++)for(int i=0;i<m;i++){
   V c;for(int k=max(0,i-r);k<=min(m-1,i+r);k++)c+=glow[j*m+k];
   tmp[j*m+i]=c/(2*r+1);
  }
  for(int j=0;j<m;j++)for(int i=0;i<m;i++){
   V c;for(int k=max(0,j-r);k<=min(m-1,j+r);k++)c+=tmp[k*m+i];
   glow[j*m+i]=c/(2*r+1);
   if(it==1||it==5)wide[j*m+i]+=glow[j*m+i]*(it==1?.57:.43);
  }
 }
 vector<u8> result(res*res*3);
 for(int j=0;j<res;j++)for(int i=0;i<res;i++){
  int idx=j*res+i,k=(j/4)*m+i/4;
  float v=1-.694*max(0.f,sq((i-h)/res)+sq((j-h)/res)-.131f);
  V c=filter(img[idx],wide[k],v);
  result[idx*3]=quant(c.x);result[idx*3+1]=quant(c.y);result[idx*3+2]=quant(c.z);
 }
 return result;
}
int main(int argc,char**argv){
 if(argc<4)return 1;res=atoi(argv[1]);int first=atoi(argv[2]),last=atoi(argv[3]);
 if(argc>4)yaw=atof(argv[4]);
 if(argc>5)el=atof(argv[5]);
 if(argc>6)span=atof(argv[6]);
 if(argc>9)target=V(atof(argv[7]),atof(argv[8]),atof(argv[9]));
 trainOn=getenv("STATIONARY")==nullptr;
 locked=getenv("FIXED")!=nullptr;waterOn=getenv("OLD_WATER")==nullptr;
 load();
 #pragma omp parallel for ordered schedule(dynamic)
 for(int i=first;i<=last;i++){
  auto rgb=frame(i);
  #pragma omp ordered
  {fwrite(rgb.data(),1,rgb.size(),stdout);if(i%30==0)fprintf(stderr,"%d\n",i);}
 }
}
