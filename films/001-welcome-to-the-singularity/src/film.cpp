#include "scenes.h"
#include "eye.h"
int W=1920,H=1080,NT=4;float RS=1;std::vector<FP>FACE;float HEADAREA=6.f;
void par(int n,const std::function<void(int,int)>&f){std::vector<std::thread>v;std::vector<int>nx(1,0);std::mutex*mu=new std::mutex;
 for(int k=0;k<NT;k++)v.emplace_back([&,k]{for(;;){int j;{std::lock_guard<std::mutex>l(*mu);j=nx[0]++;}if(j>=n)return;f(j,k);}});for(auto&x:v)x.join();delete mu;}

// ---- head point cloud: rejection-sample a thin band around the zero level set, then project
void loadFace(const char*path,int lg){u32 N=1u<<lg;FACE.resize(N);FILE*f=fopen(path,"rb");
 if(f){size_t r=fread(&HEADAREA,4,1,f);r+=fread(FACE.data(),sizeof(FP),N,f);fclose(f);if(r==N+1)return;}
 const V lo={-1.3f,-1.75f,-1.15f},hi={1.3f,1.2f,1.15f};const int G=72;std::vector<u32>cells;V cs={(hi.x-lo.x)/G,(hi.y-lo.y)/G,(hi.z-lo.z)/G};float R=len(cs)*.62f;
 for(int k=0;k<G;k++)for(int j=0;j<G;j++)for(int i=0;i<G;i++){V p=lo+V{(i+.5f)*cs.x,(j+.5f)*cs.y,(k+.5f)*cs.z};if(fabsf(headSDF(p))<R+.02f)cells.push_back(i+G*(j+G*k));}
 const float band=.010f;std::vector<u64>tries(256,0);
 par(256,[&](int job,int){Rng g(job+77);u32 a=(u64)N*job/256,b=(u64)N*(job+1)/256;u64 tr=0;
  for(u32 i=a;i<b;){tr++;u32 c=cells[g.u()%cells.size()];V p=lo+V{(c%G+g.f())*cs.x,(c/G%G+g.f())*cs.y,(c/(G*G)+g.f())*cs.z};
   float d=headSDF(p);if(fabsf(d)>band*1.6f)continue;V n=headN(p);float gr=(headSDF(p+n*.004f)-headSDF(p-n*.004f))/.008f;gr=std::max(.3f,gr);if(fabsf(d)/gr>band)continue;
   p=p-n*(d/gr);p=p-n*headSDF(p);n=headN(p);
   float ao=0,w=1,ws=0;for(int s=1;s<=5;s++){float h=.035f*s*s*.55f+.01f;ao+=w*clamp(headSDF(p+n*h)/h);ws+=w;w*=.8f;}ao/=ws;
   float al=1;float ax=fabsf(p.x);
   {float bl=.262f+.028f*sinf(clamp((ax-.08f)/.40f)*PI*.62f);float br=(1-ss(.018f,.040f,fabsf(p.y-bl+.02f)))*ss(.07f,.12f,ax)*(1-ss(.40f,.47f,ax))*(p.z>.3f);al*=1-.72f*br;} // brows
   if(p.z>.5f&&ax<.20f&&p.y<-.44f&&p.y>-.60f)al*=.72f; // lips
   {V c=EYE;V q={ax,p.y,p.z};V dd=q-c;float r=len(dd);if(r<LIDR*1.1f&&dd.z>0){float el=asinf(dd.y/r);al*=1-.75f*expf(-powf((el-LIDLINE)/.05f,2));}} // lash line
   al*=.9f+.2f*hf(i*3+1);
   FACE[i]={p,n,ao,al};i++;}
  tries[job]=tr;});
 u64 T=0;for(auto x:tries)T+=x;double vol=(double)cells.size()*cs.x*cs.y*cs.z*N/T;HEADAREA=vol/(2*band);
 f=fopen(path,"wb");fwrite(&HEADAREA,4,1,f);fwrite(FACE.data(),sizeof(FP),N,f);fclose(f);fprintf(stderr,"area %f cells %zu\n",HEADAREA,cells.size());}

// ---- text masks rendered by tools/text.py
struct Img{int w,h;std::vector<float>a;};std::map<std::string,Img>TXT;
void loadText(const char*p){FILE*f=fopen(p,"rb");if(!f){fprintf(stderr,"no text\n");return;}int n;if(fread(&n,4,1,f)!=1)return;for(int i=0;i<n;i++){char k[64];int w,h;if(fread(k,64,1,f)!=1||fread(&w,4,1,f)!=1||fread(&h,4,1,f)!=1)return;std::vector<unsigned char>b(w*h);if(fread(b.data(),1,w*h,f)!=(size_t)w*h)return;Img m{w,h,{}};m.a.resize(w*h);for(int j=0;j<w*h;j++)m.a[j]=b[j]/255.f;TXT[k]=m;}fclose(f);}
void stamp(std::vector<float>&M,const std::string&k,float cx,float cy,float a,float sc=.5f){ // centre in 1080p px; masks are drawn at 2x
 auto it=TXT.find(k);if(it==TXT.end()||a<=0)return;Img&m=it->second;float s=sc*RS;int x0=cx*RS-m.w*s/2,x1=x0+m.w*s+1,y0=cy*RS-m.h*s/2,y1=y0+m.h*s+1;
 int ns=std::max(2,(int)ceilf(1/s));for(int y=std::max(0,y0);y<std::min(H,y1);y++)for(int x=std::max(0,x0);x<std::min(W,x1);x++){float v=0;for(int j=0;j<ns;j++)for(int i=0;i<ns;i++){int u=((x-(cx*RS-m.w*s/2))+(i+.5f)/ns)/s,w=((y-(cy*RS-m.h*s/2))+(j+.5f)/ns)/s;if(u>=0&&w>=0&&u<m.w&&w<m.h)v+=m.a[w*m.w+u];}
  float&o=M[(size_t)y*W+x];o=std::max(o,v/(ns*ns)*a);}}
std::string pow2(int n){std::string s="1";for(int i=0;i<n;i++){int c=0;for(int j=s.size()-1;j>=0;j--){int d=(s[j]-'0')*2+c;s[j]='0'+d%10;c=d/10;}if(c)s.insert(s.begin(),'0'+c);}return s;}

const double tCubeOut=24.4,tMorph1=28.6; // cube -> face
const double tDro=32.6;const float RHO=32.f;static const float NCYC=10.f;
double droS(double t){double n0=nOf(tDro),n=nOf(t);double x=n-n0;double e=x<3?x*x*x/27*1.5*(1)+0:0;if(x<3){double u=x/3;e=3*(u*u*u-.5*u*u*u*u);}else e=x-1.5;return e/NCYC;}
static const V PUPIL={EYE.x,EYE.y,EYE.z+EYER+.004f};
struct Mini{V p,n;float m,yaw,pit,sh;V tint;};std::vector<Mini>MINI;
void initMini(){Rng g(5);std::vector<V>acc;std::map<u64,std::vector<int>>grid;
 for(int pass=0;pass<3;pass++){float m=pass==0?1.f:pass==1?.62f:.36f;int tries=pass==0?60000:pass==1?160000:300000;float rad=m*1.50f/RHO;
  for(int i=0;i<tries;i++){const FP&f=FACE[g.u()%FACE.size()];if(f.n.z<-.1f||f.p.y<-1.7f)continue;V p=openLid(f.p,1.f);V e=EYE;if(p.x<0)e.x=-e.x;
   bool ok=true;int cx=floorf(p.x*10),cy=floorf(p.y*10),cz=floorf(p.z*10);
   for(int a=-1;a<=1&&ok;a++)for(int b=-1;b<=1&&ok;b++)for(int c=-1;c<=1&&ok;c++){auto it=grid.find((u64)(cx+a+100)*1000000+(cy+b+100)*1000+(cz+c+100));if(it==grid.end())continue;for(int j:it->second){V dq=MINI[j].p-p;dq.y*=.72f;if(len(dq)<(MINI[j].m*1.50f/RHO+rad)*.5f){ok=false;break;}}}
   if(!ok)continue;Mini M{p,f.n,m,(g.f()-.5f)*2.6f,(g.f()-.5f)*.7f,0,{1,1,1}};float w=g.f();M.tint=mix({.86f,.93f,1.1f},{1.1f,.95f,.82f},w);M.sh=f.ao*f.al;MINI.push_back(M);grid[(u64)(cx+100)*1000000+(cy+100)*1000+(cz+100)].push_back(MINI.size()-1);}}
 fprintf(stderr,"minis %zu\n",MINI.size());}

struct Q{float exposure=1,bloom=1,ca=1,vig=1;};
// colour a corner by how many of its bits are set: cold for few, hot for many
static inline V vcol(u32 i,int D,double n){V w={1.f,.94f,.86f};float k=ss(8.f,11.5f,(float)n);if(k<=0)return w;float q=(__builtin_popcount(i)-.5f*D)/(.5f*sqrtf(D))*.85f;q=clamp(q,-1,1);V c=q<0?mix({1.f,.88f,.76f},{.07f,.42f,1.9f},-q):mix({1.f,.88f,.76f},{2.3f,.26f,.03f},q);return mix(w,c,k);}
double SPQ=1; // sample quality multiplier

void sceneCube(double t,double dt,std::vector<Buf>&B,int fr){
 const int SUB=32;static CubeState S[SUB];Cam C[SUB];
 par(SUB,[&](int k,int){double tt=t+dt*(k+.5)/SUB;cubeState(tt,S[k]);
  float a=.10f*(tt-7)+.42f,b=.33f*sinf(.21f*(tt-3));float n=nOf(tt);
  float fr0=ss(4.2f,7.5f,n);a=mixf(a,.30f*sinf(.42f*(tt-16.5f)),fr0);b=mixf(b,.20f*sinf(.33f*(tt-15.f)),fr0);float m=ss(tCubeOut,tMorph1,tt);a=mixf(a,0,ss(tCubeOut,tMorph1-1.0,tt));b=mixf(b*ss(2.0f,3.4f,n)+.0f,0,ss(tCubeOut,tMorph1-1.0,tt));a*=mixf(ss(1.6f,3.2f,n),1,0);
  float D=mixf(mixf(6.6f,7.9f,ss(2.2f,3.4f,n)),4.4f,ss(5.f,17.f,n))-.55f*sinf(PI*clamp((n-4)/9))*1.6f;
  float sway=.02f*sinf(tt*.7f);V o={D*sinf(a)*cosf(b),D*sinf(b)+sway*m*0,D*cosf(a)*cosf(b)};
  {float lift=.16f*(1-m)*ss(2.f,3.4f,n)*(1-ss(9,13,n));o.y-=lift;C[k].look(o,{0,-lift,0},.05f*sinf(tt*.3f)*(1-m),40*PI/180);C[k].ap=mixf(.035f,.10f,ss(3,8,n))*(1-.75f*m);C[k].zf=D-.25f*m;}});
 double n=nOf(t);int D=S[0].D;u32 NV=1u<<D;float px2=RS*RS;
 float edgeB=(D>=1)?(1.15f-.62f*ss(9.5f,12.5f,n))/powf(std::max(1,D),.35f)/powf((float)std::max(1.0,D*pow(2,D-1)/32.0),.56f):0;edgeB*=1-ss(13.2f,15.6f,n);
 double nE=D*pow(2,std::max(0,D-1));
 u64 NS=(u64)(SPQ*1e6*(D<1?0:mixf(6,34,ss(3,11,n))));if(edgeB<=0)NS=0;
 const int J=192;
 float mor0=tCubeOut;
 par(J,[&](int j,int th){Rng g(fr*7919ull+j*131+1);Buf&b=B[th];
  for(u64 i=0;i<NS/J;i++){u32 r=g.u();int k=r&(SUB-1);const CubeState&s=S[k];int d=(int)((r>>8)%D);if(d>=s.D)continue;u32 v=g.u()&(NV-1);v&=~(1u<<d);
   V4 a=vtx(s,v);float u=g.f();a=a+s.c[d]*(2*u);V p=persp4(a);float x,y,z;if(!C[k].proj(p,g,x,y,z))continue;
   float ph=hf(v*31+d*977);float w=u+ph-(float)t*.55f;w=w-floorf(w)-.5f;float pu=.42f+2.6f*expf(-w*w*90.f)*ss(2,4,n);
   float e=edgeB*pu*2.f*s.len_[d]*C[k].F/z*nE/NS*1.7f*RS;V c=dimCol(d)*std::min(e,.6f);b.add((int)x,(int)y,c.x,c.y,c.z);}
 });
 // corners: every one of the 2^n points really is drawn
 float m=0;(void)m;u64 per=std::max<u64>(1,(u64)(SPQ*4e6/NV));u64 tot=(u64)NV*per;
 float vE=(2600.f/powf((float)NV,.72f))*px2;float big=n<4?1.f:powf(.86f,n-4);
 float shimmer=1;
 Light L{1.35f,.9f,0,1};
 float fin=ss(.7f,2.4f,t);
 par(J,[&](int j,int th){Rng g(fr*104729ull+j*337+9);Buf&b=B[th];u64 i0=tot*j/J,i1=tot*(j+1)/J;
  for(u64 q=i0;q<i1;q++){u32 i=(u32)(q/per);int k=g.u()&(SUB-1);const CubeState&s=S[k];V p=persp4(vtx(s,i));
   float x,y,z;V c;
   float st=hf(i*7+3);float tt=t;float mo=ss(mor0+st*1.5f,mor0+st*1.5f+2.6f,tt);
   if(mo<=0){float r2=g.f();float sg=(r2<.55f?.010f:r2<mixf(.85f,.99f,ss(6,9,n))?.018f:.05f)*big*(n<1?1.25f:1);p=p+V{g.g(),g.g(),g.g()}*sg;if(!C[k].proj(p,g,x,y,z))continue;
    float e=vE/per*fin*(1+.35f*ss(9,11,n)-.15f*ss(11.5,14,n));c=vcol(i,D,n)*e;}
   else{const FP&f=FACE[i];V tg=f.p;V sw=swirl(p*.8f,tt*.5f);float bell=mo*(1-mo)*4;V w=mix(p,tg,mo)+sw*(bell*.34f);
    if(mo<1)w=w+V{g.g(),g.g(),g.g()}*(.010f*(1-mo)*big);
    if(!C[k].proj(w,g,x,y,z))continue;V v=norm(C[k].o-w);float nv=dot(f.n,v);float a=ss(.75f,1.f,mo);
    V c0=mix(vcol(i,D,n),V{1.3f,.50f,.18f},bell*.45f)*(vE/per*.85f);
    V c1={0,0,0};if(nv>0){float en=HEADAREA/tot*C[k].F*C[k].F/(z*z)*nv;c1=shade(f.n,f.p,f.ao,f.al,v,L)*std::min(en,90.f*px2);}
    c=c0*(1-a)+c1*a;}
   b.add((int)x,(int)y,c.x*shimmer,c.y*shimmer,c.z*shimmer);}
 });}

float faceYaw(double t){return 0.62f*(1-ss(28.2,31.0,t));}
void sceneFace(double t,double dt,std::vector<Buf>&B,int fr){
 double n=nOf(t);int D=floor(n);Cam C;double s=droS(t);(void)s;
 V o={0,0,4.4f};o.z-=.25f*ss(28,tDro,t);
 float op=1.f*ss(tOf(20)-.02,tOf(20)+.16,t);
 u64 N=(u64)(SPQ*34e6);Light L{1.35f,.9f,1.15f*op,1};
 C.look(o,{0,0,0},0,40*PI/180);C.ap=.028f;C.zf=o.z-.55f;
 // true population of the cloud, each split drifting from its parent
 u32 lim=(u32)std::min<double>(pow(2,std::min(D,22)),FACE.size());
 Inst I{{0,0,0},1,0,0,op,1.f/256,{1,1,1}};
 par(256,[&](int j,int th){Rng g(fr*611953ull+j*337+9);drawHead(I,C,N/256,g,B[th],L,90*RS*RS,lim);});}

void sceneDroste(double t,double dt,std::vector<Buf>&B,int fr){
 const int SUB=t<40?16:64;double s0=droS(t);double s1=droS(std::min(TC-1e-3,t+dt));int base=(int)floor(s0);
 V F=PUPIL*(RHO/(RHO-1));V X0={0,0,4.15f};
 float in1=ss(tDro+.1,tDro+1.6,t);double n=nOf(t);
 float hot=ss(41.0,43.9,t);
 Light L{1.35f,.75f,1.15f+1.1f*hot,1};
 u64 N=(u64)(SPQ*40e6);const int J=256;
 float turn=1-ss(35.6,37.6,t);
 struct Job{Inst I;float w;int kind;}; 
 std::vector<std::vector<Job>>lists(SUB);std::vector<std::vector<float>>cdf(SUB);std::vector<Cam>CS(SUB);
 par(SUB,[&](int k,int){double s=s0+(s1-s0)*(k+.5)/SUB-base;Cam&C=CS[k];
  int extra=(int)floor(s);s-=extra; // crossing a cycle inside one shutter is the same picture
  float z=powf(RHO,s);V o=F+(X0-F)*z;float roll=.0f+.5f*hot*hot*(float)sin(6.28*(s0+0.1));
  C.look(o,o+V{0,0,-1},roll,40*PI/180);C.zf=(X0.z-.55f)*z;C.ap=.028f*z*(1+1.5f*0);
  auto&v=lists[k];float hw=.5f*W,hh=.5f*H;
  for(int Lv=0;Lv<4;Lv++){float sc=powf(RHO,Lv);V ce=F*(1-sc);float vis=(base+extra+Lv)==0?1.f:(base+extra+Lv)==1?in1:1.f;if(base+extra==0&&Lv>=2)vis*=ss(.55f,.95f,(float)s);if(vis<=0)continue;
   float zc=dot(ce-C.o,C.f);float pxs=C.F*sc/std::max(.2f*z,zc);
   float full=pxs*pxs*4.0f;
   if(Lv==0){Job jb{{ce,sc,0,0,1,1,{1,1,1},0,.06f},std::min(full,(float)W*H*1.3f),0};if(pxs>.4f)v.push_back(jb);continue;}
   float mpx=pxs/RHO; // size of a tile face
   if(mpx>.8f){V q=ce+V{-PUPIL.x,PUPIL.y,PUPIL.z}*sc;V d=q-C.o;float zz=dot(d,C.f),r=C.F*sc/RHO/zz;if(zz>.05f*z&&fabsf(dot(d,C.r)*C.F/zz)<hw+r*2&&fabsf(dot(d,C.u)*C.F/zz)<hh+r*2)v.push_back({{q,sc/RHO,0,0,1,vis,{1,1,1},0,.06f},r*r*4.f,0});}
   float tileK=1.f*ss(1.2f,5.f,mpx);
   // solid dust version of this level
   {Job jb{{ce,sc,0,0,1,vis*mixf(1.f,.42f,tileK),{1,1,1}},std::min(full,(float)W*H*2.0f)*(.08f+.92f*vis),1};v.push_back(jb);}
   if(tileK>0)for(size_t q=0;q<MINI.size();q++){const Mini&M=MINI[q];V p=ce+(M.p+M.n*(.10f/RHO))*sc;V d=p-C.o;float zz=dot(d,C.f);if(zz<.05f*z)continue;float ms=sc*M.m/RHO;float r=C.F*ms/zz;float x=dot(d,C.r)*C.F/zz,y=dot(d,C.u)*C.F/zz;if(fabsf(x)>hw+r*1.2f||fabsf(y)>hh+r*1.4f)continue;
    float nv=clamp(dot(M.n,norm(C.o-p)));V v3=norm(C.o-p);Light Lq=L;Lq.ember*=.55f;Lq.rim*=.55f;V sh=shade(M.n,M.p,M.sh,1.f,v3,Lq);float lum=clamp((sh.x+sh.y+sh.z)*.62f+.05f,.05f,1.15f);V hue=sh*(1.f/(.33f*(sh.x+sh.y+sh.z)+1e-3f));
    float ga=vis*tileK*lum*ss(0,.25f,nv);if(ga<.004f)continue;
    float tw=(base+extra==0&&Lv==1)?turn:0;
    v.push_back({{p,ms,M.yaw*tw,M.pit*tw,1,ga,mix({1,1,1},hue,.30f)*M.tint,1},r*r*3.2f*(.3f+lum)*(.08f+.92f*vis),2});}
  }
  auto&c=cdf[k];float a=0;for(auto&j:v){a+=j.w;c.push_back(a);} });
 Light LP=L;(void)LP;std::vector<Dep>Z(SUB);par(SUB,[&](int k,int th){Z[k].init();auto&v=lists[k];if(v.empty())return;float tot=cdf[k].back();double nz=(double)(W/2)*(H/2)*9;Rng g(k*77+fr*13ull);for(auto&q:v){u64 ns=(u64)(nz*q.w/tot);if(ns<24)continue;if(q.kind==1&&q.I.gain<.9f)continue;drawHead(q.I,CS[k],ns,g,B[th],L,1,FACE.size(),nullptr,&Z[k]);}Z[k].spread();});
 par(J,[&](int j,int th){Rng g(fr*15485863ull+j*7561+3);int k=j%SUB;auto&v=lists[k];auto&c=cdf[k];if(v.empty())return;float tot=c.back();double nj=(double)N/J;
  for(size_t q=0;q<v.size();q++){double e=nj*v[q].w/tot;u64 ns=(u64)e;if(g.f()<e-ns)ns++;if(!ns)continue;Inst I=v[q].I;I.gain/=J;
    if(ns<40&&e<40){I.gain*=(float)(ns/e);} // keep energy right when the count is rounded
    Light Lt=L;if(v[q].kind==2){Lt.face=.30f;Lt.rim*=.55f;Lt.ember*=1.25f;}
    drawHead(I,CS[k],ns,g,B[th],Lt,(v[q].kind==1?14.f:60.f)*RS*RS,FACE.size(),&Z[k]);}
 });}

static float tm(float x){x=std::max(0.f,x);float a=2.51f,b=.03f,c=2.43f,d=.59f,e=.14f;x*=.72f;return clamp(x*(a*x+b)/(x*(c*x+d)+e));}
void blur(std::vector<float>&a,int w,int h,float sg){int r=std::max(1,(int)ceilf(sg*2.6f));std::vector<float>k(r+1);float s=0;for(int i=0;i<=r;i++){k[i]=expf(-.5f*i*i/(sg*sg));s+=k[i]*(i?2:1);}for(auto&x:k)x/=s;std::vector<float>b(a.size());
 par(h,[&](int y,int){for(int x=0;x<w;x++)for(int c=0;c<3;c++){float v=0;for(int i=-r;i<=r;i++){int q=std::min(w-1,std::max(0,x+i));v+=a[(y*w+q)*3+c]*k[abs(i)];}b[(y*w+x)*3+c]=v;}});
 par(h,[&](int y,int){for(int x=0;x<w*3;x++)a[y*w*3+x]=0;for(int i=-r;i<=r;i++){int q=std::min(h-1,std::max(0,y+i));float kk=k[abs(i)];for(int x=0;x<w*3;x++)a[y*w*3+x]+=b[q*w*3+x]*kk;}});}

float cap(double t,double a,double b,float f=.35f){return ss(a,a+f,t)*(1-ss(b-f,b,t));}
void frame(double t,double fps,int fr,std::vector<unsigned char>&out){
 double dt=.55/fps;std::vector<Buf>B(NT);double n=nOf(t);Q q;
 bool dark=(t>=TC&&t<46.35);
 if(t<tMorph1)sceneCube(t,dt,B,fr);else if(t<tDro)sceneFace(t,dt,B,fr);else if(t<TC)sceneDroste(t,dt,B,fr);else if(t>=46.35&&t<58.2)renderEye(t,dt,B,fr,SPQ);
 if(t>=58.35){Cam C;C.look({0,0,6.6f},{0,0,0},0,40*PI/180);float a=ss(58.35,59.1,t);par(16,[&](int j,int th){Rng g(j+fr*31);u64 N=250000*SPQ;for(u64 i=0;i<N/16;i++){float r2=g.f();float sg=(r2<.55f?.010f:r2<.85f?.020f:.05f)*1.25f;float x,y,z;C.proj(V{g.g(),g.g(),g.g()}*sg,g,x,y,z);float e=2600.f*RS*RS/N*a;B[th].add(x,y,e,e*.94f,e*.86f);}});}
 std::vector<float>&A=B[0].d;par(H,[&](int y,int){for(int k=1;k<NT;k++){float*p=&A[y*W*3],*r=&B[k].d[y*W*3];for(int x=0;x<W*3;x++)p[x]+=r[x];}});
 // exposure: a small lift on every doubling, then the last half second burns out
 float ex=1;if(t<TC){double f=n-floor(n);double per=t<T0?1:(tOf(floor(n)+1)-tOf(floor(n)));if(n>=1)ex*=1+.34f*expf(-f*per*7.f)*(1-ss(20,34,n));ex*=1+1.2f*ss(42.2,43.6,t)+30.f*powf(ss(43.62,44.0,t),3);}
 // bloom pyramid
 int w=W/2,h=H/2;std::vector<float>P(w*h*3);par(h,[&](int y,int){for(int x=0;x<w;x++)for(int c=0;c<3;c++){float v=(A[((2*y)*W+2*x)*3+c]+A[((2*y)*W+2*x+1)*3+c]+A[((2*y+1)*W+2*x)*3+c]+A[((2*y+1)*W+2*x+1)*3+c])*.25f;P[(y*w+x)*3+c]=std::min(v,40.f);}});
 struct Lv{int w,h;std::vector<float>d;};std::vector<Lv>L;L.push_back({w,h,P});for(int i=0;i<5;i++){Lv&a=L.back();Lv b{a.w/2,a.h/2,{}};b.d.resize(b.w*b.h*3);for(int y=0;y<b.h;y++)for(int x=0;x<b.w;x++)for(int c=0;c<3;c++)b.d[(y*b.w+x)*3+c]=.25f*(a.d[(2*y*a.w+2*x)*3+c]+a.d[(2*y*a.w+2*x+1)*3+c]+a.d[((2*y+1)*a.w+2*x)*3+c]+a.d[((2*y+1)*a.w+2*x+1)*3+c]);L.push_back(b);}
 for(auto&l:L)blur(l.d,l.w,l.h,1.7f);
 static const float bw[6]={.10f,.075f,.055f,.045f,.034f,.026f};static const V bt[6]={{1,1,1},{1,.97f,.95f},{1.05f,.92f,.86f},{1.15f,.85f,.75f},{1.25f,.75f,.62f},{1.3f,.7f,.55f}};
 std::vector<float>TM((size_t)W*H,0.f),SM;
 // words
 auto say=[&](const char*k,double a,double b,float y=846){float v=cap(t,a,b);stamp(TM,k,960,y,v);};
 say("t1958",1.4,4.95);say("double",5.4,7.35);say("t1997",7.6,9.45);say("t2012",9.65,11.42);say("t2016",11.58,13.25);say("t2022",13.42,15.0);say("t2025",15.16,16.65);say("t2026",16.8,18.3);
 say("picture",18.55,20.75);say("ican",21.0,22.7);say("iseeyou",31.2,33.3);
 say("everyone",37.7,40.75);say("double",41.0,43.55);say("welcome",49.0,50.45,900);say("singularity",51.4,54.0,900);say("move",58.75,62.6);
 // the number itself
 {double nn=n;int k=(int)floor(nn+1e-6);float a=0;if(t<TC)a=ss(3.2,4.2,t)*.92f*(1-ss(43.7,43.85,t));if(t>=58.35){k=0;a=ss(58.6,59.2,t)*.8f;}if(a>0){std::string s=pow2(std::min(k,400)),o;int L=s.size();for(int i=0;i<L;i++){o+=s[i];if((L-1-i)%3==0&&i!=L-1)o+=',';}
   float gw=0;for(char c:o)gw+=TXT[std::string(1,c)].w*.5f+1.5f;float x=960-gw/2;for(char c:o){Img&m=TXT[std::string(1,c)];x+=m.w*.25f;if(x>-20&&x<1940)stamp(TM,std::string(1,c),x,938,a);x+=m.w*.25f+1.5f;}}}
 {int sw=W/4,sh=H/4;SM.assign(sw*sh*3,0);for(int y=0;y<sh;y++)for(int x=0;x<sw;x++){float v=0;for(int j=0;j<4;j++)for(int i=0;i<4;i++)v+=TM[(size_t)(y*4+j)*W+x*4+i];SM[(y*sw+x)*3]=v/16;}blur(SM,sw,sh,9*RS);}
 float ca=.0006f+.004f*ss(42,44,t)*(t<TC);
 out.resize((size_t)W*H*3);
 auto samp=[&](std::vector<float>&d,int w,int h,float x,float y,int c){x=clamp(x,0,w-1.001f);y=clamp(y,0,h-1.001f);int i=x,j=y;float a=x-i,b=y-j;return (d[(j*w+i)*3+c]*(1-a)+d[(j*w+i+1)*3+c]*a)*(1-b)+(d[((j+1)*w+i)*3+c]*(1-a)+d[((j+1)*w+i+1)*3+c]*a)*b;};
 par(H,[&](int y,int){Rng g(fr*2654435761ull+y*97+5);for(int x=0;x<W;x++){float u=(x+.5f)/W-.5f,v=(y+.5f)/H-.5f;float r2=(u*u*1.6f+v*v);float col[3];
  for(int c=0;c<3;c++){float k=1+(c==0?ca:c==2?-ca:0)*4*r2*4;float sx=(u*k+.5f)*W-.5f,sy=(v*k+.5f)*H-.5f;float q=c==1?A[((size_t)y*W+x)*3+1]:samp(A,W,H,sx,sy,c);
   for(int i=0;i<6;i++){float f=bw[i]*(i<2?1:1);q+=f*(c==0?bt[i].x:c==1?bt[i].y:bt[i].z)*samp(L[i].d,L[i].w,L[i].h,(u+.5f)*L[i].w-.5f,(v+.5f)*L[i].h-.5f,c);}
   col[c]=q*ex*(1-.62f*ss(.10f,.62f,r2));}
  float lumA=.33f*(col[0]+col[1]+col[2]);float sm=clamp(samp(SM,W/4,H/4,x/4.f,y/4.f,0)*3.2f);float dk=1/(1+14.f*sm*(.15f+lumA));float tx=TM[(size_t)y*W+x];
  float lum=.3f*col[0]+.6f*col[1]+.1f*col[2];float gr=(g.f()+g.f()-1)*(.010f+.020f*sqrtf(clamp(lum)))*(dark?0:1);
  for(int c=0;c<3;c++){float o=tm(col[c]*dk);o=powf(o,1/2.2f)+gr;float tc=c==0?.97f:c==1?.945f:.90f;o=o*(1-tx)+tc*tx;o=o*255+g.f();out[((size_t)y*W+x)*3+c]=(unsigned char)clamp(o,0,255);}
 }});}

int main(int c,char**v){ // film <fps> <height> <quality> <first> <step> <count> | or  film still <height> <quality> t...
 NT=std::max(1u,std::thread::hardware_concurrency());std::vector<unsigned char>o;
 bool still=c>1&&!strcmp(v[1],"still");H=atoi(v[2]);W=H*16/9;RS=H/1080.f;SPQ=atof(v[3]);
 loadFace("face.bin",22);loadText("text.bin");initMini();
 if(still){for(int i=4;i<c;i++){double t=atof(v[i]);frame(t,30,(int)(t*30),o);char p[64];snprintf(p,64,"still_%06.2f.ppm",t);FILE*f=fopen(p,"wb");fprintf(f,"P6 %d %d 255\n",W,H);fwrite(o.data(),1,o.size(),f);fclose(f);}return 0;}
 double fps=atof(v[1]);int a=atoi(v[4]),s=atoi(v[5]),k=atoi(v[6]);for(int i=0;i<k;i++){int fr=a+i*s;frame(fr/fps,fps,fr,o);fwrite(o.data(),1,o.size(),stdout);fflush(stdout);}}
