#pragma once
#include "core.h"
namespace passenger {
struct Cards {
    Image lips=loadPNG("cels/face_lips.png");
    Image skin=loadPNG("cels/face_skin.png");
    Image blink=loadPNG("cels/face_blink.png");
};

// Exposure sheet in frames, starting at zero. Some drawings are held on twos.
struct Key {int frame,cel;};
template<size_t N> inline int lookup(const Key (&list)[N],int f){
    int cel=-1;
    for(auto key:list) {if(f<key.frame) break;cel=key.cel;}
    return cel;
}
inline int lipsAt(int f){
    constexpr Key keys[]={
        {66,0},{67,1},{68,2},{70,3},
        {71,4},{72,5},{73,6},{75,7},{77,8},{80,9},
        {83,7},{84,6},{85,5},{86,4},{87,3},
        {93,4},{94,5},{95,6},{96,7},{98,8},{99,10},{103,8},
        {105,7},{106,6},{107,5},{108,4},{109,3},
        {112,2},{113,11},{115,12},{116,13},{118,14},{119,15},
        {120,16},{121,17},{123,18},{129,19},{135,20}
    };
    return lookup(keys,f);
}
inline int blinkAt(int f){
    constexpr Key keys[]={{58,0},{59,2},{60,3},{62,1},{63,0},{64,-1}};
    return lookup(keys,f);
}
inline double bell(double x,double y,double cx,double cy,double w,double h){
    double u=(x-cx)/w,v=(y-cy)/h;
    double z=1-u*u-v*v;
    return z<=0?0:z*z*(3.-2.*z);
}
inline double puffAt(double f){
    return .94*smooth(68,77,f)*smooth(90,82,f)
        +smooth(91,99,f)*smooth(112,104,f);
}
inline double joyAt(double f){
    return smooth(111,124,f)*(1.0-.14*smooth(125,139,f));
}
// Local interpolation without resampling the sharp areas outside the animation.
inline Pixel spline(const Image& im,double x,double y){
    const int i=int(x),j=int(y);
    auto weights=[](float t,float* a){
        float u=1-t;
        a[0]=-.5f*u*u*t; a[3]=-.5f*t*t*u;
        a[1]=(1+2*t)*u*u-a[3];a[2]=1-a[0]-a[1]-a[3];
    };
    float wx[4],wy[4]; weights(x-i,wx); weights(y-j,wy);
    Pixel res={0,0,0,1};
    for(int b=0;b<4;++b){
        auto row=&im(i-1,j+b-1);
        for(int a=0;a<4;++a){
            float z=wx[a]*wy[b];res.r+=row[a].r*z;res.g+=row[a].g*z;res.b+=row[a].b*z;
        }
    }
    return res;
}
struct Point{double x,y;};
struct Pose {
    double f,t,puff,joy,beat,listen,lean,lift,openEyes,blink,grin,lilt,spring,tip,fan,gazeX,gazeY;
    Pose(double seconds):f(seconds*24),t(seconds){
        puff=puffAt(f); joy=joyAt(f);
        beat=.5*sin(2.93*t)+.31*sin(3.8*t)+.16*sin(6.08*t);
        listen=smooth(12,26,f)-.43*smooth(33,41,f)+.56*smooth(42,54,f)-1.13*smooth(56,65,f);
        blink=smooth(57,60,f)*smooth(67,61,f);
        grin=smooth(114,122,f)*smooth(134,124,f);
        lean=1.5*listen+2.5*smooth(63,75,f)*smooth(119,107,f)+2.9*puff-1.7*joy+1.12*beat;
        lift=.53*sin(3.03*t)+.38*sin(1.71*t)+1.55*blink-.85*listen+.74*puff-1.57*joy-1.08*grin;
        openEyes=.70*listen+.7*smooth(61,69,f)*smooth(113,104,f);
        lilt=1.65*sin(t*3.1)+.9*sin(5.25*t)-1.9*grin;
        spring=2.3*sin(3.33*t)+1.63*sin(t*4.08)+1.65*blink+3.25*smooth(118,125,f)*smooth(135,125,f);
        tip=-3.33*sin(t*2.54)-1.82*sin(t*4.76)+3.2*puff-6.5*grin;
        fan=1.3*sin(5.46*t)+1.4*sin(t*3.28)+1.2*grin;
        gazeX=-1.37*smooth(13,17,f)+.95*smooth(37,40,f)+.82*smooth(60,64,f)-.86*smooth(113,119,f);
        gazeY=1.4*smooth(13,17,f)-.53*smooth(37,40,f)-.97*smooth(60,64,f)+.51*sin(2.24*t);
    }
    Point shift(double x,double y) const {
        // The sleeves and chin are a fixed pivot. Retain the vertical bus pillars.
        double z=smooth(253,410,x)*smooth(946,880,x)*smooth(610,522,y);
        z*=1-smooth(751,849,x)*smooth(542,578,y);
        double upper=smooth(138,58,y)*smooth(410,514,x)*smooth(681,620,x);
        double weight=z*(1-upper)*smooth(0,18,y);
        double dx=lean*weight*(1.+.0011*(342-y));
        double dy=lift*z*(1-upper*.54)*smooth(0,16,y)
            +lean*(x-622)*.0011*weight;
        if(y<175 && x>570){
            // Flexible strand, with independent follow-through at the far tip.
            double b=smooth(619,775,x)*smooth(835,804,x)*smooth(160,115,y);
            double arc=smooth(13,100,y);
            dx+=b*(.48*spring+arc*tip);
            dy+=b*(.42*spring+arc*(spring+.33*tip));
        }
        if(x>786){
            double whorl=smooth(812,903,x)*smooth(959,918,x)*smooth(578,551,y);
            dx+=whorl*(lilt*bell(x,y,868,344,76,141)-fan*bell(x,y,887,495,71,117));
            dy+=whorl*(2.14*spring*bell(x,y,913,450,70,83)+fan*bell(x,y,862,536,52,63));
        }
        if(x<518){
            dx+=.40*lilt*bell(x,y,320,451,135,139);
            dy+=.45*fan*bell(x,y,362,478,156,119);
        }
        if(x>480 && x<872 && y>215){
            // Rounded cheek contour, with the near blush slightly lagging.
            dx+=(5.65*puff+1.42*joy)*bell(x,y,817,520,54,65);
            dx-=3.10*puff*bell(x,y,615,557,106,47);
            dy+=(1.28*puff-4.06*joy)*bell(x,y,621,551,115,66);
            dy-=3.17*joy*bell(x,y,787,493,52,41);
            dy+=1.28*puff*bell(x,y,686,587,90,42);
            double eyes=joy+.41*grin;
            // Lower lids rise with the cheeks. The iris stays round above them.
            dy-=eyes*(5.75*bell(x,y,616,525,88,54)+3.95*bell(x,y,774,474,32,32));
            dy+=(2.15*joy-2.05*openEyes)*(bell(x,y,602,416,87,55)+.86*bell(x,y,765,379,40,47));
            dy-=(2.56*openEyes+1.61*joy-1.23*blink)*(bell(x,y,583,348,68,57)+bell(x,y,756,304,41,52));
            double iris=bell(x,y,633,474,64,63)+.67*bell(x,y,770,434,26,55);
            dx+=iris*gazeX;dy+=iris*gazeY;
        }
        return {dx,dy};
    }
    void finish(Pixel& p,double u,double v)const{
        if(u<514||u>824||v<356||v>600)return;
        double blush=(.103*puff+.18*joy+.023*listen)*(bell(u,v,631,551,82,44)+.86*bell(u,v,790,492,28,21));
        if(blush>0)p=mix(p,{255,104,100,1},blush);
        double light=joy*(.77+.11*sin(7*t))+.18*listen+.12*puff;
        if(light>0&&blink<.10){
            double sparkle=.42*bell(u,v,639.5,452,16,18)+.52*bell(u,v,767,411,7,17);
            sparkle+=.44*bell(u,v,645,509,18,14)+.41*bell(u,v,773,465,9,12);
            p=mix(p,{255,251,224,1},light*sparkle);
        }
    }
};
}
inline void drawFace(Image& frame,const Image& src,double t){
    if(t<=0)return;
    using namespace passenger;
    static const Cards art;
    int f=int(std::lround(t*24));
    int mouth=lipsAt(f),eye=blinkAt(f);
    Image key=src;
    if(eye>=0)for(int y=0;y<194;++y)for(int x=0;x<303;++x)
        key(x+513,y+342)=art.blink(x,194*eye+y);
    if(mouth>=0)for(int y=0;y<68;++y)for(int x=0;x<88;++x)
        key(x+700,y+504)=over(art.skin(x,y),art.lips(x,y+mouth*68));
    Pose pose(t);
    // Dense grid of motion controls. Compute local displacements once per
    // vertex and inverse-sample in a single pass, avoiding softened outlines.
    constexpr int d=3;
    for(int j=1;j<631;j+=d){
        auto a=pose.shift(175,j),b=pose.shift(175,j+d);
        for(int i=175;i<964;i+=d){
            auto c=pose.shift(i+d,j),e=pose.shift(i+d,j+d);
            for(int row=0;row<d;++row)for(int col=0;col<d;++col){
                int x=i+col,y=j+row;
                double m=double(col)/d,n=double(row)/d;
                double u=x-((1-m)*((1-n)*a.x+n*b.x)+m*((1-n)*c.x+n*e.x));
                double v=y-((1-m)*((1-n)*a.y+n*b.y)+m*((1-n)*c.y+n*e.y));
                if((x<510||x>=829||y<335||y>582)&&std::abs(u-x)+std::abs(v-y)<.0002)continue;
                Pixel p=spline(key,u,std::max(1.,v));
                pose.finish(p,u,v);
                frame(x,y)=p;
            }
            a=c;b=e;
        }
    }
}
