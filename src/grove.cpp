#include "shared.h"
#include <random>
#include <omp.h>
std::mt19937 rng(12015);
float R(){return (rng()>>8)*(1.f/16777216);}
float r(float a=1){return (2*R()-1)*a;}
float rr(float a,float b){return a+(b-a)*R();}
V randv(){return {r(),r(),r()};}
V rv(){return unit(randv());}
V polar(float a){return {cosf(a),0,sinf(a)};}
V col(int rgb){return V((rgb>>16)&255,(rgb>>8)&255,rgb&255);}
float noiseHash(int a,int b,int c=0){unsigned h=a*108923u+b*2093427u+c*164387u; h=(h^(h>>16))*0x7feb352du;h=(h^(h>>15))*0x846ca68bu;return (h^(h>>16))*(1.f/4294967296);}
float noise(float a,float b){
 int i=floor(a),j=floor(b);float u=a-i,v=b-j;u=u*u*(3-2*u);v=v*v*(3-2*v);
 return (1-v)*((1-u)*noiseHash(i,j)+u*noiseHash(i+1,j))+v*((1-u)*noiseHash(i,j+1)+u*noiseHash(i+1,j+1));
}
struct S {V p,u,n,c;float a,b,op;int m,part;};
vector<S> pts;
// High nibble 1: running gear, 2: body, 3: collector,
// 4..11: wheels, 12: headlamp, 13: marker, 14: light halo.
int part=0;
int carLightsStart=0,carLightsEnd=0;
vector<Packed> baked;
struct Light{V p,c;float d;};
vector<Light> lights;
void emit(V p,V u,V n,float a,float b,V c,int m=0,float op=.98){
 pts.push_back({p,u,n,c,a,b,op,m,part});
}
void dab(V p,V dir,float a,float b,V c,int tag=0,float op=.96){
 V u=unit(dir);emit(p,u,unit(cross(u,rv())),a,b,c,tag,op);
}
void dot3(V p,float d,V c,int tag=0,float op=.98){dab(p,rv(),d,d,c,tag,op);}
void light(V p,float rad,float amount=1,V color=V(255,128,36)){
 lights.push_back({p,color*amount,rad*rad});
 dot3(p,rad*.76,color,5,.12*amount);
 dot3(p,rad*.3,color,5,.26*amount);dot3(p,rad*.123,color,5,.46*amount);
}
void line(V a,V b,float w,V c,int tag=0,float step=.08,float op=.985){
 V d=b-a; int count=max(1,int(ceilf(norm(d)/step)));
 V u=unit(d); if(norm(d)<1e-5)return;
 V n=basis(u);
 for(int i=0;i<count;i++)emit(a+d*((i+.5f)/count),u,n,norm(d)*.69f/count,w,c,tag,op);
}
void plate(V center,V u,V v,V c,float step=.032,int m=0,float grit=.028,float op=.99){
 float w=norm(u),h=norm(v); V n=unit(cross(u,v));
 int a=max(1,int(ceil(w/step))),b=max(1,int(ceil(h/step)));
 V U=unit(u);
 for(int i=0;i<a;i++)for(int j=0;j<b;j++){
  V p=center+u*((i+.5f+r(.034))/a-.5f)+v*((j+.5f+r(.034))/b-.5f);
  emit(p,U,n,w/a*.765,h/b*.765,c*(1+r(grit)),m,op);
 }
}
void box(V p,V d,V c,float step=.04,int tag=0,float grit=.045){
 for(int s:{1,-1}){
  plate(p+Z*(s*d.z*.5),X*(s*d.x),Y*d.y,c,step,tag,grit);
  plate(p+Y*(s*d.y*.5),Z*(s*d.z),X*d.x,c,step,tag,grit);
  plate(p+X*(s*d.x*.5),Y*(s*d.y),Z*d.z,c,step,tag,grit);
 }
}
void pole(V a,V b,float ra,float rb,V c,float step=.034,int m=0,float rough=0){
 float len=norm(b-a); if(len<.0002)return;
 V d=unit(b-a),U=basis(d),B=cross(d,U);
 int k=max(1,int(round(len/step))),j=max(5,int(ceil(TAU*max(ra,rb)/step)));
 for(int i=0;i<j;i++){
  float a0=i*TAU/j;V n=U*cosf(a0)+B*sinf(a0);V cc=c*(1+r(.05+rough));
  for(int t=0;t<k;t++){
   float f=(t+.5f)/k,rad=ra+(rb-ra)*f;
   V p=mix(a,b,f)+n*(rad*(1+r(rough*.4)));
   emit(p,d,n,len/k*.78,rad*TAU/j*.76,cc*(1+r(rough+.02)),m);
  }
 }
}
void ring(V p,V n,float rad,float w,V c,int m=1,int count=26){
 V b=basis(n),v=cross(n,b);
 for(int i=0;i<count;i++){
  float a=i*TAU/count;V dir=b*cos(a)+v*sin(a);
  emit(p+dir*rad,cross(n,dir),n,TAU*rad/count*.78,w,c,m);
 }
}
V iron=col(0x30363b),rust=col(0x7b5033),gold=col(0xeeb662),dark=col(0x181922),nickel=col(0xada993),red=col(0xc32e22),ivory=col(0xf6e4b8);
const float trackZ=-.45, railY=2.98;
void bridge(){
 V off=Z*trackZ;
 // Barrel vault and courses of dressed stone.
 float R0=1.64,H=.54;
 for(int j=0;j<150;j++){
  float a=PI*(j+.5)/150; V n(cos(a),sin(a),0);
  plate(off+Y*H+n*R0,Z*1.9,cross(Z,n)*(.03435),col(0x636063)*rr(.65,1),.047,0,.13);
 }
 for(int s:{1,-1}){
  V o=off+Z*(.939*s);
  for(float y=.03;y<2.559;y+=.037)for(float x=-5.04;x<5.04;x+=.037){
   if(sq(x)+sq(max(0.f,y-H))<sq(R0+.14))continue;
   int j=int(y/.229); float q=(x+6)*2.6+(j%2)*.5;
   float seam=min(abs(q-roundf(q))*.385f,abs(y/.229f-roundf(y/.229f))*.229f);
   float l=(.64+.49*noiseHash(int(q),j))*(.76+.36*noise(x*3,y*3))*(.56+.44*sat(seam*52));
   V c=mix(col(0x5b6161),col(0xaf8770),noiseHash(int(q),j,574))*(l*rr(.83,1.13));
   emit(o+V(x,y,(.016*noiseHash(int(q),j)+r(.006))*s),X,Z*s,.029,.029,c);
  }
  for(int j=0;j<25;j++){
   float a=(.5+j)*PI/25; V n(cos(a),sin(a),0); V t=cross(n,Z*s);
   V c=mix(col(0x99918b),col(0xcfa880),R())*rr(.7,1);
   V p=o+Y*H+n*1.79+Z*(s*.05);
   plate(p,t*.207,n*.302,c,.034,0,.12);
   plate(p+t*.103,n*.3,Z*(s*.075),c*.64,.05);
   if(j==12) plate(p+Z*(s*.034),t*.253,n*.416,col(0xb6aa88));
  }
  for(int j=0;j<28;j++)box(o+V(-4.86+j*.36,2.61,.034*s),V(.353,.14,.17),col(0x98918b)*rr(.76,1.14),.052);
  for(float x=-4.94;x<5;x+=.45){
    V p=o+V(x,2.68,0);line(p,p+Y*.349,.018,iron,1);
    line(p+Y*.04,p+Y*.335,.009,col(0xb26d41),1);
    dot3(p+Y*.346,.028,rust);
  }
  for(float y:{2.842f,3.024f})line(o+V(-4.94,y,0),o+V(4.97,y,0),.014,iron,1);
 }
 plate(off+Y*2.659,Z*1.96,X*10.1,col(0x53483c),.057,0,.29);
 for(int i=0;i<6500;i++)dot3(off+V(r(5.02),2.675+R()*.064,r(.91)),rr(.018,.041),mix(col(0x383632),col(0x918275),R()));
 for(float x=-4.92;x<5;x+=.296)box(off+V(x,2.766,0),V(.16,.112,1.53),col(0x533926)*rr(.73,1),.059);
 for(int s:{-1,1}){
  V o=off+V(0,2.887,.426*s);
  box(o,V(10.32,.131,.081),iron,.065);
  box(o+Y*.078,V(10.32,.035,.098),nickel,.055,1);
  for(float x=-4.92;x<5;x+=.296)box(o+V(x,-.04,.065*s),V(.06,.05,.048),rust,.035);
 }
}
void train(){
 part=1;int axle=4;
 V base(.22,railY,trackZ);
 for(int s:{-1,1}){
  V q=base+X*(1.975*s);
  box(q+Y*.25,V(1.296,.22,1.01),dark,.058);
  for(int d:{-1,1}){
   V p=q+Z*(.46*d);
   for(float x:{-.405f,.405f}){
    V wheel=p+V(x,.195,0);
    part=axle++;
    pole(wheel-Z*.074,wheel+Z*.074,.195,.195,iron);
    for(int j=1;j<=6;j++)ring(wheel+Z*(d*.075),Z*d,.031*j,.023,j==6?nickel:dark,1);
    part=1;
    box(wheel+Z*(d*.09),V(.187,.117,.06),iron);
    dot3(wheel+Z*(d*.131),.041,nickel,1);
   }
   for(float x:{.182f,-.182f})for(int k=0;k<5;k++)ring(p+V(x,.123+k*.038,.092*d),Y,.049,.014,iron*1.75,1,9);
   box(p+V(0,.314,.086*d),V(1.224,.08,.093),iron*1.24,.034);
  }
 }
 for(int j=-2;j<=2;j++)box(base+V(j*.466,.292,0),V(.406,.287,.97),iron*rr(.65,1.25),.047);
 part=2;
 box(base+Y*.46,V(5.99,.119,1.251),dark,.051);
 // Rounded enamel panels. Interior furniture, translucent glass, tungsten ceiling strips.
 auto belt=[&](float y,float h,V c,float inset=0){
  for(int s:{1,-1}){
   plate(base+V(0,y,(.673+inset)*s),X*(5.61*s),Y*h,c,.025,1);
   plate(base+V((2.993+inset)*s,y,0),Y*(h*s),Z*.97,c,.022,1);
   for(int j:{1,-1})for(int i=0;i<12;i++){
    float a=(i+.5)*PI/24; V n(cos(a)*s,0,sin(a)*j);
    plate(base+V(2.805*s,y,.485*j)+n*(.188+inset),cross(Y,n)*(.025+inset*.13),Y*h,c,.024,1);
   }
  }
 };
 belt(.769,.594,red);belt(.519,.04,col(0x79190f),.008);belt(.622,.038,ivory,.011);
 belt(.994,.033,gold,.012);belt(1.075,.082,ivory);belt(1.724,.182,ivory);belt(1.80,.039,red,.008);belt(1.84,.041,iron,.009);
 V lit=col(0xffbb66);
 for(int s:{1,-1}){
  box(base+V(0,.834,s*.467),V(5.72,.401,.178),col(0x753c26),.053);
  box(base+V(0,.723,s*.284),V(5.72,.12,.322),col(0x944728),.05);
  plate(base+V(0,1.705,s*.29),Z*.18,X*-5.54,col(0xffe5a2),.049,3);
  V o=base+Z*(.674*s);
  for(int i=-5;i<=5;i++){
   float x=.513*i;bool door=abs(i)==4;
   V p=o+V(x,1.364,0);
   if(door){
    plate(o+V(x,1.126,s*.016),X*(s*.519),Y*1.217,col(0x4e2e20),.029);
    plate(o+V(x,.787,s*.027),X*(s*.48),Y*.528,red*.86,.025,1);
    plate(o+V(x,1.39,s*.032),X*(s*.481),Y*.674,ivory*.88,.023,1);
    plate(p+Z*(s*.046),X*(s*.348),Y*.483,dark,.022);
    plate(p+Z*(s*.052),X*(s*.315),Y*.442,lit*rr(.74,.93),.022,3);
    line(o+V(x-.181,.922,.052*s),o+V(x-.181,1.118,.052*s),.012,gold,1);
    box(o+V(x,.463,s*.044),V(.519,.054,.107),nickel);
   }else{
    // Lit glass with the horizontal break of a sash window.
    V glass=p-Z*(s*.018);
    plate(glass,X*(.479*s),Y*.562,mix(lit,col(0xffda90),R())*rr(.81,.98),.028,9,.013,.127);
    for(int j:{-1,1}){
     V u=p+X*(j*.221);
     line(u-Y*.26,u+Y*.26,.017,col(0x533d2f));
     line(p-X*.214+Y*(j*.26),p+X*.214+Y*(j*.26),.017,rust);
    }
    line(p+V(-.224,.097,0),p+V(.224,.097,0),.012,rust);
    if(i%2==0)line(p+V(.1,-.31,-s*.208),p+V(.1,.352,-s*.208),.018,rust);
    line(p+V(-.11,.139,-s*.257),p+V(-.11,.34,-s*.257),.011,rust);
    ring(p+V(-.11,.095,-s*.257),Z,.049,.009,col(0xbc864e),0,12);
    if(i%3!=0)plate(p+V(-.079,-.196,-s*.162),X*(s*.162),Y*.161,col(0x532f23));
    plate(p+V(0,.213,-s*.14),X*(s*.41),Y*.034,col(0xffe19d),.035,3);
    line(p+V(-.18,.219,s*.012),p+V(.011,-.212,s*.012),.041,col(0x989ebf),9,.073,.12);
    if(R()<.51)plate(p+V(0,.205,-s*.04),X*(s*.405),Y*rr(.08,.192),col(0xffc767)*.63,.031,3);
   }
   if(i<5)plate(p+X*.2565,X*(.074*s),Y*.57,ivory,.02,1);
   light(p+Z*(s*.087),.449,.39);
  }
  for(int j:{1,-1}){
   V u=base+V(2.821*j,1.365,.489*s);
   pole(u-Y*.28,u+Y*.28,.19,.19,ivory,.024,1);
   line(o+V(j*2.749,.658,s*.017),o+V(j*2.749,1.161,s*.017),.014,nickel,1);
  }
  // Three cab windows, route blind, wipers, grab rails, lamps and coupler
  V f=base+X*(s*2.997);
  for(int i=-1;i<=1;i++){
   V p=f+V(0,1.363,i*.348);
   plate(p-X*(s*.039),Y*(.554*s),Z*.34,col(0x583129),.024);
   plate(p-X*(s*.024),Y*(.484*s),Z*.299,i?col(0xcd7534):col(0xffc16d),.02,9);
   if(i)line(p+V(.018*s,.202,-.117),p+V(.018*s,-.123,.07),.009,iron);
   plate(p+Z*.169,Y*(.554*s),Z*.045,ivory,.018,1);
  }
  for(int j:{1,-1}){
   V p=f+V(.023*s,.855,.426*j);
   for(float rad:{.101f,.081f,.061f})ring(p,X*s,rad,.014,rad>.09?iron:nickel);
   part=12;dot3(p+X*(.019*s),.044,col(0xffffdc),3);
   part=14;light(p+X*(.095*s),.62,1.27);
   part=13;dot3(p+V(.02*s,-.166,0),.03,col(0xff501c),3);part=2;
   line(f+V(.028*s,.59,.191*j),f+V(.028*s,1.659,.191*j),.01,iron);
   line(f+V(.046*s,.618,.221*j),f+V(.046*s,1.07,.221*j),.009,nickel,1);
  }
  V blind=f+V(.018*s,1.716,0);
  box(blind,V(.041,.161,.455),dark,.022);
  plate(blind+X*(s*.024),Y*(s*.103),Z*.394,col(0xffdb8c),.018,3);
  for(int j=0;j<10;j++)line(blind+V(.031*s,.029,-.148+j*.032),blind+V(.031*s,r(.025)-.021,-.148+j*.032),.009,rust);
  box(f+V(.029*s,.406,0),V(.13,.163,1.003),iron);
  box(f+V(.149*s,.343,0),V(.23,.141,.21),dark);
 }
 for(int j=0;j<50;j++){
  float a=PI*(j+.5)/50;
  V n=unit(V(0,sin(a)*.67,cos(a)*.202));
  V p=base+V(0,1.848+.202*sin(a),.673*cos(a));
  plate(p,X*5.939,cross(n,X)*(.063*norm(V(0,.202*cos(a),-.673*sin(a)))),
    mix(col(0x394749),col(0x798686),sin(a)),.04,1,.07);
 }
 for(int s:{-1,1})for(int j=0;j<20;j++){
  float a=(j+.5)*PI/20;
  plate(base+V(s*2.954,1.846+.101*sin(a),.662*cos(a)),Y*(s*.211*sin(a)),Z*.106,iron*1.5);
 }
 for(float x=-2.84;x<2.97;x+=.572){
  for(int j=0;j<18;j++){
   auto pt=[&](int i){float a=PI*i/18;return base+V(x,1.846+.214*sin(a),.674*cos(a));};
   line(pt(j),pt(j+1),.01,nickel*.67,1);
  }
 }
 for(float x:{-2.12f,-1.36f,-.60f,.16f,2.26f}){
  V p=base+V(x,2.066,0);
  box(p,V(.332,.137,.395),iron);
  box(p+Y*.087,V(.429,.051,.489),col(0x98a098),.031,1);
  for(int j=-2;j<=2;j++)line(p+V(-.162,.124,j*.077),p+V(.159,.124,j*.077),.012,iron,1);
 }
 part=3;
 V p=base+V(1.215,2.113,0);
 box(p,V(.91,.117,.385),iron,.044);
 for(int s:{-1,1})for(int j:{1,-1}){
  V u=p+V(.525*s,.41,.149*j);
  line(p+V(-.041*s,.071,.149*j),u,.017,iron,1);line(u,p+V(0,.752,.149*j),.014,iron,1);
  dot3(u,.03,rust);
 }
 line(p+V(0,.761,-.422),p+V(0,.761,.422),.019,nickel,1);
 part=0;
}
void cables(){
 V o=Z*trackZ;float y=railY+2.888;
 for(int s:{-1,1}){
  V p=o+V(4.24*s,2.583,-1.098);
  pole(p,p+Y*4.027,.084,.063,col(0x514039),.042,0,.14);
  for(float h:{3.361f,3.77f}){
   V u=p+Y*h;
   box(u,V(.091,.087,1.334),rust,.046);
   for(float z:{-.55f,.55f,-.36f,.36f})pole(u+Z*z,u+V(0,.158,z),.036,.047,nickel,.035,1);
  }
  V u=p+Y*3.287;
  line(u,u+Z*1.43,.036,iron);
  line(u-Y*.59,u+Z*.852,.029,iron);
  pole(u+Z*1.098-Y*.074,u+Z*1.098+Y*.105,.044,.039,nickel);
  for(int j=0;j<17;j++)line(p+V(-.127,.3+j*.149,0),p+V(.127,.3+j*.149,0),.012,iron);
 }
 line(o+V(-5.23,y,0),o+V(5.23,y,0),.008,col(0x645841),0,.149);
 for(int d:{-1,1,0}){
  auto pt=[&](float x){return o+V(x,6.502+(d==0?-.402:0)-(.34+.105*d)*(1-sq(x/4.24)),-1.098+d*.55);};
  for(int j=0;j<50;j++)line(pt((j-25)*.21),pt((j-24)*.21),.0065,iron,0,.106);
 }
}
float shape(float x,float z){return powf(powf(abs(x)/5.13,6)+powf(abs(z)/3.91,6),1.f/6);}
float river(float x,float z){return x+.41*sinf(1.188*z-1.4);}
float fall(float x){return 1.47+.205*sin(x*3.23)-.08*cos(7*x);}
float stream(float x,float z){return .112+.69*sat((fall(x)-z)*4+.55);}
float land(float x,float z){
 float d=abs(river(x,z)),border=shape(x,z);
 float noise1=noise(x*1.29,z*1.52);
 float shore=sat((d-.712+.561*(noise1-.54)+.161*cos(z*3.6))*.61);
 float low=stream(x,z)-.395;
 float high=2.51-.258*max(0.f,float(abs(z+.45)-.65))+.74f*(noise(x*.8,z*.84)-.6);
 high+=.81*sat((-z-1.524)*.978)*(.3+noise(x,z));
 high-=.68*sat((border-.84f)*6.f);
 high+=.34*(noise1-.5)+.23*(noise(x*4,z*4)-.5);
 return max(-.23f,float(low+(high-low)*shore+.1*(noise1-.5)));
}
V moss(V p){return mix(col(0x3c5223),col(0xbbbe4e),sat(noise(p.x*2+p.y,p.z*1.9)+r(.16)))*rr(.73,1.18);}
V leaf(V p){return mix(col(0x173e21),col(0x99b338),sat(noise(p.x*2+p.y,p.z*1.9)+r(.2)))*rr(.75,1.32);}
V stone(V p){return mix(col(0x383741),col(0x968671),sat(noise(p.x*3+p.z,p.y*1.87+p.z)+r(.203)));}
void rock(V p,V size,bool grass=true){
 float shift=r(.42),k=R();
 int n=max(6,int(PI*norm(size)*.72/.052));
 for(int j=0;j<n;j++){
  float el=PI*((j+.5)/n-.5);
  int count=max(4,int(n*2*cos(el)));
  for(int i=0;i<count;i++){
   V axis=polar(TAU*(i+R()*.48)/count)*cos(el)+Y*sin(el);
   V d=axis*size;
   float sc=.894+.12*noise(3*axis.x+axis.y,axis.z*2)+r(.048);
   V q=p+d*sc+X*(shift*d.y);
   V dir=unit(axis+randv()*.32);
   float rad=PI*norm(size)*.72/n;
   bool g=grass && axis.y>.39+.68*(noise(q.x*3,q.z*3)-.5)+r(.18);
   V c=g?moss(q):stone(q)*(.51+k*.56);
   emit(q,basis(dir),dir,.78*rad,.71*rad,c);
   if(g&&R()<.51)dot3(q+Y*rad*.39,rad*.57,c*1.31,2);
  }
 }
}
V sakura(float hue=0){return mix(col(0xdf5679),col(0xffdbcb),sat(rr(.15,.99)+hue));}
void bush(V p,float size,int n,bool blossom=false){
 for(int j=0;j<n;j++){
  V d=rv();V q=p+d*size*rr(.38,1);
  V c=blossom?sakura():leaf(q);
  if(j%3==0)line(p,q,.009,rust);
  for(int i=0;i<5;i++){
   V a=unit(rv()+d+Y*.64);
   float f=rr(.03,.072);
   dab(q+a*f,a,f*.72,f*.319,c*rr(.64,1.33),2);
  }
 }
}
void garden(){
 // Layered exposed rock of the cutaway valley.
 for(int j=0;j<766;j++){
  float a=TAU*j/766;float x=5.117*cos(a),z=3.891*sin(a),d=shape(x,z);
  x/=d;z/=d;
  float h=max(land(x,z),stream(x,z)-.08f);
  V norm=unit(V(powf(x/5.1,5),0,powf(z/3.9,5)));
  for(float y=-.604+R()*.042;y<h+.036;y+=.042){
   float vein=noise(87*a,y*4)+.51*noise(22*a,y*9);
   V p=V(x,y,z)+norm*((vein-.8)*.19+r(.026));
   V c=stone(p)*((.097+vein*.467)*sat((y+.714)*1.223));
   emit(p,cross(norm,Y),norm,.045,.036,y+.06>h&&abs(river(x,z))>1.4?moss(p):c);
  }
 }
 for(float x=-5.15;x<5.15;x+=.036)for(float z=-3.94;z<3.94;z+=.036){
  float xx=x+r(.008),zz=z+r(.008);
  if(shape(xx,zz)>1|| (abs(zz-trackZ)<.897 && abs(xx)>1.63))continue;
  float h=land(xx,zz),level=stream(xx,zz),dx=land(xx+.025,zz)-land(xx-.025,zz),dz=land(xx,zz+.025)-land(xx,zz-.025);
  V p(xx,h,zz),n=unit(V(-dx,.05,-dz));
  if(h<level-.121)continue;
  bool green=n.y>.41+r(.29)&&h>level+.11;
  V c=green?moss(p):stone(p)*.61;
  V u=unit(V(.05,dx,0));
  emit(p,u,n,.03+abs(dx)*.513,.032+abs(dz)*.47,c*(1+r(.25)));
  if(green&&R()<.81){
   V high=p+Y*rr(.012,.053);
   dot3(high,rr(.021,.047),c*rr(.76,1.1),2);
   if(R()<.136){
    for(int i=0;i<7;i++){
     V q=high+V(r(.069),0,r(.069));
     V f=V(r(.078),rr(.054,.20),r(.064));dab(q+f*.52,f,f.y*.365,.0095,leaf(q)*1.21,2);
     if(i==2&&R()<.43)dot3(q+f,.018,R()<.47?col(0xffc555):col(0xffebe5),2);
    }
   }
   if(R()<.08)dab(high+Y*.029,polar(r(PI)),.018,.011,sakura(.18),2);
  }
 }
 for(int j=0;j<750;j++){
  float x=r(5.16),z=r(3.97);
  if(shape(x,z)>1||abs(z-trackZ)<1)continue;
  float y=land(x,z),sz=rr(.063,.319);
  if(y<stream(x,z)+.342)sz*=1.14;
  if(abs(river(x,z))<.647)sz*=.36;
  V p(x,y,z);if(R()<.75)rock(p,V(sz,sz*rr(.5,1.252),sz*rr(.68,1.52)));
  else if(y>stream(x,z)+.235)bush(p,sz*1.25,sz*185);
 }
 // Water under the arch. Two pools, with a short free fall.
 for(float x=-2.65;x<2.65;x+=.032)for(float z=-3.93;z<3.93;z+=.029){
  if(shape(x,z)>1.003)continue;
  float y=stream(x,z),d=y-land(x,z);
  if(d<-.08)continue;
  float t=noise(x*3,z*4)+noise(x*7,z*16)*.34;
  V p=V(x,y+.027*t,z);
  V c=mix(col(0x0b3a41),col(0x409d99),sat(t-.21+z*.07))*(.68+.39*sat(d*7));
  if(z<.44)c=c*.66;
  if(abs(z-fall(x))<.14) c=c*1.5;
  emit(p,X,Y,.031,.028,c,4);
  if(R()<.21)emit(p+Y*.018,X,Y,rr(.024,.081),rr(.004,.014),mix(col(0x264953),col(0xaed0c6),sat(t-.49+r(.38))),4,.73);
 }
 for(int k=0;k<194;k++){
  float x=r(.766)-.198;
  float z=fall(x);if(land(x,z)>.625)continue;
  V c=mix(col(0x3d8a93),col(0xdaf4ef),R());
  for(int j=0;j<19;j++){
   float t=(j+R())/19;V q(x+r(.016),.84-.719*t*t,z-.124+.416*t+r(.015));
   dab(q,V(0,-1.438*t,.416),rr(.032,.122),rr(.009,.026),c,8,rr(.39,.8));
  }
  for(int j=0;j<13;j++){
   V q(x+r(.13),rr(.15,.241),z+.28+rr(-.09,.317));
   dot3(q,rr(.012,.055),mix(col(0x69aeaf),col(0xe6fffe),R()),8,.72);
  }
 }
 for(int i=0;i<143;i++){
  float x=r(1.28),z=rr(2,3.85);
  if(land(x,z)<.13)emit(V(x,.168,z),polar(r(3)),Y,.022,.013,sakura(),2);
 }
 for(float z:{.552f,-1.449f})for(int i=0;i<125;i++){
  float x=r(4.97),len=rr(.093,.92)*(.64+noise(x*2,17));
  if(abs(x)<1.69)len*=.42;
  V p=V(x,2.683,z);
  for(float f=0;f<len;f+=.028){
   V q=p+V(.063*sin(f*9+x*8),-f,r(.046));
   line(q,q-Y*.036,.009,col(0x605b27));if(R()<.85)dab(q,rv(),.042,.024,leaf(q),2);
  }
 }
}
void lantern(V base,float scale){
 auto block=[&](float h,float w,float y,V c){box(base+Y*(scale*h),V(w,y,w)*scale,c,.039);};
 V c=col(0x867c72);
 block(.06,.45,.12,c);block(.16,.31,.102,c);
 pole(base+Y*(.21*scale),base+Y*(.66*scale),.104*scale,.077*scale,c,.039,0,.085);
 block(.661,.395,.082,c);box(base+Y*(scale*.836),V(.234,.285,.234)*scale,col(0xffd076),.032,3);
 for(int i:{1,-1})for(int j:{1,-1}){
  V p=base+V(.124*i,.678,.124*j)*scale;line(p,p+Y*(.331*scale),.021,c);
 }
 for(int i=0;i<6;i++)block(1.013+i*.036,.545-i*.079,.041,c);
 dot3(base+Y*(scale*1.278),.074*scale,c);light(base+Y*(.849*scale),.66*scale,1.23);
}
// Recursive scaffold, sunlit sprays and fine flowers. Branches spread into irregular fans.
void twig(V p,V step,float rad,int level,float tone){
 V bend=rv()*(norm(step)*.22); V mid=p+step*.53+bend,tip=p+step;
 V bark=col(0x4d3028);
 if(rad>.026){
  pole(p,mid,rad,rad*.83,bark,.042,0,.19);
  pole(mid,tip,rad*.84,rad*.675,bark,.042,0,.19);
 }else{
  line(p,mid,rad*.77,bark,0,.072);line(mid,tip,rad*.58,bark,0,.072);
 }
 if(level>0){
  int k=(level==1?3:3);
  for(int j=0;j<k;j++){
   V dir=unit(unit(step)*.78+rv()*.93+Y*(level>2?.172:.062));
   if(tip.y>7.3)dir.y-=.51;
   twig(j==0?mid:tip,dir*(norm(step)*rr(.502,.83)),rad*.594,level-1,tone+r(.074));
  }
 }else{
  if(R()<.095)return;
  float radius=rr(.137,.317);
  V axis=rv();
  for(int j=0;j<12;j++){
   V pos=tip+(rv()+axis*r(.5))*radius*R();
   V stem=pos-tip;
   if(j%4==0&&norm(stem)>.008)line(tip,pos,.005,bark);
   float tint=tone+r(.192);
   for(int i=0;i<9;i++){
    V dir=rv();V q=pos+dir*rr(.018,.114);
    V c=R()<.092?leaf(q)*.98:sakura(tint);
    V n=unit(dir+rv()*.56);
    V t=basis(n);float a=r(PI);
    emit(q,t*cos(a)+cross(n,t)*sin(a),n,rr(.013,.038),rr(.008,.027),c*rr(.918,1.105),2,rr(.84,1));
   }
  }
 }
}
void tree(V base,float size,int sign){
 auto pt=[&](V q){return base+q*V(sign,1,1)*size;};
 V mid=pt(V(-.364,1.28,.08)),p=pt(V(.122,2.51,-.071));
 for(int j=0;j<9;j++){
  V d=polar(TAU*j/9);V end=base+d*rr(.6,1.25)*size;
  end.y=land(end.x,end.z)-.05;
  V q=base+Y*rr(.313,.635)*size+d*.26*size;
  pole(q,(end+q)*.5+d*.184,.159*size,.082*size,col(0x4e3923),.052,0,.26);
  pole((end+q)*.5+d*.184,end,.081*size,.016*size,col(0x3c2d24),.04,0,.24);
 }
 pole(base-Y*.162,mid,.373*size,.232*size,col(0x523222),.033,0,.21);
 pole(mid,p,.237*size,.178*size,col(0x503227),.037,0,.18);
 for(int j=0;j<24;j++){
  float a=j*TAU/24;
  for(int k=0;k<35;k++){
   float t=k/35.f;V u=(t>.5?mix(mid,p,t*2-1):mix(base,mid,t*2))+polar(a+.6*t)*((.364-.204*t)*size);
   dab(u+rv()*.012,unit((t>.5?p-mid:mid-base)+rv()*.175),.069,.023,(j%3==0?moss(u)*.66:col(0x2e2121))*rr(.74,1.35));
  }
 }
 for(int i=0;i<8;i++){
  float a=TAU*i/8;V dir=polar(a);dir.z*=.832;dir.y=rr(.34,1.13);
  if(i==2||i==4)dir.y=.31;
  if(i==0)dir=V(1.38,.76,-.226);
  V start=(i==4||i==3||i==5)?mid:p;
  twig(start,dir*(size*rr(1.171,1.6)),size*.127,size>.8?4:3,r(.13));
 }
 twig(p,V(.339,1.31,-.284)*size,.12*size,3,.126);
}
void cedar(float x,float z,float size){
 V p(x,land(x,z),z);pole(p,p+Y*size,.048*size,.006,col(0x4d3422),.055);
 for(int i=0;i<62;i++){
  float t=(i+.5)/62;V a=p+Y*(size*(.201+.79*t));V d=polar(i*2.4);
  float w=size*rr(.092,.232)*powf(1-t,.714);
  V b=a+(d+Y*rr(-.39,.12))*w;
  line(a,b,.011,rust*.55);
  for(int j=0;j<30;j++){
   V q=mix(a,b,R())+rv()*(w*.214);
   dab(q,d+rv()*.59+Y*.582,rr(.037,.128),.031,mix(col(0x0e2924),col(0x65743a),R())*(.51+t*.79),2);
  }
 }
}
// Gently bend each tree away from the swept car volume, before lighting.
void clearance(size_t begin,float side){
 for(size_t k=begin;k<pts.size();k++){
  auto &p=pts[k].p;
  float d=(p.z-trackZ)*side;
  if(d>=1.56f)continue;
  float gap=.92f-.29f*sat((p.y-5.32f)*2.3f);
  float h=sat((p.y-1.85f)/1.04f)*sat((6.83f-p.y)/.85f);
  float falloff=h*h*(3-2*h);
  float to=gap+(1.56f-gap)*expf((d-1.56f)/(1.56f-gap));
  p.z+=side*falloff*(to-d);
 }
}
void plants(){
 size_t evergreens=pts.size();
 for(int i=0;i<18;i++){
  float x=rr(1.26,4.229)*(i%2?1:-1),z=rr(-3.278,-1.698);
  if(shape(x,z)<1)cedar(x,z,rr(2.038,3.68));
 }
 clearance(evergreens,-1);
 size_t first=pts.size();
 tree(V(-3.614,land(-3.614,1.288)-.103,1.288),1,1);
 for(size_t i=first;i<pts.size();i++){
  auto &p=pts[i].p;
  float k=sat((p.y-2.329)/1.487);
  p.x+=k*(p.x< -3?(-3-p.x)*.329:.399);
  p.y+=k*(.479+max(0.f,p.x+2.914f)*.432);
  p.z-=k*(.27+.197*(p.z-1.29));
 }
 clearance(first,1);
 first=pts.size();
 tree(V(3.639,land(3.639,-2.27)-.108,-2.27),.721,-1);
 for(size_t i=first;i<pts.size();i++){
  auto &p=pts[i].p;
  float k=sat((p.y-2.88)/1.812);
  p.x-=k*(.744+.312*(p.x-3.61));
  p.y+=k*.525;
  p.z-=k*(.429+.221*(p.z+2.27));
 }
 clearance(first,-1);
 tree(V(-2.82,land(-2.82,2.707)-.18,2.707),.329,-1);
 // Approach winds up from the stream, then turns to pass under the gate.
 auto stair=[](float t){return V(1.018+2.421*sin(t*2.361),.378+1.861*(1-sq(1-t)),3.081+.238*t-2.037*t*t);};
 auto face=[](V v,V a){return a*v.x+Y*v.y+cross(a,Y)*v.z;};
 for(int j=0;j<19;j++){
  float f=(j+.5)/19.; V pos=stair(f),d=unit((stair(f+.02)-stair(f-.02))*V(1,0,1));
  for(auto &s:pts){
   V &p=s.p;if(p.y>2.94||p.x<.82||p.x>4.21||p.z<.58)continue;
   V df=(p-pos)*V(1,0,1);
   if(abs(dot(df,d))>.136)continue;
   p.y=min(p.y,float(pos.y-.118+.98*sat((norm(df)-.401)*4.07)));
  }
 }
 for(int j=0;j<19;j++){
  float f=(j+.5)/19.; V p=stair(f),d=unit((stair(f+.02)-stair(f-.02))*V(1,0,1));
  int id=pts.size();
  box(p-Y*.471,V(.279,.939,.739),col(0x817568)*rr(.84,1.114),.046,0,.133);
  line(p+V(-.108,0,-.322),p+V(-.108,0,.322),.012,col(0xb1a281));
  for(int i=0;i<7;i++)dot3(p+V(r(.098),.014,r(.304)),.016,sakura(.074),2);
  for(auto i=id;i<pts.size();i++){
   auto &s=pts[i];s.p=face(s.p-p,d)+p;s.n=face(s.n,d);s.u=face(s.u,d);s.c=s.c*(.69+.56*sat(s.n.y));
  }
 }
 for(V p:{V(-2.009,0,1.913),V(2.18,0,1.059),V(-3.92,0,-1.861)}){
  p.y=land(p.x,p.z)-.056; lantern(p,.716);
 }
 lantern(V(2.29,.981,3.488),.681);
 lantern(V(3.92,1.677,2.693),.79);
 size_t tor=pts.size();
 V o=stair(.761)-Y*.061;
 for(int s:{1,-1}){
  V p=o+Z*(s*.528);
  pole(p-Y*.644,p+Y*.33,.086,.076,dark);
  pole(p+Y*.298,p+Y*1.396-Z*(s*.054),.073,.061,red);
  box(p+Y*1.394-Z*(s*.054),V(.204,.084,.204),dark);
 }
 box(o+Y*1.11,V(.079,.098,1.55),red);
 box(o+Y*1.456,V(.154,.104,1.827),red);
 box(o+Y*1.291,V(.158,.32,.208),gold);
 for(int j=0;j<22;j++){
  float z=(j-10.5)*.093;
  box(o+V(0,1.535+.113*powf(z,4),z),V(.22,.114,.097),iron,.048);
 }
 for(size_t j=tor;j<pts.size();j++){
   auto rot=[](V v){return V(v.x*(-.242)+v.z*.970,v.y,v.z*(-.242)-v.x*.970);};
   auto &s=pts[j];s.p=rot(s.p-o)*.916+o;s.u=rot(s.u);s.n=rot(s.n);
 }
 for(int i=0;i<257;i++){
  V p(r(5.179),rr(.68,7.32),r(4.19));float a=rr(.01,.036);
  dab(p,rv(),a,a*.53,sakura(.206),7,.965);
 }
 for(int i=0;i<141;i++){
  V p(r(6),rr(.31,6.32),r(4.6));
  dot3(p,rr(.006,.014),col(0xffe29e),6,.91);
 }
}
bool unlit(int m){return m==3||m>=5;}
V key=unit(V(.558,1.1,-.861));
void bake(bool carriage){
 int n=pts.size(),N=36; const int dim=1408;
 vector<vector<float>> shadows(N,vector<float>(n));
 #pragma omp parallel for schedule(dynamic)
 for(int i=0;i<N;i++){
  float h=(i+.5)/26;V L=i>=26?unit(key+polar(i*2.39996)*(.175*sin(i*16))+Y*(.16*cos(i*32))):polar(i*2.39996)*sqrt(1-h*h)+Y*h;
  V right=basis(L),up=cross(L,right);float k=dim/16.f;
  vector<float> depth(dim*dim,-12);
  auto cell=[&](V p){V q=p-Y*3;return (int(dot(q,up)*k+dim*.5)*dim+int(dot(q,right)*k+dim*.5));};
  for(auto &s:pts){
   if((!carriage&&s.part)||unlit(s.m)||s.m==4)continue;
   int z=cell(s.p);float d=dot(s.p,L);
   if(z<dim*9||z>=dim*(dim-9))continue;
   int r=min(7,max(1,int(k*(s.a+s.b)*.47)));
   for(int a=-r;a<=r;a++)for(int b=-r;b<=r;b++){
    int loc=z+a*dim+b;if(a*a+b*b<=r*r+1)depth[loc]=max(depth[loc],d);
   }
  }
  for(int j=0;j<n;j++){
   auto &s=pts[j];if(bool(s.part)!=carriage)continue;int z=cell(s.p);if(z<0||z>=dim*dim)continue;
   float gap=max(0.f,depth[z]-dot(s.p,L)-.022f-.53f*(s.a+s.b));
   float vis=i>=26?sat(1-gap*12):.104+.896*(sat(1-gap*7)+sat(gap*.53)*.27);
   float a=dot(s.n,L);if(s.m==2)a=.394+.59*abs(a);
   shadows[i][j]=vis*sat(.12f+.88f*a);
  }
 }
 int hist[10]={};
 for(int i=0;i<n;i++){
  S s=pts[i];if(bool(s.part)!=carriage)continue;hist[s.m]++;
  V c=s.c;
  float a=0,b=0;
  for(int j=0;j<26;j++)a+=shadows[j][i]/26;
  for(int j=26;j<N;j++)b+=shadows[j][i]/10;
  if(!unlit(s.m)&&s.m!=4){
   V ambient=V(.096,.129,.167)+V(.498,.645,.849)*sqrtf(a);
   V direct=V(.964,.766,.551)*b;
   V lamp;
   for(int j=0;j<int(lights.size());j++){
    if(!carriage && j>=carLightsStart && j<carLightsEnd)continue;
    auto l=lights[j];
    V delta=l.p-s.p;float ds=dot(delta,delta)/l.d;
    if(ds<6)lamp+=l.c*((.217+.783*sat(dot(unit(delta),s.n)))/(1+ds*3.7)*sat(1-ds/6));
   }
   if(s.m==2)direct=direct*(.415+.465*sat((s.p.y-2.83)*.59));
   if(s.m==2&&s.c.x>s.c.y*1.012){
    direct=direct*(.54+.58*sat(.44+.44*s.n.y)*sat((s.p.y-3)*.323));
    ambient=ambient*V(1.153,1.093,.936);
   }
   if(s.m==1)ambient+=V(.224,.162,.139)*sat(s.n.z*.83+s.n.x*.74);
   if(s.p.y<2.9 && s.m==0)direct=direct*.78;
   c=s.c*(ambient+direct)+lamp*(W*.193+s.c*(1.f/166));
   if(s.m==2 && s.c.x>s.c.y*1.02)c+=V(6,0,2);
  }
  if(s.m==8)c=s.c*.782;
  if(s.m==4)c=s.c*V(.48,.592,.732);
  V n=s.n;
  if(abs(norm(n)-1)>.01||abs(norm(s.u)-1)>.01||s.a<=0||s.b<=0){fprintf(stderr,"invalid %d\n",i);abort();}
  n=n/(abs(n.x)+abs(n.y)+abs(n.z));if(n.z<0)n=V((1-abs(n.y))*sign(n.x),(1-abs(n.x))*sign(n.y),n.z);
  u8 x=quant((n.x+1)*127.5),y=quant((n.y+1)*127.5);
  n=unoct(x/127.5f-1,y/127.5f-1);
  V t=basis(n);float angle=atan2(dot(s.u,cross(n,t)),dot(s.u,t));
  auto shortP=[](float f){return (int16_t)round(f*2048);};
  auto quantS=[](float f){return quant((log2(f)+10)*22);};
  Packed pk{shortP(s.p.x),shortP(s.p.y),shortP(s.p.z),quantS(s.a),quantS(s.b),x,y,quant((angle+PI)*255/TAU),(u8)(s.m|(s.part<<4)),quant(c.x),quant(c.y),quant(c.z),quant(s.op*255)};
  baked[i]=pk;
 }

 for(auto a:hist)fprintf(stderr,"%d ",a);fprintf(stderr,"\n");
}
void finish(){
 part=2;
 V base(.22,railY,trackZ);
 // Cabinet shadows, louvres, grab bars, tiny brass destination emblems.
 for(int s:{-1,1}){
  V o=base+Z*(s*.674);
  for(int i=-5;i<=5;i++){
   if(abs(i)==4)continue;
   V p=o+V(.513*i,1.364,0);
   V in=p-Z*(s*.359);
   V panel=col(0xffb852)*rr(.78,1.07);
   plate(in+Y*.059,X*(s*.544),Y*.62,panel,.025,3,.017);
   plate(in+V(0,.238,.009*s),X*(s*.514),Y*.051,col(0xffe2aa),.031,3);
   for(int j:{1,-1}){
    V d=p+V(j*.219,0,.017*s);
    line(d-Y*.245,d+Y*.249,.012,iron,1,.03);
    line(p+V(-.23,.268*j,.011*s),p+V(.23,.268*j,.011*s),.016,iron,1,.03);
    line(p+V(-.23,.291*j,.018*s),p+V(.23,.291*j,.018*s),.009,gold,1,.029);
   }
   if(i%2==0){
    V bar=p+V(.13,0,-s*.156);
    line(bar-Y*.406,bar+Y*.437,.014,col(0x996130),3,.039);
   }
   plate(p+V(.044,-.268,-s*.121),X*(s*.223),Y*.123,col(0x99502c),.025,3);
   V u=p+V(-.082,.016,-s*.118);
   line(u+Y*.072,u+Y*.37,.009,rust,3,.04);
   ring(u+Y*.057,Z,.033,.007,rust,3,15);
  }
  for(int j=0;j<62;j++){
   for(float y:{.565f,.937f})dot3(o+V((j-30.5)*.089,y,.014*s),.007,nickel,1);
  }
  V q=o+V(0,.821,.021*s);
  for(int j:{1,-1}){
   line(q+V(.07*j,.022,.008*s),q+V(.223*j,.022,.008*s),.009,gold,1,.024);
   line(q+V(.07*j,-.011,.008*s),q+V(.183*j,-.011,.008*s),.008,gold,1,.024);
  }
  ring(q,Z,.069,.011,gold);dot3(q,.023,gold,3);
  for(int j=-12;j<=12;j++)if(j%3!=0){
   V p=base+V(j*.234,2.047,r(.48));
   p.y-=.184*(1-sqrtf(1-sq(p.z-trackZ)/.453));
   for(int i=0;i<5;i++)emit(p+V(r(.081),.011,r(.073)),polar(r(3)),Y,.014,.009,sakura(),2);
  }
  for(int j:{1,-1}){
   V p=base+V(3.074*s,.855,.426*j);
   part=12;dot3(p,.037,col(0xfffff0),3);
   dot3(p+X*(s*.029),.021,col(0xfffede),3);part=2;
  }
 }
 part=0;
 // warm bounce on stone and reflected pools of light
 for(V p:{V(-2.402,2.51,2.55),V(-3.43,4.29,1.803),V(3.309,4.89,-1.63)}){
  lights.push_back({p,V(192,87,44),1.96});
 }
 for(int k=0;k<360;k++){
  float x=rr(-1.03,1.07),z=rr(1.89,3.74);
  if(land(x,z)>.14)continue;
  bool warm=abs(x-.81f)<rr(.04,.317);
  emit(V(x,.165+r(.014),z),X,Y,rr(.013,.072),rr(.003,.008),warm?col(0xffae63):col(0x80cece),4,warm?.72:.45);
 }
 for(float x:{-2.741f,-1.328f,.21f,2.061f,3.861f}){
  V q(x,2.574,.635);box(q,V(.264,.079,.153),iron,.035);
  line(q+V(-.083,-.044,.083),q+V(.083,-.044,.083),.018,col(0xffedac),3,.031);
  light(q-Y*.083,.378,.736);
 }
 for(int i=0;i<423;i++){
  float x=r(4.97),z=rr(.528,3.747);if(shape(x,z)>.99||abs(x)<1.257)continue;
  V p=V(x,land(x,z)+.029,z);
  if(p.y<.22||(x>0&&z>1.28&&x<3.79))continue;
  int n=rr(4,10);
  V color=mix(col(0xe65173),col(0xffd7aa),R());
  for(int j=0;j<n;j++){
   float a=j*TAU/n;
   V q=p+polar(a)*R()*.138+Y*rr(.14,.263);
   line(p,q,.005,leaf(q),2);
   if(i%4==0)dot3(q,.024,color,2);
   for(int m=0;m<5;m++){
    V u=polar(a+PI*m)*.052+Y*.061;
    dab(mix(p,q,m/5.f)+u*.401,u,.035,.015,leaf(q)*1.161,2);
   }
  }
 }
}
int main(){
 bridge();carLightsStart=lights.size();train();carLightsEnd=lights.size();assert(!part);cables();fprintf(stderr,"train+bridge %zu\n",pts.size());
 garden();fprintf(stderr,"with ground %zu\n",pts.size());
 plants();finish();fprintf(stderr,"N=%zu\n",pts.size());
 // Keep self-shadow on the vehicle, omit its stationary imprint on the environment.
 baked.resize(pts.size());bake(false);bake(true);
 FILE *out=fopen("valley.bin","wb");assert(out);
 fwrite(baked.data(),sizeof(Packed),baked.size(),out);fclose(out);
}
