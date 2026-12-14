#pragma once
// Include after water.h for fl and cl.
struct Pose{float shift,forward,co,si,lift,cp,sp;};
Pose trainPose(float sec,bool enabled=true){
 #include "rail.inc"
 return {shift,forward,co,si,lift,cp,sp};
}
V rotatePair(V u,float c,float s){return V(u.x*c-u.y*s,u.x*s+u.y*c,u.z);}
void applyRail(G& g,int part,const Pose& a){
 V &p=g.p,&c=g.c;
 if(!part){
  if(p.y>2.49 && p.y<3.15 && abs(p.z+.45)<1.15 && g.m<=2){
   float q=p.x-.22-a.shift,d=abs(q),z=abs(p.z+.45);
   float under=sat((3.24f-d)*2.3f)*sat((1.08f-z)*2.6f);
   float weight=sat((p.y-2.49f)*5);
   float beam=sat((d-2.99f)*3)*sat((4.95f-d)*.74f)*(q>0?a.forward:1-a.forward);
   c=c*(1-.57*under*weight)+V(45,25,8)*(beam*weight*sat((1.13f-z)*1.6f));
  }
  return;
 }
 float co=1,si=0;
 if(part>=4&&part<=11){
  float x=.22+(part<8?-1.975:1.975)+((part&1)?.405:-.405);
  V hub(x,3.175,0);
  co=a.co;si=a.si;
  p=hub+rotatePair(p-hub,co,si);
 }else if(part>=2){
  float local=p.x-.22,head=local>0?a.forward:1-a.forward;
  if(part==12)c=mix(V(68,46,32),c,head);
  if(part==13)c=mix(V(255,51,18),V(105,38,20),head);
  if(part==14){
   c=mix(V(255,37,7),c,head);
   g.a*=.29+.71*head;
   p.y-=.166*(1-head);
  }
  if(abs(local)>2.86&&g.m<=1){
   float edge=sat((abs(local)-2.86f)*8);
   float lamp=sat(1.2f-abs(p.y-3.835f)*1.55f);
   c=c*(1-.4*(1-head)*edge*lamp);
  }
  float keep=part==3?sat((5.852f-p.y)*1.41f):1;
  co=a.cp;si=a.sp;
  V pivot(.22,3.44,0);
  V q=pivot+rotatePair(p-pivot,co,si);
  p.y+=keep*(q.y+a.lift-p.y);p.x=q.x;
 }
 p.x+=a.shift;
 if(part!=1){
  g.n=rotatePair(g.n,co,si);
  g.u=rotatePair(g.u,co,si);
  g.v=rotatePair(g.v,co,si);
 }
}
