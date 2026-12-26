// Shared maths, camera, stochastic splatting and the film's one clock.
#pragma once
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstdint>
#include <cstring>
#include <vector>
#include <string>
#include <thread>
#include <algorithm>
#include <functional>
#include <map>
#include <mutex>
typedef uint32_t u32; typedef uint64_t u64;
struct V{float x,y,z;};
static inline V operator+(V a,V b){return{a.x+b.x,a.y+b.y,a.z+b.z};}
static inline V operator-(V a,V b){return{a.x-b.x,a.y-b.y,a.z-b.z};}
static inline V operator*(V a,float s){return{a.x*s,a.y*s,a.z*s};}
static inline V operator*(V a,V b){return{a.x*b.x,a.y*b.y,a.z*b.z};}
static inline float dot(V a,V b){return a.x*b.x+a.y*b.y+a.z*b.z;}
static inline V cross(V a,V b){return{a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
static inline float len(V a){return sqrtf(dot(a,a));}
static inline V norm(V a){return a*(1.f/(len(a)+1e-12f));}
static inline V mix(V a,V b,float t){return a+(b-a)*t;}
static inline float mixf(float a,float b,float t){return a+(b-a)*t;}
static inline float clamp(float x,float a=0,float b=1){return x<a?a:x>b?b:x;}
static inline float ss(float a,float b,float x){x=clamp((x-a)/(b-a));return x*x*(3-2*x);}
static inline V rotx(V p,float a){float c=cosf(a),s=sinf(a);return{p.x,c*p.y-s*p.z,s*p.y+c*p.z};}
static inline V roty(V p,float a){float c=cosf(a),s=sinf(a);return{c*p.x+s*p.z,p.y,-s*p.x+c*p.z};}
static inline V rotz(V p,float a){float c=cosf(a),s=sinf(a);return{c*p.x-s*p.y,s*p.x+c*p.y,p.z};}
static const float PI=3.14159265358979f;
struct Rng{u64 s;Rng(u64 a){s=a*0x9E3779B97F4A7C15ull+0x1234567;for(int i=0;i<4;i++)next();}
 inline u64 next(){s^=s<<13;s^=s>>7;s^=s<<17;return s*0x2545F4914F6CDD1Dull;}
 inline u32 u(){return next()>>32;}
 inline float f(){return (next()>>40)*(1.f/16777216.f);}
 inline float g(){return (f()+f()+f()+f()-2.f)*1.732f;}};
static inline u32 hsh(u32 x){x^=x>>16;x*=0x7feb352d;x^=x>>15;x*=0x846ca68b;x^=x>>16;return x;}
static inline float hf(u32 x){return (hsh(x)>>8)*(1.f/16777216.f);}

// ---- the clock: n doublings have happened at time t; n -> infinity as t -> TC
static const double T0=3.0,TC=44.0,SPAN=41.0,RR=0.9434;
static const double DUR=60.0;
static inline double nOf(double t){ if(t<=T0)return 0; double r=(TC-t)/SPAN; if(r<1e-9)r=1e-9; return log(r)/log(RR);}
static inline double tOf(double n){return TC-SPAN*pow(RR,n);}

extern int W,H,NT; extern float RS; // RS: resolution scale vs 1080p
struct Buf{std::vector<float>d;Buf():d((size_t)W*H*3,0.f){}
 inline void add(int x,int y,float r,float g,float b){if((unsigned)x>=(unsigned)W||(unsigned)y>=(unsigned)H)return;float*p=&d[((size_t)y*W+x)*3];p[0]+=r;p[1]+=g;p[2]+=b;}};
struct Cam{V o,r,u,f;float F,zf,ap;
 // look from o to target with roll; F = focal length in px at current res
 void look(V o_,V tgt,float roll,float fov){o=o_;f=norm(tgt-o);V up={sinf(roll),cosf(roll),0};r=norm(cross(f,up));u=cross(r,f);F=0.5f*H/tanf(fov*0.5f);zf=len(tgt-o);ap=0;}
 inline bool proj(V p,Rng&g,float&x,float&y,float&z)const{V d=p-o;z=dot(d,f);if(z<1e-4f*zf)return false;float iz=F/z;x=dot(d,r)*iz;y=-dot(d,u)*iz;
  float coc=ap*F*fabsf(1.f/zf-1.f/z);float a=g.f()*6.2831853f,q=sqrtf(g.f());float rr=coc*q;
  x+=W*0.5f+rr*cosf(a)+(g.f()+g.f()-1.f)*0.75f;y+=H*0.5f+rr*sinf(a)+(g.f()+g.f()-1.f)*0.75f;return true;}
};
void par(int n,const std::function<void(int,int)>&f); // f(job,thread)
