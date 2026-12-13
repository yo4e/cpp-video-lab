#pragma once
#include "core.h"

namespace strap {
    // Cubic resampling in premultiplied colour. Keeps the narrow ink lines on
    // the grip crisp between integer positions without bleeding matte colour.
    inline void weights(float t,float* w) {
        float u=1-t;
        w[0]=-.5f*t*u*u;
        w[1]=u*(1+t-1.5f*t*t);
        w[2]=t*(1+u-1.5f*u*u);
        w[3]=-.5f*u*t*t;
    }
    inline Pixel sample(const Image& cel, double x,double y) {
        if(x<2 || x>=cel.w-2 || y>=cel.h-2) return {};
        int i=int(x),j=int(floor(y));
        float u[4],v[4];
        weights(float(x-i),u); weights(float(y-j),v);
        Pixel p{};
        for(int l=0;l<4;l++) {
            auto row=&cel(i-1,std::max(0,j+l-1));
            for(int k=0;k<4;k++) {
                float q=v[l]*u[k]*row[k].a;
                p.r+=q*row[k].r; p.g+=q*row[k].g; p.b+=q*row[k].b; p.a+=q;
            }
        }
        if(p.a<.001f)return {};
        const auto c=[&](float v){return std::clamp(v/p.a,0.f,255.f);};
        return {c(p.r),c(p.g),c(p.b),std::min(1.f,p.a)};
    }
}

inline void drawStrap(Image& frame, const Image&, double t) {
    static const Image cel=loadPNG("cels/strap.png");
    static const Image window=loadPNG("cels/strap_window.png");
    if (t==0) return;
    // The support pivots just above the frame. A slightly different phase at
    // the leather keeper lets the ring follow the swaying bus under its own weight.
    double angle=.034*(sin(2.84*t-.83+.12*sin(1.38*t))+sin(.83))
                 +.006*sin(1.77*t)-.0025*sin(4.25*t);
    double lag=.011*sin(2.90*t+.17*sin(1.49*t))+.004*sin(4.30*t);
    double c=cos(angle),s=sin(angle);
    for(int y=0;y<window.h;++y) {
        double bend=lag*smooth(110,166,y);
        double cr=cos(bend),sr=sin(bend);
        for(int x=0;x<window.w;++x) {
            double u=82+(x-82)*c-(y+19)*s;
            double v=-19+(x-82)*s+(y+19)*c;
            double sx=82+(u-82)*cr-(v-138)*sr;
            double sy=138+(u-82)*sr+(v-138)*cr;
            frame(x,y)=over(window(x,y),strap::sample(cel,sx,sy));
        }
    }
}
