#pragma once
#include "core.h"

namespace coast {
// Plate corners are expressed in pixels of the original 1672 x 941 drawing.
struct Layer {
    Image art, first;
    int x0, y0;
    Layer(const char* file,int x,int y):art(loadPNG(file)),first(art),x0(x),y0(y){}
    bool contains(double x,double y) const {
        return x>=x0 && x<x0+art.w && y>=y0 && y<y0+art.h;
    }
    Pixel at(int x,int y) const {
        return contains(x,y) ? art(x-x0,y-y0) : Pixel{};
    }
    Pixel read(double x,double y,double correction,bool opaque=false) const {
        if(!contains(x,y)) return {};
        double u=x-x0,v=y-y0;
        auto p=opaque ? art.sample(u,v) : art.rgba(u,v);
        if(correction>0 && p.a>0) {
            auto b=opaque ? first.sample(u,v) : first.rgba(u,v);
            return mix(p,b,float(correction));
        }
        return p;
    }
    void registerColour(int x,int y,Pixel seen,Pixel want,float scale) {
        if(scale<=0 || !contains(x,y)) return;
        auto &p=first(x-x0,y-y0);
        p.r+=(want.r-seen.r)*scale;
        p.g+=(want.g-seen.g)*scale;
        p.b+=(want.b-seen.b)*scale;
    }
};

struct Plates {
    Image mask=loadPNG("cels/coast_window.png");
    Layer sea{"cels/coast_sea.png",880,588};
    Layer town{"cels/coast_town.png",880,623};
    Layer roofs{"cels/coast_roofs.png",880,724};

    explicit Plates(const Image& original) {
        // Recover exact first-frame colours, including the soft line fringes.
        // Distribute the correction across the cels by their visible weights
        // so it travels with each one, with no stationary copy of a roof.
        for(int y=588;y<941;++y) for(int x=880;x<1672;++x) {
            if(mask(x-880,y-588).a==0) continue;
            auto s=sea.at(x,y),m=town.at(x,y),f=roofs.at(x,y);
            auto seen=over(over(s,m),f),want=original(x,y);
            float wf=f.a,wm=(1-wf)*m.a,ws=(1-wf)*(1-m.a);
            float d=wf*wf+wm*wm+ws*ws;
            sea.registerColour(x,y,seen,want,ws/d);
            town.registerColour(x,y,seen,want,wm/d);
            roofs.registerColour(x,y,seen,want,wf/d);
        }
    }
};

// Let only the existing warm streaks catch a small amount of changing light.
// The sky, the silhouette of the boat and the lighthouse stay untouched.
inline void glints(Pixel& p,double x,double y,double t,double intensity) {
    if(intensity<=0 || p.r<=172) return;
    double reflection=(smooth(1204,1270,x)*smooth(1502,1415,x)*smooth(660,674,y)*smooth(752,740,y)
                      +smooth(1549,1578,x)*smooth(1625,1592,x)*smooth(777,782,y)*smooth(862,845,y));
    if(reflection<=0) return;
    double wave=std::sin(0.39*y+.043*x-3.05*t)+.5*std::sin(0.73*y-.067*x+4.4*t);
    double bounce=6.5*reflection*intensity*wave*smooth(172,224,p.r);
    p.r+=float(.66*bounce); p.g+=float(bounce); p.b+=float(.47*bounce);
}
}

inline void drawCoast(Image& frame,const Image& src,double t) {
    static const coast::Plates cel(src);
    // The sill meets the horizon near (377,662). Receding roofs follow
    // that perspective line instead of slipping vertically off the window.
    const double nearScale=1.+.046*t, middleScale=1.+.0175*t;
    const double rNear=1.-smooth(0.,.24,t), rMid=1.-smooth(0.,.54,t);
    const double rSea=1.-smooth(0.,.86,t), shimmer=smooth(0.,.48,t);
    for(int y=588;y<941;++y) {
        double dy=y-662;
        double pan=t*smooth(596,649,y)*(.64+2.2*smooth(669,704,y));
        for(int x=880;x<1672;++x) {
            auto w=cel.mask(x-880,y-588).a;
            if(w<=0) continue;
            auto c=cel.sea.read(x+pan,y,rSea,true);
            coast::glints(c,x+pan,y,t,shimmer);
            double dx=x-377;
            if(y>=623 && x<1344)
                c=over(c,cel.town.read(377+dx*middleScale,662+dy*middleScale,rMid));
            if(y>=697)
                c=over(c,cel.roofs.read(377+dx*nearScale,662+dy*nearScale,rNear));
            frame(x,y)=mix(src(x,y),c,w);
        }
    }
}
