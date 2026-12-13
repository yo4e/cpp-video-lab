// Secondary action in the deep background. All distances in a 1280 x 720 gate.
// The camera passes the aerostat much sooner than the distant skyline.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>
#include <initializer_list>

namespace world {
using std::min; using std::max;
inline float unit(float x){ return max(0.f,min(1.f,x)); }
inline float sq(float x){return x*x;}
inline float soft(float x){x=unit(x); return (3-2*x)*x*x;}
inline float ramp(float a,float b,float x){return soft((x-a)/(b-a));}
inline float bell(float x){return std::exp(-x*x);}
inline float frac(float x){return x-std::floor(x);}
inline float band(float x,float d){return bell((frac(x+.5f)-.5f)/d);}
inline uint32_t hash(uint32_t i){
 i=(i^(i>>16))*0x7feb352du; i=(i^(i>>15))*0x846ca68bu;return i^(i>>16);
}
struct Seed {
 uint32_t n;
 float operator()(){return (hash(n++)>>8)*(1.f/16777216.f);}
 float s(){return (*this)()*2-1;}
};
inline float noise(float x,float y){
 int i=std::floor(x),j=std::floor(y); float u=soft(x-i),v=soft(y-j);
 auto h=[](uint32_t a,uint32_t b){return (hash(17317u*a + 8717197u*b)>>8)*(1.f/16777216.f)-.5f;};
 return (1-v)*((1-u)*h(i,j)+u*h(i+1,j))+v*((1-u)*h(i,j+1)+u*h(i+1,j+1));
}
struct C {
 float r=0,g=0,b=0;
 C operator *(float w) const {return {r*w,g*w,b*w};}
 C operator +(const C& o) const {return {r+o.r,g+o.g,b+o.b};}
 C operator +(float x) const {return {r+x,g+x,b+x};}
};
inline C mix(C a,C b,float w){return a*(1-w)+b*w;}
struct V {
 float x=0,y=0;
 V operator +(V o) const{return {x+o.x,y+o.y};}
 V operator -(V o) const{return {x-o.x,y-o.y};}
 V operator *(float w) const{return {x*w,y*w};}
 float dot(V o) const{return x*o.x+y*o.y;}
};
struct Texel {
 C c; float a=0;
 Texel operator +(const Texel& p) const{return {c+p.c,a+p.a};}
 Texel operator *(float f) const{return {c*f,a*f};}
 void put(C s,float opacity=1){c=mix(c,s,opacity); a+=(1-a)*opacity;}
};
inline unsigned char byte(float x){return (unsigned char)std::clamp(x+.5f,0.f,255.f);}
struct Gate {
 unsigned char *buf; int W,H; float sc;
 void blend(int x,int y,Texel p,float a){
  if(p.a<.0002f)return;
  auto d=buf+3*(W*y+x);
  float k=1-p.a*a;
  d[0]=byte(d[0]*k+p.c.r*a);d[1]=byte(d[1]*k+p.c.g*a);d[2]=byte(d[2]*k+p.c.b*a);
 }
};
// Small supersampled object-space buffers. RGB is pre-multiplied so mist can
// soften the silhouettes without leaving an outline.
struct Plate {
 int W,H; float s;
 std::vector<Texel> p;
 Plate(int w,int h,float ss):W(std::ceil(w*ss)),H(std::ceil(h*ss)),s(ss),p(W*H){}
 Texel& operator()(int x,int y){return p[x+y*W];}
 template<class F> void visit(float l,float t,float r,float b,F f){
  int x1=max(0,int(l*s)),y1=max(0,int(t*s));
  int x2=min(W,int(r*s+1)),y2=min(H,int(b*s+1));
  for(int y=y1;y<y2;++y)for(int x=x1;x<x2;++x)f((x+.5f)/s,(y+.5f)/s,(*this)(x,y));
 }
 void box(float l,float t,float r,float b,C c,float a=1){
  visit(l,t,r,b,[&](float x,float y,Texel& e){if(x>=l&&x<r&&y>=t&&y<b)e.put(c,a);});
 }
 void line(float x0,float y0,float x1,float y1,float radius,C c,float a=1){
  V v{x1-x0,y1-y0};float m=1/(v.dot(v)+.00001f);
  float r=radius+1/s;
  visit(min(x0,x1)-r,min(y0,y1)-r,max(x0,x1)+r,max(y0,y1)+r,[&](float x,float y,Texel& e){
   V d{x-x0,y-y0};d=d-v*unit(d.dot(v)*m);
   e.put(c,a*unit(.5f+(radius-std::sqrt(d.dot(d)))*s));
  });
 }
 void ellipse(float x0,float y0,float rx,float ry,C c,float a=1){
  visit(x0-rx,y0-ry,x0+rx,y0+ry,[&](float x,float y,Texel& e){
   float d=sq((x-x0)/rx)+sq((y-y0)/ry);e.put(c,a*unit(.5f+(1-d)*min(rx,ry)*s*.5f));
  });
 }
 void poly(std::initializer_list<V> vs,C c,float a=1){
  auto start=vs.begin(),end=vs.end();
  float l=1e4f,t=l,r=-l,b=-l;for(V v:vs){l=min(l,v.x);r=max(r,v.x);t=min(t,v.y);b=max(b,v.y);}
  visit(l,t,r,b,[&](float x,float y,Texel& e){
   bool in=false; V u=end[-1];for(auto k=start;k!=end;u=*k++){
    if((k->y>y)!=(u.y>y)&&x<(u.x-k->x)*(y-k->y)/(u.y-k->y)+k->x)in=!in;
   }
   if(in)e.put(c,a);
  });
 }
 void blur(float sigma){
  int r=int(2.6f*sigma*s+.5f); if(!r)return;
  std::vector<float> w(r+1);float total=0;
  for(int i=0;i<=r;++i){w[i]=bell(i/(1.4142f*sigma*s));total+=w[i]*(i?2:1);}
  for(float& a:w)a/=total;
  std::vector<Texel> tmp(W*H);
  for(int j:{1,W}){
   for(int y=0;y<H;++y)for(int x=0;x<W;++x){
    int k=y*W+x;Texel sum=p[k]*w[0];
    for(int i=1;i<=r;++i){
     int lo=j==1?x:y,hi=j==1?W-1-x:H-1-y;
     sum=sum+(p[k-min(i,lo)*j]+p[k+min(i,hi)*j])*w[i];
    }
    tmp[k]=sum;
   }
   p.swap(tmp);
  }
 }
 Texel at(float x,float y) const {
  x=x*s-.5f;y=y*s-.5f;
  if(x<0||y<0||x>=W-1||y>=H-1)return {};
  int i=int(x),j=int(y),k=i+j*W;
  float u=x-i,v=y-j;
  return (p[k]*(1-u)+p[k+1]*u)*(1-v)+(p[k+W]*(1-u)+p[k+W+1]*u)*v;
 }
 void draw(Gate g,float x0,float y0,float size,float opacity=1) const {
  float k=size*g.sc;
  int xa=max(0,int(x0*g.sc)),xb=min(g.W,int(x0*g.sc+W*k/s)+1);
  int ya=max(0,int(y0*g.sc)),yb=min(g.H,int(y0*g.sc+H*k/s)+1);
  for(int j=ya;j<yb;++j)for(int i=xa;i<xb;++i)
    g.blend(i,j,at((i+.5f-x0*g.sc)/k,(j+.5f-y0*g.sc)/k),opacity);
 }
};
template<int N> inline float key(float u,const float (&p)[N]){
 int i=std::clamp(int(u),0,N-2);u=unit(u-i);
 float a=p[max(0,i-1)],b=p[i],c=p[i+1],d=p[min(N-1,i+2)];
 return b+.5f*u*(c-a+u*(2*a-5*b+4*c-d+u*(3*(b-c)+d-a)));
}

// Riveted aerostat. The body is a foreshortened spindle built around a sloping
// keel. Highlights follow the bulging envelope between ribs.
inline Plate airship(){
 Plate p(184,134,4);
 C dusk{44,68,79},lit{249,245,224},slate{78,102,112},shell{137,153,155};
 Seed rnd{419};
 // Rudders and stabilizers.
 p.poly({{134,59},{148,49},{153,48},{156,68},{139,68}},slate);
 p.poly({{142,72},{154,72},{154,91},{150,91},{136,80}},dusk);
 p.line(143,56,148,49,.8,lit,.85);p.line(148,49,153,49,.4,lit,.95);
 p.line(153,49,155,66,.55,dusk); p.line(153,77,154,90,.36,shell);
 for(int t=0;t<5;++t)p.line(147+t,51,148+t,64,.15,dusk,.55);
 p.line(153,70,173,70,1,dusk);p.line(153,69,172,69,.35,shell);
 p.ellipse(167,70,2,15,slate,.24);
 // Below the gondola is an exposed drive, suspension lines and pilot windows.
 for(int i=0;i<9;++i){
  float x=58+7*i;
  p.line(x-7+rnd.s()*8,89,x+3,104,.34,dusk,.78);
  p.line(x+8,87,x+3,104,.20,slate,.98);
 }
 p.line(45,102,119,102,1.05,dusk);
 p.line(49,101,116,101,.45,shell);
 p.poly({{54,103},{60,112},{67,116},{92,116},{108,112},{113,103}},slate);
 p.visit(54,103,113,116,[&](float x,float y,Texel& q){
  if(q.a>.7f)q.put(mix(dusk,shell,.10f+.23f*bell((y-112)/2)+.09f*rnd.s()+.30f*bell((x-60)/6)));
 });
 p.line(57,108,105,108,.30,dusk);p.line(62,114,91,115,.48,shell,.43);
 for(int i=0;i<10;++i){
  float x=62+i*4.7f;
  p.box(x,104,x+2.9,107,dusk);
  p.box(x,104,x+2.65,105.7,shell,.21+.7*rnd());
 }
 p.ellipse(110,107,6,4,dusk);p.line(112,107,121,107,.83,slate);
 p.ellipse(119,107,1.8,8,dusk,.6);
 // Top instrumentation.
 p.line(84,30,83,8,1.12,dusk);
 p.line(82,29,81,8,.53,lit);
 p.line(83,8,81,5,1.86,dusk);p.line(81,6,80,9,.76,lit);
 p.line(90,33,93,19,1.25,dusk);p.line(89,31,92,19,.45,lit);
 p.line(93,19,95,19,1,dusk);
 p.line(111,49,121,42,.65,dusk);p.line(121,42,131,39,.65,dusk);
 p.line(121,41,131,38,.51,lit,.73);
 p.poly({{63,42},{67,27},{75,25},{93,27},{98,29},{102,44}},slate);
 p.visit(63,25,102,44,[&](float x,float y,Texel& q){
  if(q.a>.78)q.put(mix(dusk,lit,unit(.12f+.8f*bell((x-68)/9)+.09f*bell((x-90)/5)-.25f*band((x-72)/14,.06f)-.22f*bell((y-32)/1.2f)+.03f*rnd.s())));
 });
 p.ellipse(82,27,15,2.5,shell);p.ellipse(76,26,11,1.1,lit,.8f);
 p.line(68,31,94,32,.5,dusk,.84);
 // Central hull. Tail tapers faster below the axis, nose curves toward viewer.
 p.visit(5,33,159,96,[&](float x,float y,Texel& q){
  float u=(x-5)/154;
  if(u<=0||u>=1)return;
  float r=28.2f*std::sqrt(std::max(0.f,1-sq(2*u-1)))*(1.30f-.70f*u);
  float axis=61.8f+10.5f*u;
  r+=.23f*noise(x*.38f,y*.12f)+.60f*noise(x*.083f,y*.019f);
  float v=(y-axis)/r;
  if(std::abs(v)>=1)return;
  float z=std::sqrt(1-v*v);
  float facing=std::sqrt(1-sq(2*u-1));
  float ridge=(x-z*(10-u*11)-6)/23.5f;
  float cloth=(std::asin(v)+2.97f+z*.08f)/.36f;
  float n=std::sin(cloth*6.283f)*.025f+std::sin(ridge*6.283f)*.013f;
  float nl=-v*.82f+.72f*(1-2*u)*z-.16f*facing*z+n;
  float f=.17f+.09f*(1-u)-.07f*v+.1f*bell((v-.78f)/.29f)-.12f*u
          +.27f*ramp(.10f,.83f,nl)+.56f*ramp(.57f,.99f,nl)
          +.18f*bell((nl-.87f)/.08f)-.16f*bell((v+.27f)/.15f);
  f+=.068f*noise(x*.21f,y*.16f)+.041f*rnd.s()+.065f*noise(x*.041f,y*.05f);
  f+=.29f*ramp(-.57f,-.99f,v)*ramp(.6f,.29f,u);
  f+=.055f*noise(x*.66f,y*.08f)*ramp(.52f,-.88f,v);
  f+=.09f*band(cloth+.09f,.060f)-.15f*band(cloth,.051f)
    +.12f*band(ridge+.054f,.044f)-.25f*band(ridge,.030f);
  f+=.09f*band(ridge-.038f,.017f)*band(y/2.5f,.19f);
  f-=.19f*bell((x-88)/18)*ramp(-.35f,-.82f,v);
  f-=.15f*bell((x-83)/2.0f);
  C col=mix(C{20,46,58},lit,unit(.034f+.81f*f));
  col=col+C{0,7,12}*(1-unit(f));
  q.put(col);
 });
 // Lit longitudinal battens break up the crest.
 p.poly({{16,47},{34,39},{43,38},{52,39},{71,40},{65,40},{35,41}},lit,.82f);
 p.line(19,48,38,40,1.06,lit,.97);p.line(19,47,24,41,.7,shell,.65);
 p.line(24,41,31,41,.38,lit,.8);p.line(39,39,56,38,.63,lit,.95);
 p.line(12,45,16,50,.6,lit,.88);
 p.line(11,46,11,51,.6,shell,.93);
 p.line(5.7,58,9,51,.8,lit,.72);
 p.line(42,91,61,92,.86,dusk,.63); p.line(113,89,126,86,.73,dusk,.75);
 p.poly({{134,73},{150,70},{170,74},{147,76}},slate);
 p.line(135,72,153,71,.45,lit,.45);
 // Porthole glass, brass ring and bolts.
 for(int i=0;i<2;++i){
  float x=96+i*18,y=63+i*1.5;
  p.ellipse(x+1.5,y+1,6.1,8,dusk,.7f);
  p.ellipse(x,y,5.9,7.7,shell);p.ellipse(x+.4,y+.5,5.8,7.35,dusk);
  p.ellipse(x,y,4.37,5.81,{143,151,138});
  p.ellipse(x-1.05,y-1.08,2.74,4.68,lit,.37);
  p.line(x-2.1,y-3.5,x-1.74,y-1.3,.6,lit,.85);
  for(int k=0;k<9;++k){float a=.698f*k;p.ellipse(x+5.2*std::cos(a),y+6.9*std::sin(a),.36,.51,shell);}
 }
 p.blur(.52f);
 return p;
}
inline void aircraft(Gate g,float frame){
 if(frame>110)return;
 static const Plate p=airship();
 float f=frame/12;
 float x=key(f,{930,943,960,983,1011,1046,1090,1145,1215,1304,1417});
 float y=key(f,{175,169,163,159,153,148,143,137,130,123,116});
 float k=key(f,{1,1.074,1.17,1.28,1.405,1.55,1.75,1.96,2.20,2.50,2.9});
 p.draw(g,x-5*k,y-62*k,k,.82f+.13f*ramp(0,91,frame));
 // The drive is seen almost edge-on. Integrate two short propeller arcs
 // over the shutter interval against the stationary housing.
 if(x+110*k<1280){
  Plate drive(12,24,3);
  for(float t:{-.22f,0.f,.22f}){
   float phi=(frame+t)*.78f;
   float u=2*std::sin(phi),v=7*std::cos(phi);
   drive.line(6-u,12-v,6+u,12+v,.77f,{39,66,78},.19f);
   drive.line(6-u-.62f,12-v,6+u-.62f,12+v,.36f,{208,224,218},.23f);
  }
  drive.blur(.45f);drive.draw(g,x+(119-5-6)*k,y+(107-62-12)*k,k);
 }
}

// Pearly fish. The crescent fins are thin, with a series of nearly transparent
// rays leading aft. Arc length along the body drives the travelling tail wave.
inline Plate silver(){
 Plate p(126,74,3);
 C pearl{244,246,235},shade{88,123,142},deep{49,82,99};
 Seed rand{953};
 auto fin=[&](V root,V start,V tip,float a){
  for(int i=0;i<26;++i){
   float t=i/25.f;
   V v=start*(1-t)+tip*t;
   float weight=a*std::sqrt(t+.1f);
   p.line(root.x,root.y,v.x,v.y,.55,mix(shade,pearl,.35+.33*rand()),weight);
   p.line(root.x,root.y,v.x,v.y,.14,pearl,weight*.54);
  }
 };
 p.poly({{32,28},{38,17},{47,10},{59,8},{54,13},{62,20},{67,29}},pearl,.29f);
 fin({38,25},{66,24},{58,8},.55);
 p.line(33,25,45,11,.8,pearl,.54);p.line(45,11,58,8,.65,pearl,.45);
 p.poly({{74,31},{89,29},{100,20},{115,15},{109,22},{103,32},{102,37},{107,45},{117,55},{104,52},{92,46},{84,43},{75,43}},pearl,.37f);
 fin({84,36},{100,36},{115,15},.44);
 fin({84,36},{101,37},{116,55},.43);
 p.line(90,29,114,15,.73,pearl,.78);p.line(89,44,114,55,.63,pearl,.48);
 p.poly({{67,42},{71,51},{90,56},{83,43}},pearl,.38);
 fin({68,43},{82,44},{88,55},.41);
 p.poly({{38,51},{46,62},{55,64},{50,52}},pearl,.39);
 fin({42,49},{50,51},{54,64},.4);
 p.visit(5,17,96,59,[&](float x,float y,Texel& q){
  float u=(x-5)/91;
  float axis=37.f-1.7f*bell((u-.38f)/.26f);
  float r=17.8f*std::pow(unit(1-sq(2*u-1)),.68f)*(1.55f-1.23f*u)+2.9f*ramp(.62f,.94f,u);
  float v=(y-axis)/r;
  if(std::abs(v)>1)return;
  float z=std::sqrt(1-v*v);
  float a=std::asin(v)*5.68f,b=(x+z*(6-9*u))/3.2f+std::floor(a)*.5f;
  float scales=(band(a+.23f*sq(frac(b)-.5f)*4,.146f)*.12f+band(b,.15f)*.070f);
  scales+=.095f*noise(std::floor(b),std::floor(a))+.10f*rand.s();
  float diffuse=.45f-.23f*v+.14f*std::cos((v+.43f)*4.3f)
               +.53f*bell((v+.73f)/.2f)+.21f*bell((v-.90f)/.23f)
               +.15f*bell((x-12)/9)+.33f*noise(x*.092f,y*.107f)
               -.14f*bell((x-53)/22)-.08f*bell(v/.15f);
  float gill=x-27.f-5*z;
  diffuse+=.14f*bell((gill+2)/1.9f)-.16f*bell(gill/1.26f);
  diffuse+=.12f*noise(x*.31f,y*.42f)+.15f*noise(x*.16f,y*.061f)
        -.09f*band((x+y*.28f)/13.f,.19f)*bell((v+.20f)/.61f);
  diffuse+=scales*1.48f*ramp(.18f,.37f,u);
  C c=mix(shade,pearl,unit(diffuse));
  q.put(c,1-ramp(.895f,1,u));
 });
 p.ellipse(21,33,3.7,4.2,shade,.65f);
 p.ellipse(20.4,32,3.3,3.4,pearl,.57f);p.ellipse(20.4,32.7,2.42,2.6,deep,.98f);p.ellipse(19.4,31.6,.9,.9,pearl);
 p.line(5,39,15,40,.58,deep,.4);p.line(6,40,12,41,.60,pearl,.88);
 p.poly({{31,40},{41,40},{54,54},{45,53},{35,49}},pearl,.47f);
 fin({33,40},{42,42},{55,54},.43);
 p.line(33,40,49,47,.44,pearl,.47);
 p.blur(.83f);
 return p;
}
inline void fish(Gate g,float x0,float y0,float length,float slope,float strength,float phase,float seed){
 static const Plate p=silver();
 float k=length/110.f,sz=std::abs(k);
 float x1=x0+length;
 int xa=max(0,int((min(x0,x1)-sz*17)*g.sc)),xb=min(g.W,int((max(x0,x1)+sz*17)*g.sc)+1);
 int ya=max(0,int((y0-65*sz)*g.sc)),yb=min(g.H,int((y0+65*sz)*g.sc)+1);
 if(xa>=xb||ya>=yb)return;
 float roll=std::sin(.78f*phase);
 float breadth=.994f+.108f*std::sin(seed*53.f);
 float fin=1.01f+.17f*std::sin(seed*31.f);
 float blur=.24f+.73f/std::max(.28f,sz);
 float sheen=phase*.48f;
 float hue=std::cos(seed*13.f);
 float distant=ramp(.50f,.27f,sz);
 for(int i=xa;i<xb;++i){
  float u=((i+.5f)/g.sc-x0)/k;
  float t=unit(u/110);
  float wave=std::sin(phase-3.9f*t);
  float shift=3.4f*std::sin(phase-.8f)*sq(t)+wave*(2.f+2.f*t)*t;
  float w=u+sq(t)*(1.2f+7.f*wave*wave);
  float axis=slope*u+shift;
  float depth=(breadth+.080f*roll+.12f*t*wave)*(1+ramp(.69f,.98f,t)*(fin-.98f));
  float bend=.12f*wave+.12f*std::cos(seed+6*t);
  float bristle=.72f+.28f*std::cos(seed+11*t);
  float glimmer=std::sin(phase*.82f+u*.064f);
  for(int j=ya;j<yb;++j){
   float v=(((j+.5f)/g.sc-y0)/sz-axis)*depth;
   // The thin gas and scale layers refract the outline differently on
   // each fish. Distortion is carried with the body rather than the camera.
   float m=noise(.084f*w+seed,.13f*v+sheen*.17f);
   float n=noise(.37f*w,.36f*v+seed);
   float wp=w+5+bend*v+(m*2.8f+n*1.20f)*bristle;
   float vp=v+37+(m*2.3f+n*1.18f)*bristle;
   Texel q=p.at(wp,vp)*.40f+
           (p.at(wp-blur,vp-.54f*blur)+p.at(wp+blur,vp+.54f*blur)
          +p.at(wp+.51f*blur,vp-blur)+p.at(wp-.51f*blur,vp+blur))*.15f;
   if(q.a>0){
    float a=bell((v+7.f+5.f*glimmer)/8.f);
    float scaleTilt=noise(w*.25f+seed,v*.43f+sheen*.15f);
    float lustre=19.f*noise(.15f*w+sheen*.32f,.084f*v+seed)+13.f*scaleTilt;
    lustre+=(13+8*glimmer)*a*band(w*.097f+.023f*v+.12f*sheen,.20f);
    lustre+=5.0f*hue-7.f+9.f*n+16.f*m+7.f*bell((v+11)/4);
    q.c=q.c+(q.a*(3.3f*roll+5.5f*wave*std::abs(t-.45f)+lustre));
    float opacity=unit(strength*(.97f+.13f*n+.09f*m+.05f*glimmer));
    opacity*=1.f-.055f*distant;
    g.blend(i,j,q,opacity);
   }
  }
 }
}
inline void school(Gate g,float frame){
 float f=frame/24;
 float x=key(f,{443,431,416,396,370,340,307,255,184});
 float y=key(f,{278,279,289,314,358,423,505,581,666});
 float s=key(f,{1,1.059,1.132,1.238,1.35,1.535,1.74,2.00,2.25});
 float k=frame*.106f;
 auto one=[&](float dx,float dy,float len,float tilt,float a,float seed){
  float phase=k*(.78f+.24f*std::sin(seed))+seed;
  float xf=x+s*(dx+.78f*std::sin(phase*.71f));
  float yf=y+s*(dy+1.13f*std::sin(phase*.53f))+ramp(158,191,frame)*ramp(6,20,dy)*18.f;
  fish(g,xf,yf,-len*s,tilt+.017f*std::cos(phase*.5f),a,phase,seed);
 };
 one(2,-2,58,-.113f,.86f,1);
 one(-41,24,60,-.167f,.74f,5);
 one(-143,47,43,-.079f,.57f,3);
 one(-58,52,48,-.01f,.52f,11);
 one(12,24,34,-.05f,.63f,18);
 one(56,20,41,-.10f,.74f,34);
 if(frame>117)return;
 float xr=key(f,{1124,1158,1203,1260,1328,1412});
 float yr=key(f,{288,290,301,325,357,408});
 float sr=key(f,{1,1.064,1.16,1.282,1.46,1.64});
 fish(g,xr,yr,117*sr,-.035f,.85f,k*.63f,6.4f);
 fish(g,xr-55*sr,yr+38*sr,79*sr,.046f,.79f,k*.58f+4,5.f);
 fish(g,xr+95*sr,yr+38*sr,45*sr,-.05f,.58f,k+5,2.f);
}

// Staghorn colonies. Nodes in each branch deposit smoothly merged spheres
// in a local orthographic depth buffer. A second pass shades the exposed
// surface, testing light visibility against neighbouring branches.
struct Reef {
 int W,H;
 float s;
 std::vector<float> depth;
 Seed rnd;
 Reef(int w,int h,float sample,unsigned seed):W(w*sample),H(h*sample),s(sample),depth(W*H,-500),rnd{seed}{}
 void ball(float x0,float y0,float z,float radius){
  int l=std::max(0,int((x0-radius)*s)),r=min(W,int((x0+radius)*s+1)),
      t=std::max(0,int((y0-radius)*s)),b=min(H,int((y0+radius)*s+1));
  for(int j=t;j<b;++j)for(int i=l;i<r;++i){
   float c=radius*radius-sq((i+.5f)/s-x0)-sq((j+.5f)/s-y0);
   if(c<=0)continue;
   float h=std::sqrt(c)+z;
   auto& d=depth[j*W+i];
   float k=radius*.43f;
   d=max(h,d)+sq(max(0.f,k-std::abs(h-d)))*(.25f/k);
  }
 }
 void shoot(float x,float y,float z,float turn,float reach,float r0,float r1,int forks,int level){
  float spin=rnd.s(),zstep=.22f*rnd.s(),length=0;
  float frequency=4+6*rnd();
  int n=0;
  while(length<reach){
   float u=length/reach;
   float r=(1-u)*r0+u*r1;
   r*=1+.18f*bell((u-.96f)/.06f)+.065f*std::sin(u*frequency*2);
   float theta=turn+.16f*std::cos(frequency*u+spin*9)+spin*.23f*u;
   if(level>0&&n<forks&&u>.19f+.77f*(n+.16f)/forks){
    float bend=theta+(.39f+.72f*rnd())*((n%2)?-1:1);
    float len=reach*(.24f+.30f*rnd())*(1.16f-.64f*u);
    ++n;
    shoot(x,y,z,bend,len,r*.67f,std::min(r1*.63f,r*.6f),3,level-1);
   }
   ball(x,y,z,r*(.96f+.10f*rnd()));
   int lumps=std::max(2,int(r*.82f));
   for(int k=0;k<lumps;++k){
    float az=rnd()*6.283185f;
    float rr=r*(.13f+.37f*rnd());
    float v=r*(.88f+rnd()*.23f)-rr*.337f;
    float perp=std::sin(az)*v;
    ball(x+std::cos(theta)*perp,y+std::sin(theta)*perp,z+std::cos(az)*v,rr);
   }
   float stride=.30f*r+.15f;
   x+=std::sin(theta)*stride;y-=std::cos(theta)*stride;z+=zstep*stride;
   length+=stride;
  }
 }
 void stem(float x,float y,float z,float x1,float y1,float r0,float r1,int forks=3,int level=1){
  shoot(x,y,z,std::atan2(x1-x,y-y1),std::hypot(x1-x,y-y1),r0,r1,forks,level);
 }
 void fan(float x,float y,float z,float rad,float width,int n,int level,float scale){
  for(int i=0;i<n;++i){
   float turn=(2.f*i/(n-1)-1)*width+.088f*rnd.s();
   shoot(x+rnd.s()*rad*.10f,y+rnd.s()*rad*.10f,z+rnd.s()*rad*.19f,
         turn,rad*(.70f+.34f*rnd()),scale*rad*.091f,scale*rad*.032f,4,level);
  }
 }
 Plate scatter(float sx,float foot,float feather,float blur){
  Plate p(W/s,H/s,s);
  auto read=[&](int i,int j){return depth[std::clamp(j,0,H-1)*W+std::clamp(i,0,W-1)];};
  for(int j=0;j<H;++j)for(int i=0;i<W;++i){
    float z=read(i,j);
    if(z<-300)continue;
    float x=i/s,y=j/s;
    auto grad=[&](int dx,int dy){
     return std::clamp(read(i-dx,j-dy)-read(i+dx,j+dy),-5.f,5.f)*s*.5f;
    };
    float nx=grad(1,0)*.4f+grad(2,0)*.20f+grad(3,0)*.067f;
    float ny=grad(0,1)*.4f+grad(0,2)*.20f+grad(0,3)*.067f;
    float nz=1/std::sqrt(1+nx*nx+ny*ny);
    float lam=(nx*sx-ny*.68f-.18f)*nz;
    float shadow=1.f,ao=0;
    for(int m=-1;m<=1;++m){
     float occ=0;
     for(float d=1.5;d<45;d*=1.78f){
      float h=read(i+int(d*s*(sx+m*.36f)),j-int(d*s*(.72f-m*sx*.32f)));
      occ=max(occ,ramp(-.7f,.55f,(h-z)/d-.16f));
     }
     shadow-=occ*.333f;
    }
    for(int m=0;m<8;++m){
     float a=m*.7854f;
     for(float d:{3.f,10.f,23.f}){
      float h=read(i+int(d*s*std::sin(a)),j+int(d*s*std::cos(a)));
      ao+=ramp(-.5f,1.f,(h-z)/d)*.04166f;
     }
    }
    float r=noise((x+.37f*z)*.27f,(y-.26f*z)*.22f)*.11f+.078f*rnd.s();
    float light=.13f+.28f*shadow+.21f*ramp(.62f,-.44f,ny*nz)
              +.49f*std::max(0.f,lam)*(.28f+.72f*shadow)
              +.15f*sq(1-nz)-.49f*ao+r;
    float fade=ramp(foot,foot-feather,y+20*noise(.027f*x,.027f*y));
    float f=unit(light*.99f+.25f*ramp(foot,foot-142,y)+.04f*shadow
      -.12f*ramp(foot-112,foot,y));
    C col=mix(C{34,72,95},C{247,249,238},f);
    float sheen=ramp(.48f,.88f,lam)*shadow;
    col=col+C{43,39,23}*sheen;
    col=col+C{0,11,14}*(4*(1-f)*f);
    p(i,j).put(col,fade);
  }
  p.blur(blur);
  return p;
 }
};
inline Plate west(){
 Reef r(257,246,2,77281);
 r.stem(108,220,-15,86,133,32,21,0);
 r.stem(90,171,-4,54,56,10,4,5);
 r.stem(83,134,-7,38,69,10,4,4);
 r.stem(92,125,-10,115,37,12,6,4);
 r.stem(78,125,-3,80,30,8,4,3);
 r.stem(89,186,4,155,75,13,6,4);
 r.stem(112,180,10,184,91,10,5,3);
 r.stem(139,167,9,222,136,10,3.8f,4);
 r.stem(114,165,8,205,171,8,3.7f,3);
 r.stem(101,165,11,48,95,9,4,3);
 return r.scatter(.75f,228,82,.85f);
}
inline Plate southWest(){
 Reef r(198,193,2,6932);
 r.stem(99,157,-10,79,62,26,14,4);
 r.stem(101,156,-7,123,41,19,11,5);
 r.stem(112,115,10,140,61,14,9,3);
 r.stem(115,125,2,146,84,10,7,3);
 r.stem(99,160,10,66,79,19,8,3);
 return r.scatter(.69f,163,79,1.02f);
}
inline Plate east(){
 Reef r(300,234,2,1877);
 r.stem(145,183,-10,157,43,18,8,4);
 r.stem(141,177,2,82,77,17,8,4);
 r.stem(124,164,7,34,88,13,7,3);
 r.stem(95,135,8,57,75,10,5,3);
 r.stem(112,154,2,113,63,12,8,4);
 r.stem(143,172,-3,209,48,16,8,4);
 r.stem(148,175,9,180,67,13,7,4);
 r.stem(180,142,-3,234,80,11,7,3);
 r.stem(121,192,19,70,157,13,7,3);
 r.stem(138,159,4,129,97,10,6,3);
 return r.scatter(-.71f,204,95,1.f);
}
inline Plate south(){
 Reef r(243,146,3,822);
 r.fan(48,67,-7,53,.83f,10,1,.92f);
 r.fan(86,100,5,58,1.2f,8,1,.98f);
 r.fan(104,91,2,68,.65f,7,1,1.1f);
 r.fan(160,100,-3,61,1.22f,10,1,1.06f);
 return r.scatter(.58f,119,56,.60f);
}
inline Plate northEast(){
 Reef r(158,130,3,201);
 r.fan(75,89,1,67,1.24f,10,1,1.45f);
 return r.scatter(-.61f,113,61,.74f);
}
inline void corals(Gate g,float t){
 static const Plate a=west(),b=southWest(),c=east(),d=south(),e=northEast();
 float f=t/24;
 float k=key(f,{1,1.065,1.15,1.27,1.434,1.623,1.87,2.09,2.35});
 if(t<145){
  float x=key(f,{86,48,1,-55,-124,-214,-314,-423});
  float y=key(f,{237,234,240,256,281,329,395,473});
  a.draw(g,x-106*k,y-33*k,k,.94f);
 }
 if(t<190){
  float x=key(f,{205,177,141,94,33,-43,-132,-247,-376});
  float y=key(f,{406,415,436,474,534,608,703,804,920});
  b.draw(g,x-71*k,y-58*k,k,.9f);
 }
 if(t<168){
  float x=key(f,{1140,1171,1210,1260,1329,1411,1515,1638});
  float y=key(f,{361,368,385,418,469,541,622,710});
  c.draw(g,x-134*k,y-52*k,k,.9f);
 }
 float k2=key(f,{1,1.039,1.086,1.15,1.21,1.30,1.39,1.51,1.64});
 if(t<179){
  float x=key(f,{484,478,469,459,447,434,412,386,347});
  float y=key(f,{407,417,439,476,533,612,709,810,924});
  d.draw(g,x-104*k2,y-26*k2,k2,.83f);
 }
 float x=key(f,{976,989,1006,1027,1051,1081,1127,1178,1238});
 float y=key(f,{353,361,381,415,469,541,623,703,796});
 e.draw(g,x-74*k2,y-21*k2,k2,.82f);
 if(t<158){
  auto shoal=[&](float dx,float dy,float size,float lag){
   fish(g,x+dx*k2,y+(dy+.93f*std::sin(t*.088f+lag))*k2,size*k2,.1f,.69f,t*.157f+lag,lag);
  };
  shoal(-7,73,29,1);shoal(14,70,31,3);shoal(42,77,27,5);shoal(7,93,28,7);shoal(54,53,24,9);
 }
}

// The harbour sits behind strata of bluish haze. Its six blocks of detail
// progressively resolve from the distant shore up to the glass towers.
inline Plate harbour(){
 Plate p(1292,212,2);
 Seed rand{13881};
 // Horizon y=642 at local y=117.
 auto shore=[](float y){
  return 187.f+229*bell((y-153)/25)+42*noise(.023f*y,4.3f)+17*noise(.17f*y,7.2f);
 };
 p.visit(0,73,1292,212,[&](float x,float y,Texel& q){
  float f=ramp(112,192,y),v=bell((x-738)/463);
  float d=x-shore(y);
  float coast=ramp(-4,4,d)*ramp(115,133,y),waves=noise(x*.087f,y*.76f);
  float air=5*noise(x*.018f,y*.04f);
  C sea=mix(C{67,108,131},C{7,45,69},f)+bell((x-280)/151)*18+7*waves;
  C land=mix(C{68,108,122},C{9,35,48},f)+6*v+17*waves+19*noise(x*.044f,y*.31f);
  C c=mix(sea,land,coast)+air+31*bell(d/2)*ramp(118,135,y)+(-11)*bell(x/175);
  q.put(c,ramp(81,131,y+air) * (.72f+.28f*ramp(115,141,y)));
 });
 auto block=[&](float x,float y,float w,float h,float k){
  float edge=x+w*(.37f+.42f*rand());
  float r=x+w,top=y-h;
  float step=w*(.085f+rand()*.055f);
  float exposure=rand.s()*17;
  C base={6,26,38};
  base=base+exposure+9;
  float sun=rand.s();
  C left=base+18*sun;
  C right=base+(31+rand.s()*20);
  C roof=base+(34+rand.s()*46);
  float fog=unit(.86f-.91f*k);
  C haze={64,98,119};
  float a=.43f+.57f*ramp(121,148,y);
  float warm=rand();
  if(warm>.89)left=left+C{15,2,2};
  float depth=std::min(w*.245f,(y-117)*.051f);
  p.visit(x,top-1,r,y,[&](float u,float v,Texel& q){
   if(u<x||u>r||v<top||v>y)return;
   C c=u<edge?left:right;
   if(v<top+depth)c=roof;
   else{
    float i=std::floor((u-x)/(step+.1f)),j=std::floor((v-top)/(step+.15f));
    c=c+noise(i,j)*(19+18*k)+noise(.5f*i,2)*(10+29*k);
   }
   c=c+rand.s()*10;
   q.put(mix(c,haze,fog),a);
  });
 };
 // Squares on a grid in perspective. Thin ribbons of light indicate water
 // traffic routes and street gaps between blocks.
 for(float y=119;y<210;y+=std::max(.62f,(y-116)*.054f)){
  float k=unit((y-117)/83),coast=shore(y);
  if(rand()<.42f){
   float x=coast-4-rand()*rand()*46;
   p.line(x,y,x+4+22*k,y-.67f,.4f,{109,133,144},.39f);
  }
  if(rand()<.55f){
   p.line(coast-rand()*28,y,coast+22,y-.3f,1.05f,{19,47,62},k*.81f);
   p.line(coast-rand()*31,y-1,coast+9,y-1,.44f,{137,157,156},k*.88f);
  }
  for(float x=coast;x<1292;){
   float w=(.2f+.8f*rand())*(1.27f+18*k);
   float h=(1.0f+19*k)*(.2f+.88f*sq(rand()));
   if(rand()<.052f)h*=1+rand()*1.8f;
   block(x,y+rand(),w,h,k);
   x+=w+rand()*(.66f+k*2.7f);
  }
 }
 auto tower=[&](float x,float top,float w,float seam,int type,float exposure){
  // Metal curtain wall: alternate horizontal louvers and glass mullions.
  x+=6;top-=525;
  float pitch=type==2?1.89f:type==1?3.8f:2.4f;
  float offset=rand();
  C tint=type==2?C{19,45,64}:type==1?C{7,24,33}:C{11,37,46};
  C haze={76,118,136};
  float rim=rand()*24;
  p.visit(x,top,x+w,210,[&](float u,float v,Texel& q){
   float t=(u-x)/w;
   if(v<top||t<0||t>=1)return;
   float fog=.06f+.57f*ramp(179,52,v);
   float sy=(v-top)+std::abs(t-seam)*.86f;
   C c=tint+exposure+noise(u*.12f,sy*.06f)*11;
   float pane=std::floor((u-x)/pitch),row=std::floor(sy/2.23f);
   float silver=hash(741+int(x*211)+int(pane)*13+int(row)*217)%919==0?105:0;
   c=c+noise(pane+offset,row)*16+noise(pane*.57f,offset)*16+rand.s()*7+silver;
   if(t>seam)c=c+rim+noise(t*7,.4f)*18+22*bell((t-seam-.083f)/.10f);
   c=c+band((u-x)/pitch,.12f)*(type==1?24:9)+band(sy/2.28f,.12f)*(type==1?9:17);
   c=c+20*bell((u-x-w*seam)/.6f)+28*bell((x+w-u)/.6f)+36*bell((sy-1)/.75f);
   c=c+(-14)*band(sy/15,.042f);
   if(type==2)c=c+17*bell((u-x-3)/1.1f);
   q.put(mix(c,haze,fog));
  });
  for(int j=0;j<5;++j){
   float u=x+rand()*w,h=rand()*2;
   p.box(u,top-h,u+1+rand()*1.5f,top+.25f,mix(tint,haze,.62f));
  }
 };
 // Distinctive crenellations, masts and the stepped eastern towers.
 tower(490,624,31,.829f,1,4);
 p.line(523,99,523,206,.63f,{116,143,157},.76f);
 tower(651,661,18,.61f,1,4);
 tower(641,678,13,.82f,0,-1);
 tower(551,679,21,.61f,2,-2);
 p.poly({{557,154},{567,128},{579,154}},{36,62,75});
 p.poly({{568,129},{579,154},{575,154}},{103,127,137});
 p.line(567,131,567,121,.53f,{80,114,129});
 p.line(579,149,579,118,.41f,{66,100,114});
 tower(768,609,28,.49f,0,2);
 tower(775,600,11,.66f,1,3);
 tower(769,615,14,.82f,1,4);
 p.line(788,77,788,32,.53f,{56,90,105},.73f);
 p.line(789,79,789,49,.23f,{137,157,164},.65f);
 tower(950,599,17,.72f,1,2);
 tower(942,624,12,.73f,2,-4);
 tower(920,654,15,.82f,1,1);
 tower(824,671,35,.77f,2,-3);
 tower(804,655,39,.51f,1,-4);
 tower(850,693,25,.73f,2,1);
 tower(409,668,44,.63f,1,1);
 tower(379,688,25,.38f,2,-1);
 tower(933,682,26,.43f,1,0);
 tower(1083,673,29,.65f,2,-3);
 tower(1111,697,13,.78f,0,6);
 for(float x=200;x<1292;){
  float w=8+34*rand();
  if(rand()<.72f)tower(x,701+22*rand(),w,.25f+rand()*.61f,int(3*rand()),rand.s()*14);
  x+=w+rand()*52;
 }
 // Blue veiling light over the far shore compresses contrast.
 for(auto& q:p.p)q.c=mix(q.c,C{42,85,108}*q.a,.149f);
 p.blur(.49f);
 return p;
}
inline void skyline(Gate g,float frame){
 if(frame>111)return;
 static const Plate p=harbour();
 float f=frame/12;
 float k=key(f,{1,1.018,1.037,1.061,1.087,1.117,1.15,1.187,1.229,1.276,1.33});
 float y=key(f,{600,608,619,633,652,674,700,731,768,808,851});
 p.draw(g,672-(672+6)*k,y-75*k,k);
}
inline void draw(unsigned char* rgb,int w,int h,double frame){
 Gate g{rgb,w,h,w/1280.f};
 skyline(g,frame);
 corals(g,frame);
 school(g,frame);
 aircraft(g,frame);
}
} // namespace world
