#pragma once
#include "head.h"
// ===== 1. HYPERCUBE: 2^n points are exactly the corners of an n-cube =====
struct V4{float x,y,z,w;};
static inline V4 operator+(V4 a,V4 b){return{a.x+b.x,a.y+b.y,a.z+b.z,a.w+b.w};}
static inline V4 operator*(V4 a,float s){return{a.x*s,a.y*s,a.z*s,a.w*s};}
struct CubeState{int D;float sizen;V4 c[32];float len_[32];std::vector<V4> lo,hi;};
static inline float outBack(float x){x=clamp(x);float c=1.25f;float y=x-1;return 1+(c+1)*y*y*y+c*y*y;}
static inline void cubeState(double t,CubeState&S){
 double n=nOf(t);int D=std::min((int)floor(n+1e-6),24);S.D=D;float N=std::max(1.0,n);
 float pet=ss(3.9f,6.4f,(float)n);
 float sc=mixf(1.f,3.15f/powf(N,.80f),ss(2.6f,6.f,(float)n));
 float a1=.55f*(float)std::max(0.0,t-tOf(4))+.0f, a2=.31f*(float)std::max(0.0,t-tOf(4)), a3=.23f*(float)std::max(0.0,t-tOf(5));
 for(int k=0;k<D;k++){
  double tk=tOf(k+1),dt=tOf(k+2)-tk;float g=outBack((t-tk)/(.62*dt));
  V4 can={0,0,0,0};if(k==0)can.x=1;else if(k==1)can.y=1;else if(k==2)can.z=1;else if(k==3)can.w=1;
  float th=PI*k/N+.06f*(float)(t-10);
  V4 pe={cosf(th),sinf(th),.48f*sinf(2.f*th+.7f+.17f*(float)t),.34f*(1-.86f*ss(7.5f,11.f,(float)n))*cosf(3.f*th+.21f*(float)t)};
  V4 c=can*(1-pet)+pe*pet;
  auto rot=[](float&a,float&b,float an){float q=cosf(an),s=sinf(an),x=a*q-b*s;b=a*s+b*q;a=x;};
  float q1=(float)t-16.f;rot(c.x,c.w,a1*(1-pet)+.42f*sinf(.55f*q1)*pet);rot(c.z,c.w,a2*(1-pet)+.55f*sinf(.41f*q1+1.f)*pet);rot(c.y,c.z,a3*.5f*(1-pet)+.38f*sinf(.47f*q1)*pet);
  S.c[k]=c*(g*sc);S.len_[k]=sqrtf(c.x*c.x+c.y*c.y+c.z*c.z+.5f*c.w*c.w)*fabsf(g)*sc;
 }
 int nl=std::min(D,12),nh=D-nl;S.lo.assign(1u<<nl,V4{0,0,0,0});S.hi.assign(1u<<nh,V4{0,0,0,0});
 for(u32 i=0;i<(1u<<nl);i++)for(int k=0;k<nl;k++)S.lo[i]=S.lo[i]+S.c[k]*((i>>k&1)?1.f:-1.f);
 for(u32 i=0;i<(1u<<nh);i++)for(int k=0;k<nh;k++)S.hi[i]=S.hi[i]+S.c[12+k]*((i>>k&1)?1.f:-1.f);
}
static inline V4 vtx(const CubeState&S,u32 i){return S.lo[i&(S.lo.size()-1)]+S.hi[S.hi.size()>1?(i>>12)&(S.hi.size()-1):0];}
static inline V persp4(V4 p){float d=std::max(.75f,3.1f-p.w);float s=3.1f/d;return{p.x*s,p.y*s,p.z*s};}
static inline V dimCol(int k){static const V c[12]={{1,.93f,.84f},{1,.93f,.84f},{1,.93f,.84f},{1.7f,.40f,.08f},{.22f,.70f,1.6f},{1.6f,.85f,.20f},{1.8f,.13f,.06f},{.16f,1.1f,1.1f},{1,.93f,.84f},{1.2f,.42f,.16f},{.42f,.66f,1.15f},{1.1f,.8f,.5f}};return c[k%12];}
static inline V swirl(V p,float t){ // cheap divergence-light turbulence
 V a={sinf(2.1f*p.y+1.3f*t)+.5f*sinf(4.7f*p.z-t),sinf(2.3f*p.z-1.1f*t)+.5f*sinf(5.1f*p.x+1.7f*t),sinf(1.9f*p.x+.9f*t)+.5f*sinf(4.3f*p.y-1.2f*t)};return a;}

// ===== 2. HEAD =====
struct Light{float key,rim,ember,face;}; 
static inline V shade(V n,V p,float ao,float al,V v,const Light&L){
 static const V K=norm({-.50f,.78f,.42f}),R1=norm({.92f,.18f,-.42f}),R2=norm({-.95f,.05f,-.45f});
 float k=clamp((dot(n,K)+.10f)/1.10f);k*=k*k;
 float a=ao*ao;float ndv=clamp(dot(n,v));float fr=powf(1-ndv,2.4f);
 float r1=clamp(dot(n,R1)+.15f)*(.35f+1.5f*fr),r2=clamp(dot(n,R2)+.05f)*(.2f+1.1f*fr);
 V h=norm(K+v);float sp=powf(clamp(dot(n,h)),26.f)*.55f;
 V c=V{.80f,.86f,.98f}*(k*L.key*(.25f+.75f*ao)*al)+V{.9f,.95f,1.f}*(sp*L.key*a);
 c=c+V{1.35f,.42f,.13f}*(r1*L.rim*(.4f+.6f*ao))+V{.30f,.50f,.85f}*(r2*L.rim*.55f*(.4f+.6f*ao));
 // eyes light the sockets when they burn
 for(int s=-1;s<=1;s+=2){V e={EYE.x*s,EYE.y,EYE.z+.30f};V d=e-p;float q=dot(d,d);c=c+V{1.3f,.36f,.08f}*(L.ember*L.face*.022f/(q+.03f)*clamp(dot(n,norm(d))*.7f+.3f)*ao);}
 return c;}
struct Dep{int w,h;std::vector<float>z;void init(){w=W/2;h=H/2;z.assign((size_t)w*h,1e30f);}
 void put(const Cam&C,V p){V d=p-C.o;float q=dot(d,C.f);if(q<=0)return;int x=(dot(d,C.r)*C.F/q+W*.5f)*.5f,y=(-dot(d,C.u)*C.F/q+H*.5f)*.5f;if(x<0||y<0||x>=w||y>=h)return;float&o=z[(size_t)y*w+x];if(q<o)o=q;}
 void spread(){std::vector<float>t=z;for(int y=1;y<h-1;y++)for(int x=1;x<w-1;x++){float m=t[y*w+x];m=std::min(m,std::min(std::min(t[y*w+x-1],t[y*w+x+1]),std::min(t[(y-1)*w+x],t[(y+1)*w+x])));z[y*w+x]=m;}}
 bool vis(const Cam&C,V p,float bias)const{V d=p-C.o;float q=dot(d,C.f);int x=(dot(d,C.r)*C.F/q+W*.5f)*.5f,y=(-dot(d,C.u)*C.F/q+H*.5f)*.5f;if(x<0||y<0||x>=w||y>=h)return true;return q<z[(size_t)y*w+x]+bias;}};
struct Inst{V o;float s,yaw,pit,open,gain;V tint;int mask=0;float bias=.012f;};
extern float HEADAREA;
// Throw `ns` samples at one head. Radiance stays constant whatever the count or size.
static const float IRI=.086f,PUP=.046f;
static inline void drawHead(const Inst&I,const Cam&C,u64 ns,Rng&g,Buf&B,const Light&L,float eMax,u32 limit,const Dep*Z=nullptr,Dep*ZW=nullptr){const float skinK=1.f,eyeK=1.f;
 V rel=I.o-C.o;float z0=dot(rel,C.f);if(z0<=0)return;
 float cy=cosf(I.yaw),sy=sinf(I.yaw),cp=cosf(I.pit),sp=sinf(I.pit);
 auto rot=[&](V p){p.z+=.15f;V q={p.x,cp*p.y-sp*p.z,sp*p.y+cp*p.z};V r={cy*q.x+sy*q.z,q.y,-sy*q.x+cy*q.z};r.z-=.15f;return r;};
 u64 nsk=ns*.86+.5,ney=(ns-nsk);if(ns<12){nsk=0;for(u64 i=0;i<ns;i++)if(g.f()<.86f)nsk++;ney=ns-nsk;}
 float px=C.F*C.F*I.s*I.s;
 if(skinK>0){float per=HEADAREA/(ns*.86f)*px*I.gain*skinK;u32 idx=0;
 for(u64 i=0;i<nsk;i++){if((i&63)==0)idx=g.u();u32 j=(idx+(u32)(i&63))%limit;const FP&f=FACE[j];if(I.mask&&f.p.y<-1.06f)continue;
  V p=f.p;if(p.z>.45f&&fabsf(p.y-.05f)<.2f)p=openLid(p,I.open);
  V q=rot(p),n=rot(f.n)-rot({0,0,0});
  V w=I.o+q*I.s;V v=norm(C.o-w);float nv=dot(n,v);if(nv<=0)continue;
  if(ZW){ZW->put(C,w);continue;}if(Z&&!Z->vis(C,w,I.bias*I.s+.003f*C.zf))continue;
  float x,y,z;if(!C.proj(w,g,x,y,z))continue;if(x<0||y<0||x>=W||y>=H)continue;
  V c=shade(n,p,f.ao,f.al,v,L)*I.tint*std::min(eMax,per/(z*z)*nv);B.add((int)x,(int)y,c.x,c.y,c.z);}}
 if(I.open>.02f&&eyeK>0){ // eyeballs: dim wet sclera, burning iris, empty pupil
  float A=2*PI*EYER*EYER*2*.5f;float per=A/(ns*.14f)*px*I.gain*eyeK;
  for(u64 i=0;i<ney;i++){float side=(g.u()&1)?1.f:-1.f;float cz=.5f+.5f*g.f(),ph=g.f()*6.2831853f;float szz=sqrtf(1-cz*cz);
   V d={szz*cosf(ph),szz*sinf(ph),cz};float el=asinf(d.y),az=atan2f(d.x,d.z);
   if(fabsf(az)>.97f||el>upEdge(az,I.open)||el<loEdge(az,I.open))continue;
   float r=szz*EYER;V c;
   if(r<PUP)continue;
   if(r<IRI){float q=(r-PUP)/(IRI-PUP);float fib=.55f+.45f*sinf(ph*61.f+3.f*sinf(ph*7.f)+q*3.f)*sinf(ph*23.f+q*5.f);
     float rim=expf(-q*q*26.f)*2.6f;c=V{3.6f,1.02f,.20f}*(L.ember*(fib*(1.05f-.75f*q)*.8f+rim));c=c*(1-.8f*ss(.78f,1.f,q));}
   else{float sh=ss(0,.34f,upEdge(az,I.open)-el);c=V{.40f,.42f,.47f}*(L.key*(.06f+.32f*sh)*(1-.6f*fabsf(az)));c=c+V{.9f,.25f,.05f}*(L.ember*.10f*expf(-(r-IRI)*50.f));}
   V p=V{EYE.x*side,EYE.y,EYE.z}+d*EYER;V w=I.o+rot(p)*I.s;V v=norm(C.o-w);float nv=clamp(dot(d,v));if(ZW)continue;if(Z&&!Z->vis(C,w,.010f*I.s+.002f*C.zf))continue;
   float x,y,z;if(!C.proj(w,g,x,y,z))continue;c=c*I.tint*std::min(eMax,per/(z*z)*nv);B.add((int)x,(int)y,c.x,c.y,c.z);}
 }}
