#pragma once
#include <cstdio>
#include <cmath>
#include <cstdlib>
#include <cstdint>
#include <vector>
#include <algorithm>
#include <string>
#include <cassert>
using namespace std;
using u8=unsigned char;
const float PI=M_PI,TAU=PI*2;
struct V {
 float x=0,y=0,z=0;
 V()=default;
 V(float a,float b,float c):x(a),y(b),z(c){}
 V operator-()const{return {-x,-y,-z};}
 V operator+(V b)const{return {x+b.x,y+b.y,z+b.z};}
 V operator-(V b)const{return {x-b.x,y-b.y,z-b.z};}
 V operator*(V b)const{return {x*b.x,y*b.y,z*b.z};}
 V operator*(float f)const{return {x*f,y*f,z*f};}
 V operator/(float f)const{return *this*(1/f);}
 V & operator+=(V b){return *this=*this+b;}
};
const V X(1,0,0),Y(0,1,0),Z(0,0,1),W(1,1,1),O;
float dot(V a,V b){return a.x*b.x+a.y*b.y+a.z*b.z;}
V cross(V a,V b){return V(a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x);}
float norm(V a){return sqrtf(dot(a,a));}
V unit(V a){return a/max(1e-10f,norm(a));}
float sat(float u){return min(1.f,max(0.f,u));}
float sq(float f){return f*f;}
V mix(V a,V b,float k){return a+(b-a)*k;}
V basis(V n){return unit(cross(fabs(n.y)<.95?Y:Z,n));}
float sign(float a){return a<0?-1:1;}
V unoct(float a,float b){V n(a,b,1-abs(a)-abs(b));if(n.z<0)n=V((1-abs(b))*sign(a),(1-abs(a))*sign(b),n.z);return unit(n);}
float thickness(int mat){return mat==2||mat==7?.66f:mat==5||mat==6?1.f:.32f;}
// Tags: surface, metal, leaves, lamp, river, halo, mote, petal, spray, glass
struct Packed {int16_t x,y,z; u8 sx,sy,nx,ny,theta,mat,r,g,b,a;};
static_assert(sizeof(Packed)==16);
u8 quant(float f){return u8(min(255,max(0,int(roundf(f)))));}
