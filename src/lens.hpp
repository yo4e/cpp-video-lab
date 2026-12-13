#pragma once
#include "sky.hpp"

// Light transport after the taking lens, using a compact radiance approximation.
// The whiteout is an animated aperture flare. It is evaluated *after* exposure
// integration so the sub-pixel glints, bubble trails and kick all move together.
namespace lens {
using namespace sky;
struct Bloom {
 int w,h;
 std::vector<float> low,high;
 Bloom(const unsigned char *raw,int W,int H):w(W/4),h(H/4),low(w*h),high(w*h){
  for(int j=0;j<h;j++)for(int i=0;i<w;i++){
   float l=0,b=0;
   for(int y=j*4;y<j*4+4;y++)for(int x=i*4;x<i*4+4;x++){
    auto p=raw+3*(y*W+x);
    float v=.31f*p[0]+.58f*p[1]+.11f*p[2];
    l+=v;b+=sq(std::max(0.f,(v-187)*.015f));
   }
   low[j*w+i]=l/16;high[j*w+i]=b/16;
  }
  auto blur=[&](std::vector<float>& a,int r){
   std::vector<float> copy(w*h);
   for(int y=0;y<h;y++){
    float sum=a[w*y]*r;for(int i=0;i<r;i++)sum+=a[w*y+i];
    for(int x=0;x<w;x++){
     sum+=a[w*y+min(x+r,w-1)];copy[w*y+x]=sum/(2*r+1);
     sum-=a[w*y+max(0,x-r)];
    }
   }
   for(int x=0;x<w;x++){
    float sum=copy[x]*r;for(int i=0;i<r;i++)sum+=copy[x+i*w];
    for(int y=0;y<h;y++){
     sum+=copy[x+min(y+r,h-1)*w];a[x+w*y]=sum/(2*r+1);
     sum-=copy[x+max(0,y-r)*w];
    }
   }
  };
  for(int k=0;k<3;k++){blur(low,3);blur(high,5);}
 }
 float at(const std::vector<float>& v,int x,int y)const{
  float fx=std::clamp((x-1.5f)*.25f,0.f,float(w-2)),fy=std::clamp((y-1.5f)*.25f,0.f,float(h-2));
  int ix=fx,iy=fy;fx-=ix;fy-=iy;auto p=v.data()+ix+w*iy;
  return mix(mix(p[0],p[1],fx),mix(p[w],p[w+1],fx),fy);
 }
};
inline void particles(unsigned char *out,int W,int H,float frame){
 // Soft motes cross the focus plane. No per-frame reseeding.
 float t=frame/24,scale=W/1280.f;
 for(int n=0;n<780;n++){
  auto r=[n](int a){return randf(n*55u+7211+a);};
  float z=r(5),f=1+.086f*t*(z+.5f);
  float X=(r(1)*1480-740)*f+665+7*z*std::sin(n+t*.64f);
  float Y=(r(2)*1320-610)*f+308+sky::Camera(frame).shift*.82f+z*t*19;
  float d=(.36f+1.9f*sq(z))*scale;
  float a=(.022f+.24f*sq(r(3)))*(.54f+.45f*std::sin(2*t*r(6)+n))/(.91f+d*d);
  X=X*scale-.5f;Y=Y*scale-.5f;
  for(int y=max(0,int(Y-2*d));y<=min(H-1,int(Y+2*d));y++)for(int x=max(0,int(X-2*d));x<=min(W-1,int(X+2*d));x++){
   auto p=out+3*(x+y*W);
   put(p,mix(pixel(p),{235,247,242},a*ex((sq(x-X)+sq(y-Y))/sq(d))));
  }
 }
}
inline float roll(float x,float white){
 // Smooth highlight rolloff, with continuous slope at the knee.
 float k=white-25, d=max(x-k,0.f);
 return min(x,k)+d/std::sqrt(1+sq(d*.04f));
}
inline float flare(float frame){
 if(frame<=118||frame>=185)return 0;
 return clamp(key(frame-118,{0.f,.004f,.204f,.384f,.519f,.648f,.781f,.931f,1.f,.956f,.853f,.725f,.599f,.491f,.362f,.225f,.039f,0.f},4));
}
inline void finish(unsigned char *out,int W,int H,float frame,float hx,float hy,float radius,const float *coverage){
 Bloom bloom(out,W,H);
 auto src=std::vector<unsigned char>(out,out+W*H*3);
 float t=frame/24;
 float sun=flare(frame);
 sun*=1+.22f*smooth((frame-154)/20);
 float endLight=smooth((frame-169)/14);
 float rise=key(frame,{.026f,.052f,.073f,.055f,.035f,-.006f,.016f,.04f,0.f});
 float star=smooth((frame-118)/13)*smooth((185-frame)/11);
 float fx=681+2.f*std::sin(t*2),fy=key(frame,{34.f,27.f,35.f,48.f,73.f,92.f,132.f,167.f,181.f});
 float glint=key(frame,{.0f,.019f,.095f,.17f,.28f,.39f,.55f,.71f,.81f,.83f,.72f,.45f,.20f,.10f,.10f,.07f,.012f},12);
 float sx=hx-radius*(.29f-.15f*smooth((frame-60)/53)),sy=hy-radius*.84f;
 rows(H,[&](int j){
  float y=(j+.5f)*(720.f/H),dy=y-fy;
  for(int i=0;i<W;i++){
   auto dst=out+3*(i+j*W);
   if(y<3||y>717){dst[0]=dst[1]=dst[2]=0;continue;}
   float x=(i+.5f)*(1280.f/W),dx=x-fx;
   auto p=src.data()+3*(i+j*W);
   V c=pixel(p);
   // Slight optical low-pass and lateral colour at the edge of the gate.
   if(i>0&&i<W-1){
    float r=(x-640)/640;
    V sides=pixel(p-3)+pixel(p+3)+pixel(p-3*W)+pixel(p+3*W);
    float a=.081f+.025f*sq(r);
    c=c*(1-4*a)+sides*a;
    c.x=mix(c.x,p[r>0?-3:3],.26f*sq(r));c.z=mix(c.z,p[r>0?5:-1],.27f*sq(r));
   }
   float avg=bloom.at(bloom.low,i,j),fog=bloom.at(bloom.high,i,j);
   float v=.31f*c.x+.58f*c.y+.11f*c.z;
   float sharpen=(v-avg)*ex(sq((v-avg)/76))*.181f;
   c=c+V{1,1,1}*sharpen+V{9,8,6}*(fog*smooth((234-v)/159));
   float u=(x-sx)/radius,w=(y-sy)/radius;
   if(std::abs(u)<7&&std::abs(w)<7){
    float disk=sq(u)+sq(w);
    float golden=ex(disk/1.21f)*glint;
    float source=glint*(2.5f*ex(disk/.065f)+1.73f*ex(disk/.209f)+.31f*ex(disk/2.78f));
    c=c+V{127,80,19}*golden+V{109,109,82}*source;
    c=c+V{20,17,10}*(sq(glint)*ex(sq(u/2.88f)+sq(w/.102f)));
   }
   if(star>0||sun>0){
    float r2=dx*dx+dy*dy;
    float eye=ex(sq(dx/1260)+sq(dy/756));
    float core=ex(sq(dx/246)+sq(dy/199));
    float ystreak=ex(sq(dy/7.1f))*.68f+ex(sq(dy/17.f))*.42f+.35f*ex(sq(dy/2.6f));
    float streak=ystreak*(.35f+.65f*ex(sq(dx/492)))*star;
    float radiant=0;
    for(float angle:{.683f,1.156f,1.958f,2.522f,2.966f}){
     float projection=dx*std::sin(angle)-dy*std::cos(angle);
     float width=28+.00162f*r2;
     radiant+=ex(sq(projection)/width);
    }
    radiant=star*radiant*ex(r2/67000);
    float halo=star*(.81f*ex(r2/4900)+.29f*ex(r2/20000));
    float rays=ex(sq(dx/472)+sq(dy/399));
    float lit=smooth((avg+10)/154);
    // The cloud volume is behind the swimmer, the veiling glare in front.
    // Integrate the fractional shutter coverage instead of keying on brightness.
    float near=clamp(coverage[i+j*W]),sky=1-near;
    float boost=1+.12f*smooth((frame-154)/21);
    float strength=eye*sun*boost*sky;
    float highlight=core*sun*sky;
    float lift=smooth((frame-119)/11)*smooth((186-frame)/11);
    float wrap=ex(sq(dx/115)+sq((dy-72)/97))*lift;
    V veil=V{183,190,190}*strength + V{168,169,150}*highlight+V{96,85,52}*radiant
          +V{62,77,82}*streak+V{208,185,131}*halo + V{36,38,23}*wrap;
    float blue=ex(sq(dx/300)+sq((dy-219)/260))*sun;
    float fill=ex(sq(dx/214)+sq((dy-86)/161))*sun;
    float wrapBlue=ex(sq(dx/216)+sq((dy-190)/256))*sun;
    veil=veil+(V{151,151,138}*fill+V{1,18,43}*blue+V{32,59,62}*wrapBlue)*near;
    veil=veil+V{53,47,30}*(rays*star*lit*.38f);
    c=c*(1+.118f*sun*rays+.031f*star*lit);
    c=c+V{17,14,7}*(sun*rays*sky);
    c={std::sqrt(sq(c.x)+sq(veil.x)),std::sqrt(sq(c.y)+sq(veil.y)),std::sqrt(sq(c.z)+sq(veil.z))};
   }
   // A veil of silver along the optical axis, falling off at the lower edge.
   float haze=sun*.194f*smooth((764-y)/348);
   c=mix(c,{218,231,227},haze*(1-coverage[i+j*W]*.6f));
   // A soft, off-axis bank of light is revealed as the sun exits the lens.
   float returnLight=endLight*ex(sq((dx-62)/601)+sq((y-352)/377));
   float midtone=smooth((v-16)/84)*smooth((260-v)/96);
   c=c+V{1.01f,1.03f,1.18f}*(v*rise*midtone);
   float shaft=ex(sq((dx-.46f*(y-220))/214)+sq((y-386)/337));
   c=c+(V{24,20,13}*returnLight+V{12,9,7}*(shaft*endLight))*(1-coverage[i+j*W]);
   c=c+V{-.64f,1.54f,2.29f}*(midtone*(1-.85f*sun));
   float grain=(randf(i+W*j+(uint32_t)frame*8985481u)+randf((uint32_t)frame*1239181u+i+W*j)-1);
   grain*=1.1f+2.25f*smooth(v/52)*smooth((263-v)/64);
   c={roll(c.x,255),roll(c.y,254),roll(c.z,249)};
   c=c+V{1,1,1}*grain;
   put(dst,c);
  }
 });
}
}
