#pragma once
#include <algorithm>
#include <cmath>
#include <string>
#include <vector>
#include <cstdio>
#include <stdexcept>

// straight sRGB channels 0..255, alpha 0..1
struct Pixel {float r=0,g=0,b=0,a=0;};
struct Image {
    int w=0,h=0;
    std::vector<Pixel> data;
    Image()=default;
    Image(int w,int h,Pixel p={}):w(w),h(h),data(w*h,p){}
    Pixel& operator()(int x,int y){return data[y*w+x];}
    const Pixel& operator()(int x,int y) const{return data[y*w+x];}
    Pixel sample(double x,double y) const; // bilinear straight, coordinates clamped
    Pixel rgba(double x,double y) const; // alpha-aware bilinear, coordinates clamped
};
Image loadPNG(const std::string& path);
void savePNG(const Image& image,const std::string& path);
inline Pixel mix(Pixel u,Pixel v,float f){return {u.r+(v.r-u.r)*f,u.g+(v.g-u.g)*f,u.b+(v.b-u.b)*f,u.a+(v.a-u.a)*f};}
inline Pixel over(Pixel dst,Pixel src,float opacity=1){
    float a=src.a*opacity, b=(1-a)*dst.a, tot=a+b;
    if(tot<1e-7f)return {};
    auto out=mix(dst,src,a/tot);out.a=tot;return out;
}
inline double smooth(double a,double b,double x){double f=std::clamp((x-a)/(b-a),0.,1.);return f*f*(3.-2.*f);}

inline Pixel Image::sample(double x,double y) const{
    x=std::clamp(x,0.,double(w-1)); y=std::clamp(y,0.,double(h-1));
    int i=int(x),j=int(y),ii=std::min(i+1,w-1),jj=std::min(j+1,h-1);
    return mix(mix((*this)(i,j),(*this)(ii,j),x-i),mix((*this)(i,jj),(*this)(ii,jj),x-i),y-j);
}
inline Pixel Image::rgba(double x,double y) const{
    x=std::clamp(x,0.,double(w-1)); y=std::clamp(y,0.,double(h-1));
    int i=int(x),j=int(y),ii=std::min(i+1,w-1),jj=std::min(j+1,h-1);
    auto pm=[](Pixel p){p.r*=p.a;p.g*=p.a;p.b*=p.a;return p;};
    auto p=mix(mix(pm((*this)(i,j)),pm((*this)(ii,j)),x-i),mix(pm((*this)(i,jj)),pm((*this)(ii,jj)),x-i),y-j);
    if(p.a>1e-7f){p.r/=p.a;p.g/=p.a;p.b/=p.a;}
    return p;
}
