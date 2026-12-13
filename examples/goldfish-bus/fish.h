#pragma once
#include "core.h"
namespace koi {
// Coordinates in this rig are local to the 520 x 365 goldfish field.
// The head is held almost rigid. The mouth, dorsal and ventral fins and
// individual tail rays drive the vertices of the body mesh. The pectoral fin
// has its own exposure over the reconstructed belly.
constexpr int ox=1030, oy=180;
struct Cel {
    Image body=loadPNG("cels/fish_body.png");
    Image lips=loadPNG("cels/fish_lips.png");
    Image fin=loadPNG("cels/fish_fin.png");
    Image sky=loadPNG("cels/fish_sky.png");
};
struct Pt { double x,y; };
struct Rig {
    double t,ramp,bite,original,open,shut,press,phase,tx,ty,c,s;
    static double pulse(double a,double b,double c,double d,double t) {
        return smooth(a,b,t)*smooth(d,c,t);
    }
    explicit Rig(double sec):t(sec) {
        original=smooth(.39,.075,t);
        // Two distinct onsets with a held open drawing and a full reset between them.
        bite=.935*pulse(.60,.89,1.10,1.37,t)+pulse(1.60,1.88,2.13,2.41,t);
        open=std::max(0.,(bite-.34)/.66);
        shut=(1-original)*std::max(0.,1-bite/.34);
        press=.9*pulse(.51,.87,1.06,1.49,t)+pulse(1.52,1.86,2.09,2.56,t);
        phase=4.62*t+.25*std::sin(2.7*t)+.48*smooth(4.75,5.4,t);
        ramp=smooth(-.03,.53,t);
        // Hover, lean forward to demonstrate, watch the answer and lift on the smile.
        double watch=pulse(2.54,3.7,4.46,5.67,t);
        tx=5.9*(std::cos(1.63*t)-1)-4.2*press-10*watch
            +1.1*std::sin(phase)-5.2*smooth(5.6,6.65,t);
        ty=7.4*smooth(0,1.22,t)+5.4*std::sin(2.24*t)+3.1*std::sin(.98*t)
            -1.5*press+4.8*watch+.56*std::sin(phase);
        double tilt=.023*std::sin(2.14*t)+.010*std::sin(phase)
            -.018*press-.017*watch;
        c=std::cos(tilt); s=std::sin(tilt);
    }
    Pt project(double x,double y,bool fin) const {
        double dx=0,dy=0;
        if(fin) {
            // The broad end of the pectoral blade trails the joint.
            double u=x-185.5,v=y-261.5;
            double reach=std::hypot(u,v)/59;
            double a=phase*1.35-1.1*reach+.35;
            double angle=ramp*(.226*std::sin(a)-.053+.04*std::sin(2*a));
            double stretch=1-.115*ramp*(.5+.5*std::cos(a));
            dx=stretch*u*std::cos(angle)-v*std::sin(angle)-u;
            dy=stretch*u*std::sin(angle)+v*std::cos(angle)-v;
        } else if(x>251) {
            // A travelling wave runs from the peduncle to the tips.
            // Rays shorten through the turn and flare out on the recovery.
            double u=(x-251.)/196.,v=(y-200.)/122.;
            double a=phase-2.27*u-.36*v;
            double tail=ramp*smooth(0,.18,u);
            double tip=smooth(.57,1.02,u);
            dx=tail*(u*(-9+9*std::sin(a+.78)+3.8*std::sin(1.84*a))
                +4.5*v*std::sin(a-.85)+tip*4.7*v*std::sin(a-1.7));
            dy=tail*(u*(16.5*std::sin(a)+3.6*std::sin(1.73*a+.4))
                +v*smooth(.04,.72,u)*(15.4*std::sin(a-1.4)-2.9)
                +tip*6.5*v*std::cos(a-1.2));
        } else if(x<112 && y>181 && y<284) {
            // Pucker the illuminated nose and a small patch of the cheek.
            double u=x-76.78,v=y-224.55;
            double w=smooth(2.03,.77,std::hypot(u/14.,v/19.));
            double jaw=smooth(9,22,v);
            double release=smooth(52,18,v)*smooth(32,12,u);
            dx=open*((1-jaw)*w*(.44*u-3.3)-jaw*4.1*release)
              +shut*w*(1.18-.18*u);
            dy=open*((1-jaw)*w*(.315*v+1.5)+jaw*4.15*release)
              -shut*w*.17*v;
        } else if(x>137 && y<165) {
            double top=129+.0060*(x-172)*(x-172);
            double w=smooth(0,23,top-y)*smooth(139,214,x)*smooth(251,238,x)*ramp;
            dx=w*4.35*std::sin(phase-.008*x);
            dy=w*2.84*std::sin(phase-.008*x+1.32);
        } else if(x>138 && x<190 && y>283) {
            double w=smooth(286,299,y)*smooth(190,181,x)*smooth(138,150,x)*ramp;
            dx=w*3.5*std::sin(1.26*phase-.88);
            dy=w*1.5*std::sin(1.26*phase);
        }
        x+=dx-153.; y+=dy-209.;
        return {153.+tx+c*x-s*y,209.+ty+s*x+c*y};
    }
    Pixel mouth(Pixel base,const Cel &cel,double x,double y) const {
        double u=x-76.78,v=y-224.55;
        if(std::abs(u)>10||std::abs(v)>13||original>=1) return base;
        // Replace only the interior aperture, retaining the original coral lip.
        double xx=.979*u-.203*v, yy=.203*u+.979*v;
        double rx=.86+5.06*bite,ry=3.42+5.6*std::sqrt(bite);
        xx+=.65*shut*(1-yy*yy/(ry*ry));
        double a=xx/rx,b=yy/ry;
        double rim=smooth(1.+.86/rx,1.-.86/rx,std::hypot(a,b));
        double tone=smooth(-.88,.4,b);
        Pixel inside=mix({125,40,56,1},{166,60,66,1},tone);
        double tongue=smooth(.1,-.1,.28+.28*(a-.26)*(a-.26)-b)*smooth(.10,.9,bite);
        inside=mix(inside,{224,107,99,1},tongue);
        inside=mix(inside,{185,81,78,1},shut);
        Pixel newLip=cel.lips.rgba(x-55,y-198);
        return mix(mix(newLip,inside,rim),base,original);
    }
};

// Interpolate in premultiplied colour, preserving the fine contour and eye glint.
inline Pixel paint(const Image &im,double x,double y) {
    int i=int(x),j=int(y);
    auto weights=[](float t,float* w){
        float m=1-t;
        w[0]=-.46f*t*m*m; w[3]=-.46f*t*t*m;
        w[1]=m*m*(1+2*t)-w[3]; w[2]=1-w[0]-w[1]-w[3];
    };
    float wx[4],wy[4]; weights(x-i,wx);weights(y-j,wy);
    Pixel q;
    for(int b=0;b<4;b++) for(int a=0;a<4;a++) {
        auto p=im(i-1+a,j-1+b);
        float z=wx[a]*wy[b]*p.a;
        q.r+=z*p.r; q.g+=z*p.g; q.b+=z*p.b; q.a+=z;
    }
    if(q.a<.001f)return {};
    return {std::clamp(q.r/q.a,0.f,255.f),std::clamp(q.g/q.a,0.f,255.f),
            std::clamp(q.b/q.a,0.f,255.f),std::min(q.a,1.f)};
}

struct Vertex { Pt p,uv; };
inline void render(Image &dst,const Cel &cel,const Rig &rig,bool fin) {
    const Image &ink=fin?cel.fin:cel.body;
    auto vertex=[&](double x,double y)->Vertex{
        return {rig.project(x,y,fin),{x,y}};
    };
    auto triangle=[&](Vertex a,Vertex b,Vertex c){
        Pt p=a.p,u={b.p.x-p.x,b.p.y-p.y},v={c.p.x-p.x,c.p.y-p.y};
        double det=u.x*v.y-u.y*v.x;
        if(det<=0) return;
        int x0=int(std::ceil(std::min({p.x,b.p.x,c.p.x})));
        int x1=int(std::floor(std::max({p.x,b.p.x,c.p.x})));
        int y0=int(std::ceil(std::min({p.y,b.p.y,c.p.y})));
        int y1=int(std::floor(std::max({p.y,b.p.y,c.p.y})));
        for(int y=y0;y<=y1;++y) for(int x=x0;x<=x1;++x) {
            double m=((x-p.x)*v.y-(y-p.y)*v.x)/det;
            double n=((y-p.y)*u.x-(x-p.x)*u.y)/det;
            if(m<0||n<0||m+n>1) continue;
            double sx=a.uv.x+m*(b.uv.x-a.uv.x)+n*(c.uv.x-a.uv.x);
            double sy=a.uv.y+m*(b.uv.y-a.uv.y)+n*(c.uv.y-a.uv.y);
            Pixel col=paint(ink,sx,sy);
            if(col.a<=.0001f)continue;
            if(!fin) {
                if(sx<89) col=rig.mouth(col,cel,sx,sy);
                if(sx>310) {
                    // A thin wash where light shines through the two moving tips.
                    double f=smooth(310,432,sx)*smooth(145,216,col.g);
                    col.a*=float(1-.072*rig.ramp*f*(.5+.5*std::sin(rig.phase-.019*sx)));
                }
            }
            auto &at=dst(ox+x,oy+y);
            at=over(at,col);
        }
    };
    int x0=fin?175:56,x1=fin?248:458,y0=fin?250:66,y1=fin?305:316;
    int d=fin?3:4;
    for(int y=y0;y<y1;y+=d) {
        Vertex a=vertex(x0,y),b=vertex(x0,y+d);
        for(int x=x0;x<x1;x+=d) {
            auto c=vertex(x+d,y),e=vertex(x+d,y+d);
            triangle(a,c,b); triangle(e,b,c); a=c;b=e;
        }
    }
}
}
inline void drawFish(Image &frame,const Image&,double t) {
    using namespace koi;
    if(t<=0) return;
    static const Cel cel;
    Rig rig(t);
    for(int y=0;y<cel.sky.h;y++) for(int x=0;x<cel.sky.w;x++)
        frame(ox+x,oy+y)=cel.sky(x,y);
    render(frame,cel,rig,false);
    render(frame,cel,rig,true);
}
