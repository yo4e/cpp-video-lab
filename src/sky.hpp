#pragma once
#include <cmath>
#include <vector>
#include <cstdio>
#include <algorithm>
#include <cstdint>
#include <thread>
#include <array>

// The aperture in the cloud ceiling is modelled as three banks plus a broken veil of scud.
// World space is in units of the image at t=0. z increases towards the lens.
namespace sky {
using std::min; using std::max;
inline float clamp(float x){return min(1.f,max(0.f,x));}
inline float smooth(float x){x=clamp(x);return x*x*(3-2*x);}
inline float mix(float a,float b,float t){return a+t*(b-a);}
inline float sq(float x){return x*x;}
inline float ex(float a){return a>16?0.f:std::exp(-a);}
struct V {
 float x,y,z;
 V operator+(V b)const{return {x+b.x,y+b.y,z+b.z};}
 V operator-(V b)const{return {x-b.x,y-b.y,z-b.z};}
 V operator*(float v)const{return {x*v,y*v,z*v};}
};
inline V mix(V a,V b,float t){return a+(b-a)*t;}
inline unsigned char u8(float v){return (unsigned char)max(0.f,min(v+.5f,255.f));}
inline V pixel(const unsigned char *p){return {float(p[0]),float(p[1]),float(p[2])};}
inline void put(unsigned char *p,V v){p[0]=u8(v.x);p[1]=u8(v.y);p[2]=u8(v.z);}
inline uint32_t hash(uint32_t x){
 x^=x>>16;x*=0x7feb352d;x^=x>>15;x*=0x846ca68b;x^=x>>16;return x;
}
inline float randf(uint32_t x){return (hash(x)>>8)*(1.f/16777216.f);}
template<class F>void rows(int n,F fn){
#ifdef ONE_CORE
 for(int y=0;y<n;++y)fn(y);
#else
 std::thread other([&]{for(int y=1;y<n;y+=2)fn(y);});
 for(int y=0;y<n;y+=2)fn(y);
 other.join();
#endif
}
template<size_t N>float key(float f, const float (&a)[N],float step=24){
 float t=std::clamp(f/step,0.f,float(N-1)-.0001f);
 int k=int(t);t-=k;
 float b=a[k],c=a[k+1],d=k>0?a[k-1]:2*b-c,e=k+2<int(N)?a[k+2]:2*c-b;
 return b+.5f*t*(c-d+t*(2*d-5*b+4*c-e+t*(3*(b-c)+e-d)));
}
struct Noise {
 // Wrapped lattice, including a one-voxel apron. The offset keeps indices positive.
 static constexpr int S=64,L=S+1;
 std::vector<float> n;
 Noise():n(L*L*L){
  for(int z=0;z<L;z++)for(int y=0;y<L;y++)for(int x=0;x<L;x++)
   n[x+L*(y+L*z)] = 2*randf(719+((x%S)+S*((y%S)+S*(z%S))))-1;
 }
 float operator()(float x,float y,float z)const{
  x+=384;y+=384;z+=384;
  int i=int(x),j=int(y),k=int(z);x-=i;y-=j;z-=k;
  x*=x*(3-2*x);y*=y*(3-2*y);z*=z*(3-2*z);
  const float* p=n.data()+(i&63)+(j&63)*L+(k&63)*L*L;
  auto bi=[=](const float *p){return mix(mix(p[0],p[1],x),mix(p[L],p[L+1],x),y);};
  return mix(bi(p),bi(p+L*L),z);
 }
};
inline Noise noise;
struct Field{
 static constexpr int nx=350,ny=272,nz=96,stride=nx*ny;
 static constexpr float h=4,ox=-56,oy=-240,oz=-192;
 int layer;
 std::vector<float> shape,field,light,ambient,fill;
 unsigned seq;
 Field(int l):layer(l),shape(stride*nz,-180),seq(8994+l*812){layout();}
 float rng(){return randf(seq++);}
 void body(float x,float y,float z,float rx,float ry,float rz,int depth=2){
  // Metaball union of nested convective lobes, before turbulent displacement.
  float r=min({rx,ry,rz});
  auto range=[](float x,float r,float o,int n){
   return std::pair<int,int>(max(0,int((x-r*1.45f-o)/h)),min(n,2+int((x+r*1.45f-o)/h)));
  };
  auto u=range(x,rx,ox,nx),v=range(y,ry,oy,ny),w=range(z,rz,oz,nz);
  for(int k=w.first;k<w.second;k++)for(int j=v.first;j<v.second;j++){
   float d=1.f-sq((oy+h*j-y)/ry)-sq((oz+h*k-z)/rz);
   int b=j*nx+k*stride;
   for(int i=u.first;i<u.second;i++){
    float a=(d-sq((ox+h*i-x)/rx))*(.53f*r);
    float &old=shape[b+i];
    float s=std::max(0.f,1.f-std::abs(old-a)/5.f);
    old=max(a,old)+1.25f*s*s;
   }
  }
  if(!depth||r<7)return;
  int count=depth==2?13:8;
  for(int i=0;i<count;i++){
   float a=6.283f*rng(),b=1.4f*rng()-.47f,c=sqrtf(1-b*b);
   float f=.79f+.17f*rng(),scale=.21f+.32f*rng();
   float dx=x+rx*f*cosf(a)*c,dy=y+ry*f*sinf(a)*c,dz=z+rz*f*b;
   body(dx,dy,dz,scale*(rx*.64f+.36f*r),scale*ry*(.78f+.43f*rng()),scale*rz,depth-1);
  }
 }
 void layout(){
  if(layer==0){
   // Upper deck. Small breaks between the backlit wisps reveal the sun.
   body(190,-94,-46,215,112,86);body(421,-59,-16,134,98,99);
   body(606,-155,-10,186,102,70);body(772,-102,0,169,97,82);
   body(1087,-80,-32,240,127,104);body(968,29,-3,175,36,47);
   body(1009,109,-29,98,36,58);body(835,78,16,88,33,44);
   body(720,135,-20,60,24,34);body(585,113,-13,72,22,36);body(509,67,-26,78,33,40);
   body(307,130,-54,128,57,94);body(495,172,6,48,26,41);body(648,204,-28,61,27,38);
   body(616,63,-41,72,45,54);body(764,22,-33,51,47,50);body(463,189,-27,59,32,44);
   body(919,146,-32,61,39,39);body(814,166,-34,58,20,49);body(890,231,-13,66,43,68);
   body(698,157,-68,40,26,53);body(542,190,-51,45,24,32);
   body(498,-85,29,97,101,80);body(556,-61,54,85,41,79);body(720,-136,13,178,75,123);
   body(897,-77,56,110,93,65);body(799,-56,67,61,39,71);
   body(537,-152,-14,157,51,88);body(697,431,10,59,28,55);body(464,383,3,60,38,48);
   body(284,396,2,158,83,102);body(481,416,6,142,47,68);
   body(674,465,-32,136,67,80);body(875,409,-64,140,76,96);
   body(1118,316,-34,254,107,93);body(947,257,-10,73,44,50);
   body(415,58,41,61,37,47);body(387,182,56,64,43,49);body(535,103,63,41,35,43);
   body(326,115,12,65,79,54);body(449,-33,68,124,44,52);
   body(1020,86,84,105,36,47);body(1043,167,10,104,40,56);
   body(768,145,85,43,26,39);body(856,111,76,74,29,50);body(832,8,44,74,24,58);
   body(651,96,63,52,29,33);body(735,46,64,63,24,33);
   body(507,392,43,86,54,78);body(596,419,12,105,39,43);
   body(369,472,-22,163,98,98);body(777,363,23,62,43,45);
   body(595,502,9,123,50,46);body(966,535,2,226,82,85);
   body(461,325,78,55,51,41);body(409,313,28,54,21,36);body(473,379,76,81,33,38);
   body(564,404,56,46,31,54);body(621,368,33,44,30,26);
   body(398,250,-22,51,32,37);body(798,358,68,55,32,48);body(912,259,0,64,34,55);
  }
  if(layer==1){
   // Walls of the spiral. Leave the middle open for the shafts.
   body(51,16,-8,167,187,98);body(228,0,-44,120,83,77);
   body(331,8,-3,91,35,45);body(186,140,11,56,91,68);
   body(85,302,-20,198,148,88);body(187,305,15,105,72,83);
   body(277,231,8,64,29,43);body(337,245,-11,32,17,28);
   body(314,392,-35,92,62,70);body(379,480,-8,116,63,83);
   body(535,511,-50,94,54,71);body(668,524,-6,103,66,72);
   body(844,523,-28,181,68,93);body(964,420,-27,112,68,79);
   body(1030,315,-16,95,75,97);body(1138,309,-21,85,123,105);
   body(1238,150,-3,62,122,74);body(1199,21,-7,126,57,91);body(1111,-24,-56,111,63,64);
   body(222,125,-64,46,102,72);body(301,43,-14,65,57,48);body(412,-57,0,99,73,81);
   body(320,284,54,33,18,35);body(252,329,62,69,39,66);body(350,442,20,68,40,54);
   body(418,489,16,106,48,60);body(760,524,39,95,58,60);body(588,516,27,105,51,73);
   body(512,471,-24,68,39,52);body(733,438,-57,93,52,60);body(914,405,15,65,58,82);
   body(1221,354,10,90,120,91);body(1111,157,-7,112,49,55);
   body(1082,38,22,74,45,64);body(987,-37,-6,88,50,61);body(1149,88,-25,70,46,71);
   body(725,655,-60,617,90,87,1);
   body(256,114,67,50,72,59);body(126,235,77,105,73,62);body(249,271,90,64,29,48);
   body(117,44,59,118,42,85);body(487,514,75,97,37,46);
   body(645,545,93,51,42,47);body(986,502,31,77,57,61);
   body(1156,204,68,40,89,61);body(1084,337,86,72,84,45);
   body(1096,66,71,79,35,54);body(918,403,63,52,71,63);
  }
  if(layer==3){
   // Scud across the opening. Shorter optical path lets the backlight flood
   // the small detached banks whilst the high, dense ceiling stays dark.
   for(int k=0;k<49;k++){
    float u=260+rng()*863, v=-123+rng()*136;
    float r=27+39*rng();
    body(u,v-.00034f*sq(u-710),rng()*116-77,r,.59f*r,.48f*r,1);
   }
   body(401,38,-38,76,26,33);body(462,90,-46,71,24,27);
   body(549,110,-17,52,18,28);body(608,79,16,35,17,19);
   body(682,136,-14,54,20,27);body(787,53,-2,54,21,27);
   body(873,81,35,61,27,19);body(934,42,12,65,32,26);
   body(798,116,-6,40,19,26);body(1006,118,-42,65,23,28);
   body(520,33,9,38,25,26);body(385,163,12,51,26,33);
   body(721,214,-24,48,16,14);body(530,212,11,57,23,28);
   body(625,179,-29,67,23,22);body(938,182,-14,44,13,23);
   body(274,202,-38,55,22,22);body(450,214,8,33,28,28);
   body(836,208,15,52,32,29);body(825,298,18,48,16,24);
   body(212,58,-23,124,49,57);body(169,123,40,107,78,47);body(294,163,-6,47,33,36);
   body(1121,102,-52,100,63,45);body(964,242,-50,80,42,45);
  }
  if(layer==2){
   body(-99,73,-10,85,168,94);body(51,395,-22,90,106,118);
   body(146,508,-22,89,64,88);body(239,530,2,72,39,50);body(324,550,-15,82,36,56);
   body(439,567,-48,90,44,67);body(546,590,-2,86,35,71);body(751,601,-43,128,42,72);
   body(955,560,3,127,63,94);body(1088,504,-34,120,70,84);body(1226,433,-8,119,136,97);
   body(1383,145,-22,75,161,99);body(109,663,16,259,109,101);
   body(1233,653,32,301,109,103);body(755,694,-11,461,85,74,1);
   body(96,484,46,71,46,60);body(1060,551,42,107,48,61);
   body(250,577,61,83,41,67);body(450,580,48,62,32,44);
  }
 }
 float sample(const std::vector<float>&a,float i,float j,float k)const{
  int x=int(i),y=int(j),z=int(k);i-=x;j-=y;k-=z;
  const auto *p=a.data()+x+y*nx+z*stride;
  auto bi=[=](const float *q){return mix(mix(q[0],q[1],i),mix(q[nx],q[nx+1],i),j);};
  return mix(bi(p),bi(p+stride),k);
 }
 void illuminate(){
  field.resize(shape.size(),-50);light.resize(shape.size(),1);ambient.resize(shape.size(),1);fill.resize(shape.size(),1);
  // Two bands of domain warping and a folded turbulence function erode the lobes.
  rows(nz-14,[&](int zz){
   int k=zz+7;
   for(int j=7;j<ny-7;j++)for(int i=7;i<nx-7;i++){
    int q=i+nx*j+stride*k;
    float x=(i+19*layer)*.061f,y=j*.061f,z=(k+12*layer)*.061f;
    float a=noise(x,y,z),b=noise(z+11,-x,y),c=noise(y,z,x+5);
    float u=2.53f*x+.41f*b,v=2.53f*y+.41f*c,w=z*2.53f+.41f*a;
    float p=noise(u,v,w),r=noise(w+2,u,v),s=noise(v,w+9,u);
    float d=sample(shape,i+4.44f*a+1.95f*p,j+4.4f*b+2.13f*r,k+4.2f*c+2.15f*s);
    if(d< -23)continue;
    float ed=std::abs(noise(2.11f*u+1.75f*r,2.11f*w+.4f*p,2.11f*v+.6f*s));
    float h=2.1f-8.f*std::abs(r)-4.4f*ed+5.3f*noise(1.48f*x,1.48f*y,1.48f*z+8);
    field[q]=min(22.f,d+h);
   }
  });
  std::vector<float>().swap(shape);
  // Integrate incoming radiance on tilted slices from the distant light toward
  // the viewer. A second sweep from above approximates diffuse sky irradiance.
  for(int k=1;k<nz-1;k++){
   float *p=light.data()+(k-1)*stride;
   for(int j=3;j<ny-3;j++)for(int i=3;i<nx-3;i++){
    int q=i+nx*j+k*stride;
    float dx=(685-ox-i*h)*.00255f,dy=std::clamp((82-oy-j*h)*.0062f,-1.76f,1.73f);
    if(layer==3){dy=std::clamp(2.f*dy,-1.81f,1.81f);dx*=1.18f;}
    float u=i+dx,v=j+dy;
    int ix=int(u),iy=int(v);u-=ix;v-=iy;
    const float *b=p+ix+iy*nx;
    float t=mix(mix(b[0],b[1],u),mix(b[nx],b[nx+1],u),v);
    float rho=smooth((field[q]+5.5f)/13);
    light[q]=t*ex(rho*(.39f+.107f*(dx*dx+dy*dy)));
   }
  }
  // Secondary bounce, biased towards the bright funnel overhead. Use a wide
  // scattering cone to keep the lee side of a cloud from going uniformly dark.
  for(int k=nz-2;k>0;k--)for(int j=2;j<ny;j++)for(int i=3;i<nx-3;i++){
   int q=i+j*nx+k*stride; const float *p=&fill[q+stride-2*nx];
   float a=std::clamp((i-183.f)*.012f,-1.f,1.f);
   float f=((1+a)*p[-2]+(1-a)*p[2]+p[0]+p[nx])*.25f;
   fill[q]=(.979f*f+.021f)*ex(.32f*smooth((field[q]+4)/11));
  }
  for(int k=1;k<nz-1;k++)for(int j=1;j<ny;j++)for(int i=2;i<nx-2;i++){
   int q=i+j*nx+k*stride; const float *p=&ambient[q-nx];
   float f=(p[-2]+p[2]+2*p[0])*.25f;
   ambient[q]=(.97f*f+.03f)*ex(.375f*smooth((field[q]+7)/14));
  }
 }
};
struct Cloud {
 struct Texel {float optical,lum;
  Texel operator*(float a)const{return {optical*a,lum*a};}
  Texel operator+(Texel a)const{return {optical+a.optical,lum+a.lum};}
 };
 int w,h;float scale;
 std::vector<Texel> tex;
 void generate(int layer,float quality){
  Field m(layer);m.illuminate();
  scale=quality*(layer==0?1.48f:layer==1?1.64f:1.22f);w=int(1296*scale);h=int(914*scale);
  tex.resize(w*h);
  rows(h,[&](int v){
   for(int u=0;u<w;u++){
    float x=u/scale-8,y=v/scale-186,i=(x-m.ox)/m.h,j=(y-m.oy)/m.h;
    float trans=1,lum=0,k=90-.7f*randf(v*154333+u);
    while(k>4 && trans>.007f){
     float d=m.sample(m.field,i,j,k);
     if(d< -6){k-=min(2.1f,-d*.097f);continue;}
     float z=(k+13*layer)*m.h;
     float a=noise(.145f*x,.145f*y,.145f*z);
     float b=noise(.298f*z+.4f*a,.298f*x,.298f*y);
     float c=noise(.586f*y,.586f*z,.586f*x);
     float t=d+.77f-2.15f*std::abs(a)+1.03f*b+.55f*c;
     float step=.43f;
     float density=smooth((t+4.8f)*.094f);
     if(density>.001f){
      float direct=m.sample(m.light,i,j,k),sky=m.sample(m.ambient,i,j,k);
      float fill=m.sample(m.fill,i,j,k);
      float lighting=.65f*direct+.225f*sky+.258f*fill;
      float kTop=smooth((180-y)/190);
      lighting-=kTop*.118f*sky;
      lighting*=.79f+.23f*noise(i*.045f,j*.052f,k*.042f)+.11f*noise(i*.129f,j*.115f,k*.119f);
      lighting*=1.f+(.46f-std::abs(a))*.034f+.011f*b+.009f*c;
      float weight=trans*(1-ex(.58f*density));
      lum+=weight*lighting;
      trans-=weight;
     }
     k-=step;
    }
    tex[u+w*v]={1-trans,lum};
   }
  });
 }
 Texel sample(float x,float y)const {
  x=std::clamp((x+8)*scale,0.f,float(w-2));y=std::clamp((y+186)*scale,0.f,float(h-2));
  int i=int(x),j=int(y);x-=i;y-=j;
  const auto *p=tex.data()+i+j*w;
  return (p[0]*(1-x)+p[1]*x)*(1-y)+(p[w]*(1-x)+p[w+1]*x)*y;
 }
};
struct Camera {
 float shift,zoom,cx,cy,frame;
 Camera(float f):frame(f){
  zoom=key(f,{1.f,1.06f,1.137f,1.23f,1.34f,1.48f,1.65f,1.88f,2.16f});
  shift=key(f,{0.f,-7.f,-5.f,9.f,38.f,85.f,141.f,192.f,230.f});
  cx=key(f,{685.f,681.f,677.f,674.f,679.f,683.f,683.f,680.f,684.f});
  cy=key(f,{43.f,38.f,43.f,64.f,104.f,141.f,178.f,221.f,263.f});
 }
};
struct Dome{
 Cloud decks[4];
 Dome(float quality=1){
  for(int n=0;n<4;n++){fprintf(stderr,"Tracing cloud bank %d/4\n",n+1);decks[n].generate(n,quality);}
 }
 void draw(unsigned char* rgb,int W,int H,double frame)const{
  Camera cam(frame);
  const float motion=frame/191.f;
  const float inv[]={1.f/(1.f+.37f*(cam.zoom-1)),1/cam.zoom,1/(1+.99f*(cam.zoom-1))};
  rows(H,[&](int v){
   float y=(v+.5f)*(720.f/H);
   float py[3];for(int k=0;k<3;k++)py[k]=(y-175-cam.shift)*inv[k]+175;
   for(int u=0;u<W;u++){
    float x=(u+.5f)*(1280.f/W);
    float dx=x-cam.cx,dy=y-cam.cy;
    float dist=sq(dx/479)+sq(dy/374);
    float softness=ex(1.2f*dist);
    float mid=ex(sq(dx/511)+sq((dy-161)/403));
    V col=mix({27,59,81},{92,139,159},mid);
    float wind=noise((x-700)*.009f*inv[1],py[1]*.008f,1.2f*motion);
    float roll=noise((x-700)*.009f*inv[1],py[1]*.008f,1.2f*motion+6.5f);
    float high=noise((x-700)*.026f*inv[1],py[1]*.034f,2.5f+.45f*motion);
    float fine=noise((x-700)*.072f*inv[1],py[1]*.091f,6.f+.82f*motion);
    for(int k=0;k<3;k++){
     float px=(x-700)*inv[k]+700;
     float adv=(k==0?7.f:k==1?4.f:2.5f)*motion;
     float tangent=(py[k]-315)*.00018f;
     float corr=4*high+1.51f*fine;
     auto p=decks[k].sample(px+adv*(wind-.83f)+1.51f*roll+corr*.57f,
       py[k]+adv*(roll+.45f)+2*wind+corr-(px-700)*tangent*.52f);
     float ambient=k==0?.34f:k==1?.0f:-.09f;
     V floor=mix({12,45,69},{76,123,148},clamp(mid*.78f+ambient));
     V top=k==0?V{225,226,213}:V{231,239,235};
     col=col*(1-p.optical)+floor*p.optical+(top-floor)*(p.lum*(k==0?.83f:k==2?1.01f:.95f));
    }
    float late=smooth((frame-43)/138);
    // Partly sunlit, higher-frequency density along the upper deck.
    if(dy<288){
     float lens=1.f/(1.f+.21f*(cam.zoom-1));
     float bx=(x-691)*lens+691+motion*(14*wind-19);
     float by=dy*lens+49+motion*(8*roll-9);
     auto sc=decks[3].sample(bx+6*wind+high*4+fine,by+8*roll+high*6+fine*2);
     float density=clamp(.56f+.12f*late+.27f*wind+.08f*high)*smooth((288-dy)/202);
     float l=ex(sq(dx/366)+sq((dy-65)/172));
     V g=mix({22,54,79},{124,142,144},l);
     col=col*(1-density*sc.optical)+g*(density*sc.optical)+V{158,153,138}*(density*sc.lum);
    }
    // Optical depth at the distant horizon.
    float fog=smooth((py[2]-444)/222);
    col=mix(col,V{59,97,119}+V{48,48,48}*mid,.91f*fog);
    float beamY=dy+148;
    float a=(dx+(dy*.075f))/max(86.f,beamY);
    float shafts=noise(6.5f*a+1.89f,motion*.53f,5)+.48f*noise(17*a+4.1f,-1,motion*.37f)
                 +.21f*noise(35*a+6.66f,2,motion*.57f);
    float vol=ex(sq(dx/377)+sq((dy-158)/248))*smooth((dy+60)/170);
    float scatter=clamp(.267f*softness+.308f*vol*(.72f+.81f*shafts));
    float bounce=ex(sq((dy-86)/190)+sq(dx/529));
    col=col+V{17,20,21}*(late*bounce)+V{9,13,14}*mid;
    float edge=1-smooth((dy-72)/232);
    float shadow=1-.147f*ex(sq((dx+299)/164)+sq((dy+47)/139))-.149f*ex(sq((dx-440)/146)+sq((dy-208)/86));
    col=col*shadow;
    col=col+V{1,1,1}*((high*2.6f+fine*1.4f+wind*8.f+roll*6.f)*(.27f+.73f*edge));
    float defocus=late*ex(sq((dy-59)/181)+sq(dx/458));
    col=col+V{15,9,6}*defocus;
    col=mix(col,{214,234,234},scatter);
    float veil=ex(sq(dx/(315+23*late))+sq(dy/(163+18*late)));
    col=mix(col,{265,235,207},.32f*veil)+V{48,39,31}*veil;
    col=col+V{10,5,-3}*ex(sq(dx/338)+sq(dy/152));
    float sun=ex(sq(dx/95)+sq(dy/88));
    col=col+V{41,34,20}*sun;
    float vign=1.f-.137f*sq((x-640)/640)-.245f*smooth((-dy-76)/175.f)-.31f*ex(sq((x-25)/232)+sq(y/182))*(1-late);
    const float tint=smooth((std::max({col.x,col.y,col.z})-203)/63);
    col.x-=tint*std::max(0.f,col.x-249)*.82f;
    col.y-=tint*std::max(0.f,col.y-248)*.84f;
    col.z-=tint*std::max(0.f,col.z-241)*.85f;
    col=col*vign;
    put(rgb+3*(u+v*W),col);
   }
  });
 }
};
}
