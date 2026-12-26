// A human head, written as arithmetic. No mesh, no scan, no photo.
#pragma once
#include "common.h"
static inline float smin(float a,float b,float k){float h=clamp(0.5f+0.5f*(b-a)/k);return mixf(b,a,h)-k*h*(1-h);}
static inline float smax(float a,float b,float k){return -smin(-a,-b,k);}
static inline float ell(V p,V c,V r){V q=p-c;V a={q.x/r.x,q.y/r.y,q.z/r.z};V b={a.x/r.x,a.y/r.y,a.z/r.z};float k0=len(a),k1=len(b);return k0*(k0-1.f)/(k1+1e-6f);}
static inline float sph(V p,V c,float r){return len(p-c)-r;}
static inline float cone(V p,V a,V b,float r1,float r2){V pa=p-a,ba=b-a;float h=clamp(dot(pa,ba)/dot(ba,ba));return len(pa-ba*h)-mixf(r1,r2,h);}
static const V EYE={0.262f,0.055f,0.520f}; static const float EYER=0.150f, LIDR=0.166f;
static inline float headSDF(V q){
 float sx=q.x; V p={fabsf(q.x),q.y,q.z};
 float d=ell(p,{0,.40f,-.14f},{.715f,.74f,.86f});                       // cranium
 d=smin(d,ell(p,{0,.30f,.34f},{.54f,.44f,.36f}),.18f);                   // forehead
 d=smin(d,ell(p,{0,-.22f,.16f},{.545f,.66f,.50f}),.16f);                 // mid face
 d=smin(d,ell(p,{.30f,-.17f,.45f},{.19f,.13f,.15f}),.14f);               // cheekbone
 d=smin(d,cone(p,{.475f,-.37f,.02f},{.10f,-.90f,.42f},.135f,.135f),.17f);   // jaw line
 d=smin(d,ell(p,{0,-.905f,.485f},{.15f,.115f,.12f}),.13f);               // chin
 d=smin(d,ell(p,{0,-.60f,.46f},{.24f,.20f,.17f}),.13f);                  // muzzle
 d=smin(d,cone(p,{0,-.62f,-.22f},{0,-1.75f,-.34f},.35f,.40f),.13f);       // neck
 d=smin(d,cone(p,{.16f,-1.60f,-.22f},{1.15f,-1.98f,-.36f},.22f,.27f),.24f); // shoulders
 d=smin(d,cone(p,{.42f,-.42f,-.16f},{.05f,-1.62f,.05f},.05f,.075f),.10f);  // neck cord
 // sockets, brow
 d=smax(d,-ell(p,{.262f,.075f,.775f},{.215f,.140f,.190f}),.13f);
 d=smin(d,cone(p,{.09f,.215f,.665f},{.42f,.245f,.520f},.045f,.040f),.10f);
 // lids over eyeballs
 d=smin(d,sph(p,EYE,LIDR),.030f);
 // nose
 d=smin(d,cone(p,{0,.17f,.655f},{0,-.215f,.865f},.040f,.062f),.075f);
 d=smin(d,sph(p,{0,-.238f,.868f},.073f),.045f);
 d=smin(d,ell(p,{.088f,-.268f,.775f},{.052f,.050f,.075f}),.035f);
 d=smax(d,-ell(p,{.044f,-.315f,.815f},{.024f,.030f,.038f}),.020f);
 // philtrum and lips
 d=smax(d,-cone(p,{0,-.355f,.715f},{0,-.425f,.720f},.018f,.024f),.035f);
 {float bow=.018f*cosf(clamp(p.x/.2f)*PI*1.6f);
  float up=cone(p,{0,-.462f+bow*.4f,.640f},{.185f,-.497f,.560f},.040f,.012f);
  float lo=cone(p,{0,-.560f,.632f},{.160f,-.512f,.560f},.050f,.014f);
  d=smin(d,up,.030f);d=smin(d,lo,.034f);
  float ln=cone(p,{0,-.506f+bow*.5f,.705f},{.205f,-.502f,.580f},.0075f,.010f);
  d=smax(d,-ln,.020f);}
 d=smax(d,-ell(p,{0,-.700f,.690f},{.13f,.045f,.050f}),.07f);             // under lip
 // ears
 {V c={.690f,.045f,-.12f};V e=rotz(roty(p-c,-.45f),-.12f);
  float o=ell(e,{0,0,0},{.045f,.190f,.115f});float in=ell(e,{.045f,.015f,.012f},{.040f,.140f,.075f});
  d=smin(d,smax(o,-in,.025f),.035f);}
 return d;(void)sx;}
static inline V headN(V p,float e=.004f){float d=headSDF(p);(void)d;
 V a={1,-1,-1},b={-1,-1,1},c={-1,1,-1},g={1,1,1};
 return norm(a*headSDF(p+a*e)+b*headSDF(p+b*e)+c*headSDF(p+c*e)+g*headSDF(p+g*e));}
struct FP{V p,n;float ao,al;}; // position, normal, occlusion, albedo
extern std::vector<FP> FACE;
void loadFace(const char*path,int log2n);
// Open the lids by folding skin back toward the crease.
static const float LIDLINE=-.10f; // elevation of the closed lid line (rad)
static inline float upEdge(float az,float o){float a=clamp(1-(az*az)/(.98f*.98f));return LIDLINE+o*.56f*powf(a,.75f);}
static inline float loEdge(float az,float o){float a=clamp(1-(az*az)/(.98f*.98f));return LIDLINE-o*.24f*powf(a,.9f);}
static inline V openLid(V p,float o){
 V c=EYE;if(p.x<0)c.x=-c.x;V d=p-c;float r=len(d);if(r>LIDR*1.13f||d.z<0)return p;
 float el=asinf(clamp(d.y/r,-1,1)),az=atan2f(d.x,d.z);if(fabsf(az)>.98f)return p;
 float cu=.70f,cl=-.55f;
 if(el>=LIDLINE&&el<cu){float e=upEdge(az,o);el=e+(el-LIDLINE)/(cu-LIDLINE)*(cu-e);}
 else if(el<LIDLINE&&el>cl){float e=loEdge(az,o);el=e+(el-LIDLINE)/(cl-LIDLINE)*(cl-e);}
 return c+V{sinf(az)*cosf(el),sinf(el),cosf(az)*cosf(el)}*r;}
