// The last shot: a wet human eye, ray traced. It blinks, and what opens again is not human.
#pragma once
#include "common.h"
static inline float vh(int x,int y,int z){return hf((u32)(x*73856093)^(u32)(y*19349663)^(u32)(z*83492791));}
static inline float vn(V p){int x=floorf(p.x),y=floorf(p.y),z=floorf(p.z);float a=p.x-x,b=p.y-y,c=p.z-z;a=a*a*(3-2*a);b=b*b*(3-2*b);c=c*c*(3-2*c);
 return mixf(mixf(mixf(vh(x,y,z),vh(x+1,y,z),a),mixf(vh(x,y+1,z),vh(x+1,y+1,z),a),b),mixf(mixf(vh(x,y,z+1),vh(x+1,y,z+1),a),mixf(vh(x,y+1,z+1),vh(x+1,y+1,z+1),a),b),c);}
static inline float fbm(V p,int o){float a=.5f,s=0;for(int i=0;i<o;i++){s+=a*vn(p);p=p*2.03f+V{3.1f,7.7f,1.3f};a*=.5f;}return s;}
static inline float ridge(V p,int o){float a=.5f,s=0;for(int i=0;i<o;i++){float q=1-fabsf(2*vn(p)-1);s+=a*q*q*q;p=p*2.1f+V{5.1f,1.7f,9.3f};a*=.5f;}return s;}
static inline float cellD(float x,float y){int i=floorf(x),j=floorf(y);float m=9;for(int a=-1;a<=1;a++)for(int b=-1;b<=1;b++){float dx=i+a+vh(i+a,j+b,3)-x,dy=j+b+vh(i+a,j+b,8)-y;m=std::min(m,dx*dx+dy*dy);}return sqrtf(m);}
struct EyeS{float open,gx,gy,pup,burn,light,D,camx,camy,fov,t,through;};
static inline float yUp(float x,float o){float q=x*.93f+.03f;float a=clamp(1-powf(fabsf(q)/.93f,2.3f));return -.16f+.10f*x*.35f+(.80f*o)*powf(a,.62f)-1.3f*std::max(0.f,fabsf(q)-.90f);}
static inline float yLo(float x,float o){float q=x*.93f-.03f;float a=clamp(1-powf(fabsf(q)/.93f,2.1f));return -.165f+.10f*x*.35f-(.36f*std::min(1.f,o*1.15f))*powf(a,.80f);}
static inline float openD(float x,float y,float o){return std::min(yUp(x,o)-y,y-yLo(x,o));}
static inline float lidSDF(V p,float o){
 float base=p.z-(.60f-.17f*p.x*p.x/(1+.12f*p.x*p.x)-.10f*p.y*p.y+.26f*expf(-powf((p.y-1.28f)/.42f,2))+.10f*expf(-powf((p.y+1.35f)/.5f,2)));
 float ball=len(p)-1.105f;float s;{float k=.22f,h=clamp(.5f+.5f*(base*.86f-ball)/k);s=mixf(base*.86f,ball,h)-k*h*(1-h);}
 float yu=yUp(p.x,o),yl=yLo(p.x,o);
 float ex=1.3f*std::max(0.f,fabsf(p.x*.93f+.03f)-.90f);float cr=(p.y-(yu+ex+.20f+.10f*(1-o)-.05f*p.x*p.x));s+=.075f*expf(-cr*cr*150.f)*(.35f+.65f*o)-.045f*expf(-powf((cr-.13f)/.10f,2))*o;
 float c2=(p.y-(yl-.24f+.07f*p.x*p.x));s+=.022f*expf(-c2*c2*260.f)-.020f*expf(-powf((c2+.09f)/.08f,2));
 float od=std::min(yu-p.y,p.y-yl)*.80f;float shell=std::max(s,-(len(p)-1.0f)); // keep a gap for the ball
 float k=.050f,h=clamp(.5f-.5f*(-od+shell)/k*-1.f);(void)h;
 float m=od;float hh=clamp(.5f+.5f*(shell-m)/k);return mixf(m,shell,hh)+k*hh*(1-hh);}
static inline V lidN(V p,float o){float e=.0022f;V a={1,-1,-1},b={-1,-1,1},c={-1,1,-1},g={1,1,1};return norm(a*lidSDF(p+a*e,o)+b*lidSDF(p+b*e,o)+c*lidSDF(p+c*e,o)+g*lidSDF(p+g*e,o));}
// What the eye is looking at: a lit screen in a dark room, and someone sitting in front of it.
static inline V envm(V d,const EyeS&E){V c={.010f,.013f,.020f};c=c+V{.05f,.07f,.11f}*powf(clamp(d.y*.6f+.4f),3);
 if(d.z>.05f){float x=d.x/d.z-(-.40f),y=d.y/d.z-.34f;float hx=.46f,hy=.27f;float ed=std::max(fabsf(x)-hx,fabsf(y)-hy);float in=1-ss(-.012f,.012f,ed);
  float hd=len(V{(x-.02f)/.095f,(y+.045f)/.130f,0})-1;float sh=std::max(fabsf(x-.02f)-.25f+.35f*powf(clamp((y+.30f)/.16f),2.f),y+.15f);float nk=std::max(fabsf(x-.02f)-.045f,fabsf(y+.16f)-.07f);
  float who=std::min(std::min(hd*.1f,sh),nk);float sil=ss(-.010f,.012f,who);c=c+V{15.f,18.f,22.f}*(in*(.05f+.95f*sil)*(.82f+.18f*y/hy));
  float glow=expf(-std::max(0.f,ed)*7.f)*.10f;c=c+V{.6f,.75f,1.f}*glow;}
 float st=expf(-powf((d.x-.86f)/.05f,2))*ss(-.5f,.2f,d.y)*(1-ss(.35f,.8f,d.y));c=c+V{1.5f,.55f,.22f}*(st*.8f);
 return c*E.light;}
static inline V irisCol(float x,float y,const EyeS&E,V l){float R=.475f,r=sqrtf(x*x+y*y),th=atan2f(y,x);float q=r/R;if(r<E.pup){return V{.0012f,.0010f,.0012f};}
 float u=(r-E.pup)/(R-E.pup);
 // human: stroma fibres stretched between pupil and limbus
 float cs=cosf(th),sn=sinf(th);float warp=fbm({cs*3.f,sn*3.f,u*2.f},3)*.9f;
 float f1=ridge({cs*11.f+warp,sn*11.f+warp,u*1.6f},4),f2=ridge({cs*26.f+warp*2,sn*26.f,u*2.7f+4},3);float crypt=ss(.42f,.70f,fbm({cs*5.f,sn*5.f,u*3.5f+9},3));
 float col=expf(-powf((u-.24f-.05f*sinf(th*9.f+warp*4))/.09f,2));
 V a=mix({.045f,.075f,.085f},{.42f,.56f,.60f},clamp(f1*1.15f+f2*.45f-.12f));a=mix(a,{.50f,.28f,.09f},clamp((1-ss(.10f,.52f,u+.15f*warp))*.95f));a=a*(1-.62f*crypt)+V{.20f,.16f,.09f}*(col*.6f);
 a=a*(1-.88f*ss(.80f,1.0f,q))*(.25f+.75f*ss(0,.10f,u));
 float sh=.22f+1.05f*clamp(.55f+l.x*x*1.5f+l.y*y*1.5f*-1.f+.35f*(f1-.4f));V hum=a*(sh*E.light*1.5f);
 if(E.burn<=0)return hum;
 // machine: points on 2^k rays, streaming inward, twice as many rays each ring out
 V m={0,0,0};float lr=-log2f(clamp(1.f-.93f*u,.01f,1.f));int ring=(int)floorf(u*5.f);
 for(int k=0;k<3;k++){int rays=64<<k;float tt=th/(2*PI)*rays+(k&1?.5f:0)+ .10f*rays/64.f*(float)sin(.35*E.t)*(1-u);float id=floorf(tt),fx=(tt-id-.5f);
  int iid=((int)id%rays+rays)%rays;float lane=.5f+.5f*hf(iid*17+k*991);float w=2*PI*r/rays;float dx=fx*w;
  float fl=u*(13.f+5*k)+E.t*(1.1f+1.5f*lane)*(1.f+.35f*k)+hf(iid*31+k*7)*40.f;float ce=floorf(fl),fy=(fl-ce-.5f)/(13.f+5*k)*(R-E.pup);
  float on=hf((u32)(iid*131+(int)ce*2657+k*71));float sz=(.0034f-.0006f*k);float d2=(dx*dx+fy*fy*.40f)/(sz*sz);float g=expf(-d2)*(on>.36f?1.f:.12f);
  float tail=expf(-dx*dx/(.0011f*.0011f))*.10f*lane;V hc=mix({1.f,.13f,.025f},{1.f,.72f,.34f},clamp(on*1.1f-u*.55f));if(on>.965f)hc={.55f,.85f,1.2f};
  m=m+hc*(g*3.4f*(on>.965f?2.2f:1.f)+tail*.9f)*(ss(0,.05f,u))*(1-ss(.86f,1.f,u)*.85f);}
 float rim=expf(-u*u*1400.f)*4.5f+expf(-u*10.f)*.25f;m=m+V{1.3f,.46f,.13f}*rim;m=m+V{.10f,.014f,.004f}*(1-u);(void)lr;(void)ring;
 return mix(hum,m*1.05f+hum*.10f,E.burn);}
static inline V roteye(V p,const EyeS&E,int inv){return inv?rotx(roty(p,-E.gx),E.gy):roty(rotx(p,-E.gy),E.gx);}
static const V KL=norm({-.36f,.42f,.84f});
static inline float softsh(V p,V l,float o){float r=1,t=.03f;for(int i=0;i<14&&t<1.3f;i++){float h=lidSDF(p+l*t,o);r=std::min(r,9.f*h/t);if(r<.01f)return 0;t+=clamp(h,.025f,.16f);}return clamp(r);}
static inline float saccade(double t,int k){double a=0;static const double T[10]={47.2,48.45,49.3,50.05,51.2,52.0,52.7,53.6,54.3,58};static const float X[10]={.17f,0,.012f,-.010f,0,.006f,-.008f,.004f,0,0},Y[10]={-.07f,0,-.006f,.010f,0,.008f,0,-.004f,0,0};a=(k?-.02:.10);for(int i=0;i<10;i++)a=mixf(a,k?Y[i]:X[i],ss(T[i],T[i]+.055,t));return a;}
static inline float lidOpen(double t){float o=.0f;o=.88f*ss(47.05,47.32,t)-.10f*ss(47.32,47.9,t);float bl=ss(50.52,50.62,t)*(1-ss(50.80,50.98,t));o=o*(1-bl);o+=.24f*ss(50.80,51.1,t)+.012f*sinf(t*2.1f);return clamp(o,0,1.12f);}
static inline EyeS eyeAt(double t){EyeS E;E.t=t;E.open=lidOpen(t);E.gx=saccade(t,0);E.gy=saccade(t,1);E.burn=t>50.71?1.f:0.f;
 float p=.24f-.075f*ss(47.35,48.3,t)+.004f*sinf(t*3.3f);if(t>50.71)p=.105f+.07f*ss(51.2,53.8,t);float in=ss(54.0,58.0,t);E.pup=mixf(p,.30f,in*in);
 E.light=ss(46.35,47.2,t)*(t>50.71?.20f:1.f);float z=(t-46.35)/8.f;E.D=mixf(6.4f,5.5f,clamp(z));E.camx=.10f*sinf(.4f*(t-47));E.camy=.03f*sinf(.31f*t);
 double k=clamp((t-53.9)/4.2);double e=k*k*k*(1.6-.6*k);E.fov=mixf(22.f,1.0f,0)*powf(.016f,e)*PI/180;E.through=e;return E;}
static void renderEye(double t,double dt,std::vector<Buf>&B,int fr,double SQ){
 EyeS E0=eyeAt(t);int spp=std::max(1,(int)(10*SQ+.5));Cam C;auto cam=[&](const EyeS&E,Cam&C){float am=ss(54.2f,57.0f,E.t);C.look({E.camx,E.camy,E.D},{-.118f*am,.048f*am+.040f*ss(56.9f,57.9f,E.t),.8f},0,E.fov);C.zf=E.D-.93f;};cam(E0,C);
 const int BS=24;int nx=(W+BS-1)/BS,ny=(H+BS-1)/BS;
 par(nx*ny,[&](int job,int th){Rng g(fr*9176ull+job*733+11);Buf&b=B[th];int bx=job%nx,by=job/nx;
  for(int s=0;s<spp;s++){EyeS E=eyeAt(t+dt*(s+.5)/spp);Cam C;cam(E,C);
  for(int y=by*BS;y<std::min(H,(by+1)*BS);y++)for(int x=bx*BS;x<std::min(W,(bx+1)*BS);x++){
   float px=x+g.f()-W*.5f,py=y+g.f()-H*.5f;V d=norm(C.f*C.F+C.r*px-C.u*py);V o=C.o;
   {float ap=.045f*(1-E.through);V fp=o+d*(C.zf/dot(d,C.f));float a=g.f()*6.2831853f,q=ap*sqrtf(g.f());o=o+C.r*(q*cosf(a))+C.u*(q*sinf(a));d=norm(fp-o);}
   // eyeball
   float tb=1e9f;V nb={0,0,1};int kind=0;{float bq=dot(o,d),c=dot(o,o)-1,h=bq*bq-c;if(h>0){tb=-bq-sqrtf(h);nb=norm(o+d*tb);kind=1;}
    V cc=roteye({0,0,.42f},E,0);V oc=o-cc;float b2=dot(oc,d),c2=dot(oc,oc)-.4356f,h2=b2*b2-c2;if(h2>0){float t2=-b2-sqrtf(h2);if(t2<tb){tb=t2;nb=norm(oc+d*t2);kind=2;}}}
   // lids
   float tl=E.D-1.75f;bool hit=false;for(int i=0;i<90;i++){V p=o+d*tl;float h=lidSDF(p,E.open);if(h<.0011f){hit=true;break;}tl+=h*.82f;if(tl>std::min(tb,E.D+1.6f))break;}
   V col={0,0,0};
   if(hit&&tl<tb){V p=o+d*tl;V n=lidN(p,E.open);float od=-openD(p.x,p.y,E.open);
    float big=fbm(p*7.f,4),pore=cellD(p.x*30.f+big*2,p.y*30.f),wr=ridge({p.x*4.f+big*1.5f,p.y*17.f+p.x*2.f,p.z*4.f},3),fine=vn(p*95.f);
    float rough=ss(.02f,.12f,od);
    auto bump=[&](V q){return .0062f*rough*cellD(q.x*30.f+big*2,q.y*30.f)-.0075f*rough*ridge({q.x*4.f+big*1.5f,q.y*17.f+q.x*2.f,q.z*4.f},3)+.0022f*vn(q*95.f);};
    float e=.006f,b0=bump(p);V gr={(bump(p+V{e,0,0})-b0)/e,(bump(p+V{0,e,0})-b0)/e,(bump(p+V{0,0,e})-b0)/e};n=norm(n-(gr-n*dot(gr,n))*1.0f);
    float sh=softsh(p+n*.012f,KL,E.open);float nl=dot(n,KL);float ao=clamp(.35f+.65f*lidSDF(p+n*.14f,E.open)/.14f);
    V alb=mix({.50f,.29f,.215f},{.66f,.43f,.33f},big*1.3f);alb=alb*(.80f+.2f*ss(.1f,.4f,pore));alb=mix(alb,{.60f,.21f,.17f},(1-ss(.0f,.16f,od))*.70f);alb=mix(alb,{.30f,.13f,.10f},.45f*ss(.45f,.8f,wr)*rough);
    V dif={clamp((nl+.38f)/1.38f)*mixf(sh,1,.22f),clamp((nl+.16f)/1.16f)*mixf(sh,1,.06f),clamp((nl+.09f)/1.09f)*sh};
    float spot=expf(-((p.x+.25f)*(p.x+.25f)*.42f+(p.y-.25f)*(p.y-.25f)*.75f));V key=V{1.05f,1.42f,1.85f}*(.62f*E.light*spot);sh*=spot;col=alb*dif*key;col=col+alb*V{.030f,.036f,.052f}*(ao*E.light);
    float rl=clamp(dot(n,norm({.93f,.05f,.12f})));col=col+alb*V{1.5f,.50f,.18f}*(rl*rl*.80f*ao*E.light);
    V hv=norm(KL-d);float nh=clamp(dot(n,hv));float wet=1-ss(.0f,.045f,od);float spc=powf(nh,mixf(24.f,150.f,wet))*mixf(.20f,1.5f,wet)*(.55f+.9f*fine);col=col+V{.8f,.95f,1.15f}*(spc*sh*E.light);
    if(E.burn>0){V q=V{0,0,1.02f}-p;float r2=dot(q,q);col=col+alb*V{1.5f,.36f,.08f}*(E.burn*.30f/(r2+.10f)*clamp(dot(n,norm(q))*.7f+.35f)*ao);}
   }else if(kind){V p=o+d*tb;V lp=roteye(p,E,1);V n=nb;float gap=std::max(0.f,openD(p.x,p.y,E.open));float up=std::max(0.f,yUp(p.x,E.open)-p.y);
    float ao=.10f+.90f*ss(-.02f,.30f,gap);float cast=ss(.0f,.34f,up);float sh=softsh(p+n*.01f,KL,E.open)*(.35f+.65f*cast);
    V rd=d-n*(2*dot(d,n));float fr0=.03f+.97f*powf(1-clamp(-dot(d,n)),5);V refl=envm(rd,E)*(fr0*ss(-.01f,.10f,gap)*(.35f+.65f*cast));
    // tear film ripple
    float rr=sqrtf(lp.x*lp.x+lp.y*lp.y);float lim=ss(.445f,.52f,rr);V body={0,0,0};
    if(lim<1){V ld=roteye(d,E,1),ln=roteye(n,E,1);float eta=1/1.336f,ci=-dot(ld,ln),k=1-eta*eta*(1-ci*ci);V td=norm(ld*eta+ln*(eta*ci-sqrtf(std::max(0.f,k))));float ti=(.80f-lp.z)/std::min(-1e-3f,td.z);V q=lp+td*std::max(0.f,ti);V kl=roteye(KL,E,1);
     body=irisCol(q.x,q.y,E,kl)*(.30f+.70f*cast);}
    if(lim>0){float v=ridge({lp.x*3.4f+fbm(lp*6.f,3)*1.3f,lp.y*3.4f,lp.z*3.f},4);float v2=ridge(lp*9.f+V{fbm(lp*8.f,3),0,0},3);float edge=ss(.55f,1.0f,fabsf(lp.x));
     V sc=mix({.70f,.665f,.635f},{.70f,.36f,.30f},clamp(edge*.55f+.10f));sc=mix(sc,{.58f,.07f,.05f},clamp(powf(clamp(v*1.25f-.28f),3.f)*2.2f*(.30f+edge)+powf(clamp(v2-.35f),2.f)*.9f*edge));
     sc=mix(sc,{.10f,.11f,.13f},.80f*(1-ss(.47f,.575f,rr)));float nl=clamp((dot(n,KL)+.25f)/1.25f);V l=V{1.0f,1.22f,1.50f}*(E.light*(.022f+.42f*nl*nl*sh)*ao);V s=sc*l;if(E.burn>0)s=s+sc*V{1.4f,.30f,.06f}*(E.burn*.40f*expf(-(rr-.47f)*3.2f)*ao);
     body=body*(1-lim)+s*lim;}
    // meniscus along the lower lid
    float lo=p.y-yLo(p.x,E.open);float men=expf(-powf((lo-.030f)/.012f,2));refl=refl+V{.7f,.9f,1.2f}*(men*.35f*E.light*clamp(.4f-p.x*.5f));
    col=body+refl;}
   col.x=std::min(col.x,14.f);col.y=std::min(col.y,14.f);col.z=std::min(col.z,14.f);b.add(x,y,col.x/spp,col.y/spp,col.z/spp);}
  }});
 // lashes: tapered curves, laid over the image as coverage
 std::vector<Buf>LB(NT);if(E0.through<.6f){int NL=250;double ns=26000*SQ*RS*RS;
 par(NL,[&](int i,int th){Rng r(i*977+5),g(i*31ull+fr*7907);bool up=i<165;float n=up?165:85;float u=((up?i:i-165)+r.f()*.9f)/n;float x0=mixf(-.90f,.90f,u);float L=(up?.44f:.20f)*(.65f+.5f*r.f())*(up?(.65f+.5f*u):.8f)*(1-.55f*powf(fabsf(2*u-1),4));float lean=(up?.55f:.45f)*(x0+.10f)+(r.f()-.5f)*.30f;float cur=.6f+.6f*r.f();float thick=(up?.0105f:.0070f)*(.7f+.5f*r.f());
  if(!up&&r.f()<.25f)return;
  for(int q=0;q<(int)ns;q++){float s=g.f();double tt=t+dt*g.f();static thread_local double lt=-1;static thread_local EyeS E;static thread_local Cam C;if((q&511)==0||lt<0){E=eyeAt(tt);cam(E,C);C.ap=.045f*(1-E.through);lt=tt;}
   float y0=up?yUp(x0,E.open)+.012f:yLo(x0,E.open)-.012f;float rz=1.105f*1.105f-x0*x0-y0*y0;float z0=sqrtf(std::max(.35f,rz))-.01f;float dn=1-clamp(E.open/.8f);
   V p;if(up){float el=mixf(-.18f,-.75f,dn);p={x0+lean*L*s,y0+L*(el*s+cur*s*s*mixf(1.05f,.40f,dn)),z0+L*(1.0f*s-.25f*s*s)};}else p={x0+lean*L*s,y0-L*(.62f*s+.10f*s*s),z0+L*(.75f*s-.4f*s*s)};
   float wd=thick*(1-s*.92f);p.x+=(g.f()-.5f)*wd;float X,Y,Z;if(!C.proj(p,g,X,Y,Z))continue;float lp=L*1.25f*C.F/Z,w=wd*C.F/Z;float e=lp*w/ns*2.6f;LB[th].add(X,Y,e,e*(s<.9f?1:.6f),e);}});
 par(H,[&](int y,int){for(int x=0;x<W;x++){float a=0;for(auto&l:LB)a+=l.d[((size_t)y*W+x)*3];if(a<=0)continue;float k=expf(-a*1.5f);for(int c=0;c<3;c++){float v=0;for(int q=0;q<NT;q++){v+=B[q].d[((size_t)y*W+x)*3+c];B[q].d[((size_t)y*W+x)*3+c]=0;}static const float lc[3]={.010f,.008f,.008f};B[0].d[((size_t)y*W+x)*3+c]=v*k+lc[c]*(1-k)*E0.light;}}});}
}
