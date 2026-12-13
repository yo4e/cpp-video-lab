#ifndef RISEI_DIVER_HPP
#define RISEI_DIVER_HPP

// The brass diver. All coordinates in the animation table are hand-marked
// joints in a local 460 x 540 gate, offset by (530,180) in the full frame.
// Between poses the articulated mesh, folds and shadow map are rebuilt.
// Camera +Z points to the viewer, Y down. No textures or film samples.
#include <cmath>
#include <array>
#include <vector>
#include <algorithm>
#include <cstdint>
#include <utility>

namespace diver {
using std::sin; using std::cos; using std::sqrt;
constexpr float tau=6.28318531f;
inline float sat(float x){return std::max(0.f,std::min(1.f,x));}
inline float ease(float a,float b,float f){float u=sat((f-a)/(b-a));return u*u*(3-2*u);}
inline float mix(float a,float b,float f){return a+(b-a)*f;}
inline float sq(float x){return x*x;}
struct V {
    float x=0,y=0,z=0;
    V()=default;
    V(float a,float b,float c=0):x(a),y(b),z(c){}
    V operator+(V a)const{return {x+a.x,y+a.y,z+a.z};}
    V operator-(V a)const{return {x-a.x,y-a.y,z-a.z};}
    V operator-()const{return {-x,-y,-z};}
    V operator*(float a)const{return {x*a,y*a,z*a};}
    V operator*(V a)const{return {x*a.x,y*a.y,z*a.z};}
    V operator/(float a)const{return *this*(1/a);}
    V& operator+=(V a){x+=a.x;y+=a.y;z+=a.z;return *this;}
};
inline V mix(V a,V b,float f){return a+(b-a)*f;}
inline float dot(V a,V b){return a.x*b.x+a.y*b.y+a.z*b.z;}
inline float length(V a){return sqrt(dot(a,a));}
inline V N(V a){return a/std::max(.000001f,length(a));}
inline V cross(V a,V b){return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
inline V perp(V dir,V ref){V q=ref-dir*dot(ref,dir);return N(dot(q,q)<.0001?cross(dir,{0,1,0}):q);}
constexpr int fields=28;
using Key=std::array<float,fields>;
inline Key pose(double frame){
    // frame | head (x y r) | pelvis | elbows, wrists, finger direction degrees
    // | knees, heel centres, toe centres
    static constexpr Key keys[]={
        {  0,239,193,21.7, 271,292, 219,261,210,296,101, 310,254,314,280,85, 277,361,327,398,323,427, 320,342,378,367,390,391},
        {  8,234,187,22.1, 269,288, 217,256,202,296,110, 300,249,299,279,97, 272,357,324,399,324,438, 303,342,360,343,382,369},
        { 16,228,182,22.8, 265,282, 212,252,178,290,121, 293,244,282,270,118, 278,351,334,375,338,417, 309,337,357,345,385,376},
        { 24,223,178,23.5, 262,278, 192,252,164,264,148, 282,233,265,253,134, 278,337,333,321,352,366, 312,343,366,373,395,400},
        { 32,218,173,24.0, 260,274, 171,239,153,236,173, 273,224,249,236,146, 268,334,316,285,344,325, 315,328,383,360,404,396},
        { 40,212,167,24.8, 257,268, 161,225,145,214,204, 263,210,236,218,164, 261,337,305,294,327,340, 307,311,383,327,415,366},
        { 48,207,158,25.7, 249,261, 151,208,130,187,221, 253,195,221,198,185, 248,336,296,339,301,393, 315,298,359,264,402,304},
        { 56,203,141,26.9, 242,254, 148,192,121,165,222, 251,182,216,174,196, 246,323,294,352,295,409, 313,301,327,235,376,259},
        { 64,199,122,27.8, 237,244, 142,177,111,144,228, 245,170,213,158,205, 241,319,292,311,307,371, 305,301,322,253,373,289},
        { 72,194,103,28.7, 232,231, 130,165, 97,135,222, 245,150,226,137,200, 231,315,277,258,307,318, 312,310,348,307,390,357},
        { 80,190, 87,29.8, 231,220, 118,155, 83,137,205, 248,138,228,135,165, 216,316,266,257,298,315, 300,307,365,349,388,399},
        { 88,186, 76,30.6, 227,218, 110,154, 75,156,180, 262,135,240,142,147, 213,318,263,308,276,375, 289,287,358,321,385,384},
        { 96,182, 70,31.5, 224,217, 109,162, 80,189,157, 272,142,266,161,125, 214,321,256,369,259,434, 290,293,331,272,370,330},
        {104,179, 69,32.0, 222,222, 122,168, 94,212,131, 278,152,273,182,93, 215,320,253,383,260,451, 286,302,308,256,350,304},
        {112,176, 73,32.8, 221,227, 122,174,108,224,105, 278,163,272,201,86, 220,317,264,349,278,425, 291,309,308,297,355,360},
        {120,173, 81,33.3, 217,236, 121,182,110,230, 95, 273,174,263,213,95, 213,321,262,304,286,370, 295,328,344,359,380,419},
        {128,171, 89,33.9, 211,246, 116,191,102,236,103, 264,185,246,214,112, 199,338,253,277,276,342, 300,338,366,377,401,441},
        {136,169, 97,34.4, 208,257, 106,205, 96,234,116, 257,196,237,207,131, 193,362,249,321,262,394, 295,330,372,366,412,432},
        {144,168,106,35.0, 204,270,  98,212, 98,210,145, 249,200,225,201,151, 188,381,241,399,239,479, 293,340,356,334,401,399},
        {152,167,113,35.4, 201,278,  96,205,105,183,186, 244,199,219,187,180, 188,390,222,442,219,525, 286,357,318,300,375,352},
        {160,166,119,35.8, 200,285,  99,206,105,175,201, 241,198,211,181,196, 191,390,223,425,227,513, 280,377,294,305,349,348},
        {168,165,125,36.0, 198,286,  98,214, 99,188,196, 240,201,212,184,193, 190,384,232,369,241,453, 283,389,301,356,353,420},
        {176,160,127,36.3, 193,289,  92,229, 93,211,205, 242,210,212,198,180, 177,392,221,323,235,397, 280,381,328,411,370,492},
        {184,155,127,36.5, 189,291,  85,241, 89,222,213, 246,216,216,208,169, 169,405,210,336,218,410, 273,373,341,406,384,484},
        {191,151,126,36.7, 184,291,  81,246, 92,235,218, 247,223,218,218,162, 165,410,197,390,195,478, 272,374,339,379,382,454}
    };
    float f=std::clamp((float)frame,0.f,191.f);
    int b=std::min(int(f/8),23),c=b+1,a=std::max(0,b-1),d=std::min(24,c+1);
    float u=(f-keys[b][0])/(keys[c][0]-keys[b][0]);
    Key k{};
    for(int i=0;i<fields;i++){
        float p=keys[b][i],q=keys[c][i];
        float ab=(q-keys[a][i])*(keys[c][0]-keys[b][0])/(keys[c][0]-keys[a][0]);
        float cd=(keys[d][i]-p)*(keys[c][0]-keys[b][0])/(keys[d][0]-keys[b][0]);
        k[i]=mix(p,q,u*u*(3-2*u))+u*(1-u)*((1-u)*ab-u*cd);
    }
    return k;
}
inline void helmet(double frame,double &x,double &y,double &r){
    auto k=pose(frame);x=530+k[1];y=180+k[2];r=k[3];
}

enum Mat { Canvas, Seam, Collar, Gauntlet, Knuckle, Brass, Aged, Chrome, Tank, Cap, Band, Glass, Leather, Sole, Tread, Carbone, Thread };
struct Surface {
    float z=-10000;
    V n, uv;
    Mat m=Canvas;
};
struct Vertex{V p,n,uv;};
struct ScreenVert{V p,s;};
struct Plane{
    V o,x,y,z;
    V operator()(float a,float b,float c)const{return o+x*a+y*b+z*c;}
    V operator()(V f)const{return (*this)(f.x,f.y,f.z);}
    V proj(V p)const{return {dot(p-o,x),dot(p-o,y),dot(p-o,z)};}
};
inline Plane along(V a,V b,V hint={1,0,0}){
    V v=N(b-a),u=perp(v,hint);
    return {a,u,v,cross(u,v)};
}
inline float hashNoise(int x,int y,int z){
    uint32_t q=(uint32_t(x)*0xf1cf3a0bu+uint32_t(y)*0x846ca68bu+uint32_t(z)*0x943216adu);
    q=(q^(q>>16))*0x7feb352du;q=(q^(q>>15))*0x846ca68bu;
    return float(q^(q>>16))*(1.f/2147483648.f)-1.f;
}
inline float noise(V p){
    int x=std::floor(p.x),y=std::floor(p.y),z=std::floor(p.z);
    float a=p.x-x,b=p.y-y,c=p.z-z;
    auto slice=[&](int k){
        return mix(mix(hashNoise(x,y,k),hashNoise(x+1,y,k),a),
                   mix(hashNoise(x,y+1,k),hashNoise(x+1,y+1,k),a),b);
    };
    return mix(slice(z),slice(z+1),c);
}
struct Figure {
    // 3-D scene in units of helmet radii, dither/sub-pixel coverage in film space.
    int w,h,sx,sy,ns;
    float frame,rad,scale,ss,ox,oy;
    Key k;
    V light;
    Plane body,shadow;
    std::vector<float> depth;
    std::vector<Surface> pixels;
    std::vector<Vertex> vs;
    std::vector<ScreenVert> sc;
    float pelvis,yaw;
    Figure(int W,int H,float f):frame(f),k(pose(f)){
        rad=k[3];
        ns=W>=1780?1:(W<780?3:2);
        float d=W/1280.f;
        sx=int(546*d);sy=int(180*d);
        w=ns*(int(992*d)-sx);h=ns*(H-sy);
        scale=rad*d*ns;
        ss=48;
        ox=((k[1]+530)*d-sx)*ns-.5f;
        oy=((k[2]+180)*d-sy)*ns-.5f;
        float swim=ease(0,35,f),late=ease(54,106,f),out=ease(110,163,f);
        light=N(V(-.36f-.09f*swim+.23f*late+.19f*out,-1,-.32f-.20f*swim-.74f*late+.38f*out));
        V lightX=N(cross(light,V{0,1,0}));
        shadow={V{.8f,4.1f,1.1f},lightX,cross(lightX,light),light};
        depth.resize(768*768,-10000);pixels.resize(w*h);
        V D={(k[4]-k[1])/rad,(k[5]-k[2])/rad,0};
        float inclination=.14f+.19f*swim+.095f*late;
        D.z=length(D)*inclination;
        pelvis=length(D);
        auto orientation=along({},D);
        yaw=.72f-.32f*swim-.24f*late-.11f*out;
        body={{},orientation.x*cos(yaw)-orientation.z*sin(yaw),orientation.y,
              orientation.x*sin(yaw)+orientation.z*cos(yaw)};
    }
    V joint(int a,float z) const {return {(k[a]-k[1])/rad,(k[a+1]-k[2])/rad,z};}
    ScreenVert screen(V p)const{
        return {{p.x*scale+ox,p.y*scale+oy,p.z},shadow.proj(p)*V(ss,ss,1)+V{384,384,0}};
    }
    template<bool shadowPass>
    inline void triangle(int a,int b,int c,Mat m){
        constexpr int S=768;
        int W=shadowPass?S:w,H=shadowPass?S:h;
        V p=shadowPass?sc[a].s:sc[a].p;
        V u=shadowPass?sc[b].s:sc[b].p;
        V v=shadowPass?sc[c].s:sc[c].p;
        float area=(u.x-p.x)*(v.y-p.y)-(v.x-p.x)*(u.y-p.y);
        if(std::abs(area)<1e-6f)return;
        int xmin=std::max(0,(int)std::ceil(std::min(p.x,std::min(u.x,v.x))));
        int xmax=std::min(W-1,(int)std::floor(std::max(p.x,std::max(u.x,v.x))));
        int ymin=std::max(0,(int)std::ceil(std::min(p.y,std::min(u.y,v.y))));
        int ymax=std::min(H-1,(int)std::floor(std::max(p.y,std::max(u.y,v.y))));
        if(xmin>xmax||ymin>ymax)return;
        u=u-p;v=v-p;
        float xx=v.y/area,xy=-v.x/area,yx=-u.y/area,yy=u.x/area;
        for(int j=ymin;j<=ymax;++j){
            float fx=(xmin-p.x)*xx+(j-p.y)*xy,fy=(xmin-p.x)*yx+(j-p.y)*yy;
            for(int i=xmin;i<=xmax;++i,fx+=xx,fy+=yx){
                if(fx<-.0001f||fy<-.0001f||fx+fy>1.0001f)continue;
                float z=p.z+fx*u.z+fy*v.z;
                if constexpr(shadowPass){
                    float& d=depth[j*S+i];d=std::max(d,z);
                }else{
                    Surface& d=pixels[j*W+i];
                    if(z<d.z)continue;
                    d.z=z;d.m=m;
                    auto bary=[&](V x,V y,V z){return x+(y-x)*fx+(z-x)*fy;};
                    d.n=bary(vs[a].n,vs[b].n,vs[c].n);
                    d.uv=bary(vs[a].uv,vs[b].uv,vs[c].uv);
                }
            }
        }
    }
    inline void tri(int a,int b,int c,Mat m){triangle<true>(a,b,c,m);triangle<false>(a,b,c,m);}
    // A stitched surface of revolution or tube. The horizontal rings are
    // circular in parameter space. Surface derivatives include fabric folds.
    template<class Fn>void grid(Mat m,int nu,int nv,Fn fn){
        int size=nu*(nv+1);vs.resize(size);sc.resize(size);
        for(int i=0;i<=nv;i++){
            float t=float(i)/nv;
            for(int j=0;j<nu;j++){
                float a=j*tau/nu;
                Vertex& g=vs[i*nu+j];
                g=fn(t,cos(a),sin(a),a);
                sc[i*nu+j]=screen(g.p);
            }
        }
        for(int i=0;i<=nv;i++)for(int j=0;j<nu;j++){
            int a=i*nu+j;
            if(dot(vs[a].n,vs[a].n)>.00001f)continue;
            V du=vs[a+(j+1==nu?1-nu:1)].p-vs[a+(j? -1:nu-1)].p;
            V dv=vs[a+(i<nv?nu:0)].p-vs[a-(i?nu:0)].p;
            vs[a].n=N(cross(dv,du));
        }
        for(int i=0;i<nv;i++)for(int j=0;j<nu;j++){
            int a=i*nu+j,b=a+(j+1==nu?1-nu:1);
            tri(a,b,a+nu,m);tri(b,b+nu,a+nu,m);
        }
    }
    void oval(V center,V radii,Mat m,Plane ax=Plane{{},{1,0,0},{0,1,0},{0,0,1}},int n=20){
        grid(m,n,n/2,[&](float t,float c,float s,float)->Vertex{
            float alpha=(t-.5f)*tau*.5f;
            V u=V{cos(alpha)*c,sin(alpha),cos(alpha)*s};
            V coord=u*radii;
            return {center+(ax(coord)-ax.o),N(ax(u*V{1/radii.x,1/radii.y,1/radii.z})-ax.o),coord};
        });
    }
    void ball(V p,float r,Mat m,int n=10){oval(p,{r,r,r},m,{{},{1,0,0},{0,1,0},{0,0,1}},n);}
    void wheel(V start,V stop,float r,Mat m,float endR=-1,int n=28){
        auto b=along(start,stop);
        float len=length(stop-start);if(len<1e-5f)return;
        if(endR<0)endR=r;
        float bevel=.07f*std::min(r,std::min(endR,len*3));
        grid(m,n,5,[&](float t,float c,float s,float)->Vertex{
            int j=int(t*5+.5f);
            float d=(j<3? (j==2?bevel:0.f) : len-(j==3?bevel:0.f));
            float radLayer=(j==0||j==5?.00001f:(j<3?r:endR)-(j==1||j==4?bevel:0));
            V normal=j==0?-b.y:j==5?b.y:N(b.x*c+b.z*s+b.y*((r-endR)/len+(j==1?-1:j==4?1:0)));
            V coord{radLayer*c,d,radLayer*s};
            return {b(coord),normal,coord};
        });
    }
    void hose(V a,V b,V c,V d,float r,Mat m,int seg=22,int n=9,float rib=0){
        V Y=N(b-a), U=perp(Y,{1,0,0});
        grid(m,n,seg,[&](float t,float x,float z,float)->Vertex{
            float g=1-t;
            V point=a*(g*g*g)+b*(3*g*g*t)+c*(3*t*t*g)+d*(t*t*t);
            Y=N((b-a)*(g*g)+(c-b)*(2*t*g)+(d-c)*(t*t));
            U=perp(Y,U);V rad=U*x+cross(U,Y)*z;
            return {point+rad*r*(1+rib*cos(t*16*tau)),rad,{x*r,2*t,z*r}};
        });
    }
    void pipe(V a,V b,float r,Mat m,int n=8){hose(a,mix(a,b,.33f),mix(a,b,.67f),b,r,m,1,n);}
    // A darted heavy canvas suit. Two biased grain directions, an irregular
    // field of creases and extra bunching on the inside of flexed joints.
    static float wrinkle(float t,float c,float s,float angle,float bias,float flex){
        float k=t+bias,warp=.049f*sin(4.6f*t+3*c-2.8f*s+bias)+.042f*cos(6*t-2*s+bias);
        float u=k+.51f*c+.245f*s+warp;
        float v=k-.435f*c-.30f*s-.56f*warp;
        float wide=.036f*sin(5.8f*u+1.28f*sin(2.63f*k+2*angle))+.026f*sin(8.1f*v-1.36f*c);
        float k1=sin(5.3f*t+3.7f*c*cos(1.83f*t-bias)+1.7f*s+bias);
        float k2=sin(7.1f*t-3.25f*c+1.43f*s-bias);
        float ridge=.068f*sq(sat(.92f-8.f*std::abs(k1+.23f*k2)))*sat(.67f+.41f*k2);
        ridge-=.045f*sq(sat(.89f-7.f*std::abs(k2+.27f*k1)))*sat(.63f+.45f*k1);
        float d=cos(13.f*u+.92f*sin(6*t+2*s));
        float e=cos(16.f*v+1.7f*sin(4.8f*t-2.7f*c+bias));
        float f=.48f+.28f*sin(4*k+3*s)+.24f*cos(6*t+4*c);
        float dart=.040f*(d+.45f-.8f*sq(sat(d+.6f)))*f-.036f*sq(sat(-d))*(1-f);
        dart+=.030f*e*(1-f)-.043f*f*sq(sat(-e));
        return wide+(.09f+.49f*flex)*dart+ridge*(.64f+.41f*flex)+.004f*sin(32*u+cos(7*t-5*s)+bias)*flex;
    }
    // Sweep one continuous skin around a bent limb. Section frames are
    // parallel-transported to avoid spinning the wrinkles at an elbow.
    void limb(V a,V b,V d,bool leg,int side){
        V ab=b-a,bd=d-b;
        V basis=perp(N(ab),body.x);
        float bend=.12f;
        auto path=[&](float t){
            float q=t-.5f,h=std::max(bend-std::abs(q),0.f);
            float positive=std::max(q,0.f)+h*h/(4*bend);
            V center=a+ab*(2*t)+(bd-ab)*(2*positive);
            V tangent=N(mix(ab,bd,sat((q+bend)/(2*bend))));
            return std::pair<V,V>(center,tangent);
        };
        int nu=leg?44:34, nv=leg?92:64;
        grid(Canvas,nu,nv,[&](float t,float x,float z,float angle)->Vertex{
            auto section=path(t);
            V center=section.first,axis=section.second;
            basis=perp(axis,basis);V radial=basis*x+cross(basis,axis)*z;
            float r;
            if(leg){
                r=.862f-.185f*ease(.08f,.48f,t)+.044f*ease(.48f,.62f,t)-.218f*ease(.6f,.97f,t);
                r+=.035f*cos(39*t+.3f*side)*ease(.77f,.88f,t);
            }else {
                r=.551f+.023f*sin(11*t)-.082f*ease(.16f,.55f,t)-.151f*ease(.64f,.99f,t);
                r+=.032f*ease(.70f,.96f,t)*cos(52*t);
            }
            float clothCoord=t*(leg?5.55f:3.6f),fold=.37f+.82f*ease(.23f,0.f,std::abs(t-.5f))+.75f*ease(.78f,.93f,t);
            float f=wrinkle(clothCoord,x,z,angle,side*1.45f+(leg?2.7f:0.f),fold);
            float seam=.022f*ease(.974f,.998f,x*side);
            seam+=.016f*ease(.990f,.999f,z*.91f+side*x*.416f);
            r+=(leg?.94f:.64f)*f+seam;
            float foreshorten=(leg?.94f+.08f*ease(0,41,frame)+.14f*t*ease(6,75,frame):.95f-.045f*t);
            return {center+radial*(r*foreshorten),{},V{x*r,clothCoord,z*r}};
        });
        if(!leg)oval(a,{.54f,.55f,.545f},Canvas,body,24);
    }
    void hand(V wrist,V elbow,int side,float angle,float retreat){
        V dir=N(wrist-elbow);
        wheel(wrist-dir*.22f,wrist+dir*.08f,.374f,Gauntlet,.295f);
        wheel(wrist-dir*.206f,wrist-dir*.154f,.379f,Collar,.365f);
        wheel(wrist-dir*.143f,wrist-dir*.127f,.364f,Aged);
        V alongFinger=N({cos(angle),sin(angle),-retreat});
        V across={-sin(angle),cos(angle),0};
        across=across*(-float(side));
        V upper=cross(alongFinger,across);
        float open=ease(29,54,frame)*(1-ease(65,88,frame));
        float twist=1.12f-.96f*open-.88f*ease(89,109,frame)+.53f*ease(124,149,frame);
        if(side>0)twist*=.51f;
        across=across*cos(twist)+upper*sin(twist);
        upper=cross(alongFinger,across);

        Plane palm={wrist,across,alongFinger,-upper};
        float reach=side<0?1.147f-.13f*ease(10,38,frame)+.21f*ease(65,113,frame)-.38f*ease(136,152,frame):.856f;
        V knuckle=wrist+alongFinger*(.308f*reach);
        oval(knuckle,V{.269f,.454f,.205f}*reach,Gauntlet,palm,20);
        for(int i=0;i<4;i++){
            float t=(i-1.5f)*.124f, dr=.046f+.012f*i, len=(.708f-.066f*(i==0?1:0)-.091f*std::max(0,i-1))*reach;
            float thick=(.083f-.003f*i)*reach;
            V p=wrist+(across*t+alongFinger*.522f)*reach;
            V q=p+(alongFinger+across*(t*.18f))*(len*.52f)-upper*(dr*.18f);
            V end=q+(alongFinger+across*(t*.13f))*(len*.42f)-upper*(dr+.032f-.11f*ease(15,0,frame));
            end+=across*(.047f*ease(12,0,frame));
            wheel(p,q,thick,Gauntlet,thick*.94f,9);
            wheel(q,end,thick*.95f,Knuckle,thick*.71f,9);
            ball(q,thick*.96f,Gauntlet);ball(end,thick*.72f,Knuckle);
            ball(p,thick*1.02f,Knuckle);
        }
        V thumb=wrist+(across*(-.195f)+alongFinger*.17f)*reach;
        V end=thumb+(across*(-.257f)+alongFinger*.472f-upper*.176f)*reach;
        wheel(thumb,end,.127f*reach,Gauntlet,.085f*reach,12);ball(end,.085f*reach,Knuckle);
    }
    void boot(V heel,V toe,V ankle,int side,float stretch){
        float len=length(toe-heel);
        V Y=N(toe-heel);
        V Z=perp(Y,N({.04f*side,-.11f,.99f})),X=cross(Y,Z);
        Plane b={heel,X,Y,Z};
        // Inset leather heel and upper, double welt, shaped rubber outsole.
        float size=stretch;
        V ankleTop=b(0,.04f,-.55f);
        oval(ankleTop,{.556f*size,.58f*size,.55f*size},Leather,b,20);
        wheel(ankle,ankleTop,.56f*size,Leather,.525f*size,24);
        auto profile=[&](float t){
            return size*(.51f-.069f*ease(0,.26f,t)+.245f*ease(.248f,.785f,t)-.047f*ease(.78f,1,t));
        };
        auto solePoint=[&](float t,float x,float z){
            float q=sat(t/len);
            float radius=profile(q);
            float fraction=(t-q*len)/std::max(.01f,radius);
            float taper=sqrt(std::max(0.f,1-fraction*fraction));
            float bias=.064f*side*sin(q*tau-.6f);
            return b(size*bias+radius*x*taper,t,z+.04f*cos(q*5-.8f));
        };
        grid(Leather,32,30,[&](float t,float c,float s,float)->Vertex{
            float d=mix(-profile(0)*.94f,len+profile(1)*.94f,t);
            V p=solePoint(d,c*.91f,s*(.38f-.18f*t)*size-(.35f-.15f*t)*size);
            return {p,{},b.proj(p)};
        });
        for(int j=0;j<3;j++){
            grid(j==0?Band:Sole,32,32,[&](float t,float c,float s,float)->Vertex{
                float d=mix(-profile(0)*.999f,len+profile(1)*.999f,t);
                V p=solePoint(d,(j==1?1.f:.962f)*c,size*(.06f*s-.091f+.078f*j));
                return {p,{},b.proj(p)};
            });
        }
        // Shallow alternating V grooves, including the separate heel pad.
        for(int j=-2;j<=11;j++){
            float u=j*.094f;
            float y=u*len;
            float frac=(j<0||j>10?.55f:.814f);
            for(int sign:{-1,1}){
                V a=solePoint(y,sign*.15f,.135f*size);
                V d=solePoint(y+.10f,sign*frac,.135f*size);
                pipe(a,d,.035f*size,Tread,6);
            }
        }
    }
    void animateLimbs(){
        float advance=ease(0,30,frame),yawTurn=ease(68,122,frame);
        for(int side:{1,-1}){
            int j=side<0?6:11;
            V shoulder=body(side*1.128f,1.79f,.025f);
            V elbow=joint(j,0),wrist=joint(j+2,0);
            float reach=ease(9,31,frame)*(1-ease(67,100,frame));
            float push=ease(116,151,frame);
            float swing=(side<0?.51f*reach+1.74f*push:1.23f*ease(0,21,frame)*(1-ease(88,103,frame))+.91f*ease(112,138,frame));
            elbow.z=shoulder.z+.11f-swing*.67f;
            wrist.z=elbow.z-.19f-swing*1.15f;
            limb(shoulder,elbow,wrist,false,side);
            hand(wrist,elbow,side,k[j+4]*(tau/360),.15f+.95f*swing);
            j=side<0?16:22;
            V hip=body(.731f*side,pelvis-.24f,0);
            V knee=joint(j,0),heel=joint(j+2,0),toe=joint(j+4,0);
            V delta=knee-hip;delta.z=0;
            knee.z=hip.z+.16f+.47f*advance+.38f*ease(3.f,1.6f,length(delta));
            V calf=heel-knee;calf.z=0;
            float zPart=sqrt(std::max(2.3f,10.7f-dot(calf,calf)));
            // Left shin travels in front at the rare screen-space crossings.
            heel.z=knee.z+zPart+.37f+.16f*yawTurn-.23f*side;
            toe.z=heel.z-.085f;
            float size=.736f+.283f*advance+.22f*ease(62,155,frame);
            V ankle=heel-N(heel-knee)*(.48f*size)-V(0,0,.33f*size);
            limb(hip,knee,ankle,true,side);
            V dir=N(ankle-knee);
            wheel(ankle-dir*.18f,ankle+dir*.13f,.56f*size,Leather,.529f*size);
            wheel(ankle-dir*.13f,ankle-dir*.075f,.564f*size,Collar);
            wheel(ankle-dir*.051f,ankle-dir*.025f,.559f*size,Band);
            boot(heel,toe,ankle,side,size);
        }
    }

    void torso(){
        auto A=body;
        // Chest and seat, with a raised shoulder yoke. Radius is compressed
        // by the two load-bearing harnesses and the waist cinch.
        grid(Canvas,66,84,[&](float t,float x,float z,float angle)->Vertex{
            float y=mix(.8f,pelvis+.7f,t);
            float hip=ease(pelvis-1.35f,pelvis-.05f,y);
            float shoulder=ease(.82f,1.65f,y)*(1-ease(1.72f,2.9f,y));
            float width=.78f+.44f*ease(.79f,1.64f,y)+.26f*shoulder+.27f*hip;
            float depth=.79f+.19f*ease(.88f,1.79f,y)+.13f*hip;
            float end=sqrt(std::max(.0005f,1-sq(sat((y-pelvis+.05f)/.63f))));
            float f=wrinkle(y,x,z,angle,.34f,.76f)+.022f*sin(11*y+4*x);
            V coord{x*(width+f)*end,y,z*(depth+f)*end};
            return {A(coord),{},coord};
        });
        wheel(A(0,.61f,0),A(0,1.26f,0),.75f,Collar,1.016f,48);
        for(int i=0;i<4;i++){
            float y=.75f+i*.114f;
            wheel(A(0,y,0),A(0,y+.074f,0),.892f+i*.061f,i==1?Aged:Collar,.876f+i*.06f,54);
        }

        float belt=pelvis-1.12f;
        auto band=[&](float y,float height,float r,float dep,Mat m){
            grid(m,54,5,[&](float t,float c,float s,float)->Vertex{
                float inset=t<=.01f||t>=.99f?.10f:0.f;
                V p{(r-inset)*c,y+height*(t-.5f)-.15f*s-.055f*c,(dep-inset)*s};
                return {A(p),{},p};
            });
        };
        band(belt,.86f,1.435f,1.106f,Leather);
        for(int i:{-1,1}){
            band(belt+i*.324f,.1f,1.45f,1.122f,Collar);
            band(belt+i*.264f,.043f,1.46f,1.133f,Thread);
            // Cross-stitched webbing that holds the tank away from the helmet.
            auto strap=[&](float local,float width,Mat m){
                grid(m,12,26,[&](float t,float c,float s,float)->Vertex{
                    float y=1.17f+t*(belt-.96f);
                    float x=i*(.89f-.37f*t+.11f*sin(5*t));
                    V p{x+c*width+local,y,.91f+.08f*t+.026f*cos(5*t)+.052f*s};
                    return {A(p),{},p};
                });
            };
            strap(0,.168f,Leather);
            strap(i*.128f,.016f,Thread);
            strap(-i*.128f,.016f,Thread);
            auto buckle=[&](float s,float grip){
                V u{.46f,0,-.90f*i},v{.90f*i,0,.46f};
                V p{1.30f*i,belt-.13f,.51f};
                for(int sign:{-1,1}){
                    auto local=[&](float a,float b){return A(p+v*s+u*a+V(0,b,0));};
                    pipe(local(.20f*sign,-.25f),local(.20f*sign,.25f),grip,Chrome);
                    pipe(local(-.20f,.25f*sign),local(.20f,.25f*sign),grip,Chrome);
                }
            };
            buckle(.11f,.043f);
            auto buckleplate=A(i*1.395f,belt-.139f,.557f);
            Plane plateBasis{buckleplate,A.x*.46f-A.z*(.89f*i),A.y,A.x*(.89f*i)+A.z*.46f};
            grid(Chrome,12,4,[&](float t,float c,float s,float)->Vertex{
                V l{c*.174f,(t-.5f)*.464f,.056f+s*.038f};
                return {plateBasis(l),{},l};
            });
            // Small domed belt weights.
            oval(A(i*1.35f,belt-.12f,.59f),{.15f,.312f,.26f},Band,A);
        }
        auto hook=[&](float y){return A(-1.185f,y,.345f);};
        float drift=.075f*sin(.155f*frame);
        hose(A(-1.13f,1.78f,.34f),A(-1.73f,2.64f,.43f),A(-2.34f+drift,3.95f,.59f),A(-1.90f+drift,3.45f,.59f),.105f,Carbone,32);
        hose(A(-1.90f+drift,3.45f,.59f),A(-1.71f,3.26f,.59f),A(-1.51f,3.02f,.56f),hook(3.59f),.043f,Chrome);
    }
    void apparatus(){
        auto A=body;
        float slide=.225f*ease(0,45,frame)+.05f;
        Plane T{A(slide,1.435f,1.434f),A.x,A.y,A.z};
        float radius=.572f;
        oval(T(0,0,0),{radius,.486f,radius},Cap,T,46);
        auto cyl=[&](float y,float height,float r,Mat m,float end=-1){
            wheel(T(0,y,0),T(0,y+height,0),r,m,end,52);
        };
        // Oxidized enamel bottle, rolled edges and crimp ribs.
        cyl(-.459f,.20f,.128f,Aged);
        cyl(-.05f,3.02f,radius,Tank);
        cyl(-.045f,.359f,radius+.012f,Cap);
        cyl(.312f,.31f,radius+.034f,Leather);
        cyl(.334f,.054f,radius+.046f,Aged);
        cyl(.587f,.04f,radius+.053f,Collar);
        cyl(.625f,.021f,radius+.026f,Seam);
        cyl(2.184f,.233f,radius+.034f,Band);
        cyl(2.21f,.045f,radius+.051f,Aged);
        cyl(2.374f,.052f,radius+.046f,Collar);
        for(int i=0;i<5;i++){
            cyl(2.448f+i*.09f,.049f,radius+.015f+(i%2)*.007f,Tank,radius-.003f);
        }
        cyl(2.893f,.18f,radius+.027f,Band);
        cyl(3.065f,.094f,radius+.009f,Collar,.48f);
        cyl(3.15f,.018f,.443f,Band);
        for(int sign:{-1,1}){
            V L=T(sign*.534f,.5f,0),M=T(sign*.534f,2.235f,0);
            wheel(L-A.y*.135f,L+A.y*.135f,.102f,Aged);
            wheel(M-A.y*.084f,M+A.y*.084f,.093f,Chrome);
            pipe(T(sign*.444f,.48f,-.69f),L,.082f,Leather);
            pipe(T(sign*.435f,2.264f,-.66f),M,.078f,Leather);
            for(float y:{.38f,.54f})ball(T(sign*.564f,y,.172f),.046f,Chrome);
        }
        // Helmet spun from bronze sheet with rolled lip, flange studs,
        // port rings, tinted glass and an oxidized side valve.
        float turn=.13f-.05f*ease(0,87,frame);
        Plane H={{},A.x*cos(turn)-A.z*sin(turn),A.y,A.x*sin(turn)+A.z*cos(turn)};
        oval({}, {1,1,.97f},Brass,H,76);
        for(float v:{.68f,.764f}){
            float radius=std::sqrt(1-v*v)+.051f;
            wheel(H(0,v,0),H(0,v+.049f,0),radius,Aged,radius-.034f,60);
        }
        for(int i=0;i<17;i++){
            float a=i*tau/17;
            ball(H(.766f*cos(a),.698f,.766f*sin(a)),.045f,Chrome,7);
        }
        for(int i:{-1,1}){
            float mult=i<0?1.074f:.87f;
            V outward=N(H.x*i-H.z*.185f-H.y*.07f),vertical=perp(outward,H.y);
            V tang=cross(outward,vertical);
            V p=outward*.89f;
            auto hub=[&](float a,float b,float r,Mat m){
                wheel(p+outward*(a*mult),p+outward*(b*mult),r*mult,m,-1,34);
            };
            hub(-.032f,.109f,.431f,Collar);
            hub(.087f,.143f,.423f,Aged);
            hub(.136f,.209f,.342f,Leather);
            hub(.183f,.258f,.30f,Aged);
            hub(.257f,.272f,.245f,Glass);
            // Catch light on each lip of the oxidized inspection port.
            grid(Aged,36,8,[&](float t,float c,float s,float)->Vertex{
                V a=vertical*c+tang*s;
                V n=a*sin(tau*t)+outward*cos(tau*t);
                V q=(a*.289f+outward*.258f+n*.023f)*mult;
                return {p+q,n,q};
            });
            for(int j=0;j<10;j++){
                float t=j*tau/10;
                ball(p+outward*(.16f*mult)+(vertical*cos(t)+tang*sin(t))*(.368f*mult),.037f*mult,Chrome,7);
            }
            for(int j:{-1,1}){
                V pos=p+outward*(.286f*mult)+vertical*(.074f*j*mult);
                pipe(pos-tang*(.247f*mult),pos+tang*(.247f*mult),.022f,Aged);
            }
        }
        // A springy, ribbed hose between the relief valve and bottle.
        float sw=.058f*sin(.071f*frame);
        V valve=H(1.17f,-.07f,-.045f);
        // An annular joint where the two shell pressings meet.
        grid(Aged,80,8,[&](float t,float c,float s,float)->Vertex{
            V a=H.x*c+H.z*(s*.97f);
            V n=a*sin(tau*t)+H.y*cos(tau*t);
            V q=a*.922f+H.y*.392f+n*.018f;
            return {q,n,q};
        });
        for(int i=0;i<11;i++){
            float a=.14f+(i*.28f);
            ball(H(.881f*cos(a),.435f,.86f*sin(a)),.029f,Chrome,8);
        }
        V arch=H(1.825f,.228f+sw,.58f);
        hose(valve,H(1.37f,-.282f,.10f),H(1.84f,-.29f+sw,.40f),arch,.066f,Carbone,29,10,.043f);
        hose(arch,H(1.83f,.587f+sw,.76f),T(.77f,.62f,-.33f),T(.4f,.682f,-.29f),.072f,Carbone,32,10,.049f);
        hose(H(-.96f,.78f,.26f),H(-1.49f,.84f,.12f),H(-1.11f,1.29f,.24f),T(-.46f,.4f,-.22f),.075f,Carbone);
        ball(H(-.96f,.78f,.26f),.135f,Aged);
        wheel(T(-.28f,-.55f,-.205f),T(-.28f,-.38f,-.205f),.103f,Aged);
        for(float y:{-.579f,-.515f}){
            wheel(T(-.47f,y,-.232f),T(-.15f,y,-.232f),.052f,Chrome);
        }
    }

    float sunVisibility(V p,float dn)const{
        V map=shadow.proj(p)*V(ss,ss,1)+V{384,384,0};
        if(map.x<4||map.y<4||map.x>763||map.y>763)return 1;
        float bias=.018f+.054f*sat(1-dn*2);
        int x=std::floor(map.x),y=std::floor(map.y);
        float fx=map.x-x,fy=map.y-y;
        auto cmp=[&](int i,int j){return sat(11.f*(map.z+bias-depth[(y+j)*768+x+i])+.57f);};
        float f=0;
        for(int dy=-1;dy<=2;dy++)for(int dx=-1;dx<=2;dx++){
            float weight=(2-std::abs(dx-fx))*(2-std::abs(dy-fy));
            f+=cmp(dx,dy)*weight;
        }
        return f/16.f;
    }
    float ambient(int i,int j,V n,float z)const{
        // Contact darkening from occluding geometry in the rendered surface.
        static constexpr float samples[][2]={{.04f,.08f},{.01f,-.1f},{.114f,-.014f},{-.113f,.02f},
             {.248f,.152f},{-.174f,.21f},{-.113f,-.221f},{.162f,-.246f},
             {.437f,-.313f},{.24f,.57f},{-.45f,.31f},{-.37f,-.47f}};
        float occ=0;
        for(auto& v:samples){
            int a=i+int(v[0]*scale),b=j+int(v[1]*scale);
            if(a<0||a>=w||b<0||b>=h)continue;
            float dz=pixels[b*w+a].z-z;
            if(dz<-.4f||dz>2.7f)continue;
            float r2=sq(v[0])+sq(v[1])+sq(dz);
            occ+=sat((n.x*v[0]+n.y*v[1]+n.z*dz)/sqrt(r2)-.065f)/(1+.71f*r2);
        }
        return std::max(.17f,1.f-.133f*occ);
    }
    V shade(int i,int j,const Surface& s)const{
        V p={(i-ox)/scale,(j-oy)/scale,s.z};
        V n=N(s.n);if(n.z<0)n=-n;
        float up=ease(0,26,frame),turn=ease(46,97,frame),end=ease(130,186,frame);
        float distance=1-ease(0,34,frame);
        float occ=ambient(i,j,n,s.z);
        V lp=body.proj(p);
        // Soft proximity beneath the cylinder, helmet, and weight belt.
        float rigShade=1;
        if(s.m==Canvas){
            float underCylinder=ease(1.1f,.36f,std::abs(lp.x-.17f))*ease(.7f,1.1f,lp.y)*(1-ease(4.42f,5.07f,lp.y))*ease(.1f,.9f,lp.z);
            float underBelt=ease(.82f,.34f,std::abs(lp.y-(pelvis-1.20f)));
            float underCollar=ease(1.76f,1.f,lp.y)*ease(1.39f,.83f,std::abs(lp.x));
            rigShade=(1-.81f*underCylinder)*(1-.51f*underBelt)*(1-.75f*underCollar);
            occ*=rigShade;
        }
        float a=noise(s.uv*5),b=noise(s.uv*19),c=noise(s.uv*61),t=noise(s.uv*112);
        float roughness=.014f;
        V base,sun=V{1,.847f,.615f};
        float spec=.36f,power=32;
        switch(s.m){
        case Canvas: base={1,.906f,.713f};roughness=.078f;spec=.40f;break;
        case Seam: base={.38f,.33f,.24f};roughness=.027f;break;
        case Collar: base={.23f,.20f,.17f};spec=.43f;break;
        case Gauntlet:base={.40f,.355f,.29f};roughness=.052f;break;
        case Knuckle:base={.51f,.43f,.33f};spec=.53f;break;
        case Brass:base={.81f,.54f,.128f};roughness=.029f;spec=2.2f;power=75;break;
        case Aged:base={.44f,.279f,.135f};roughness=.047f;spec=1.27f;power=87;break;
        case Chrome:base={.649f,.635f,.60f};spec=1.85f;power=95;break;
        case Tank:base={.35f,.629f,.739f};roughness=.033f;spec=.56f;power=55;break;
        case Cap:base={.75f,.82f,.83f};roughness=.031f;spec=1.01f;power=39;break;
        case Band:base={.133f,.162f,.201f};spec=.41f;break;
        case Glass:base={.065f,.133f,.158f};spec=1.62f;power=105;break;
        case Leather:base={.169f,.125f,.114f};spec=.31f;roughness=.052f;break;
        case Sole:base={.03f,.034f,.049f};spec=.047f;break;
        case Tread:base={.117f,.127f,.142f};spec=.063f;break;
        case Carbone:base={.081f,.083f,.093f};spec=.46f;break;
        case Thread:base={.44f,.37f,.24f};break;
        }
        n=N(n+V(b,c,t)*roughness);
        float nd=dot(n,light),sky=sat(.52f-.53f*n.y);
        float vis=nd>-.16f?sunVisibility(p,nd):0;
        float early=ease(11,34,frame)*(1-ease(64,89,frame));
        float bounce=early*(.63f+.37f*ease(44,61,frame))*ease(3.6f,5.9f,p.y);
        float torsoBounce=early*ease(.61f,1.6f,p.y);
        float openSky=sat(.30f*bounce+.081f*torsoBounce);
        vis=mix(vis,1.f,openSky);
        float rim=1-sat(n.z),fresnel=sq(sq(rim));
        float lambert=std::sqrt(std::max(0.f,nd+.019f));
        V halfV=N(light+V{0,0,1});
        float h=sat(dot(halfV,n));
        float directStrength=246.f+112.f*up+43.f*turn;
        float diffuse=lambert*directStrength*vis;
        if(s.m==Canvas||s.m==Gauntlet||s.m==Knuckle){
            float sideLit=sat(dot(n,N(V{-.87f,-.76f,-.16f}))+.11f);
            float width=ease(-.9f,.1f,-p.x+.15f*p.y);
            diffuse+=(sideLit*sideLit)*((111*torsoBounce+43*bounce)*(.06f+.94f*width)+110*distance);
            float cloudBounce=sat(dot(n,N(V{-.84f,-.58f,-.18f})));
            diffuse+=sq(cloudBounce)*(39+11*turn)*(.1f+.90f*width);
            // Light admitted by a break between clouds above the breastplate.
            float shafts=ease(.05f,.6f,n.z)*ease(.61f,.94f,sideLit);
            diffuse+=shafts*(41+88*distance)*(1-.75f*turn);
            if(s.m==Canvas){
                diffuse*=mix(.58f,1.f,rigShade);
                diffuse*=1-.38f*early*ease(4.f,5.f,p.y)*(1-ease(5.35f,6.05f,p.y));
            }
            diffuse+=44.f*early*sky*sky;
            if(s.m!=Canvas)diffuse+=110.f*early*sky;
        }
        V illum=mix(V{1,.95f,.84f},sun,up);
        float shine=std::pow(h,power);
        float specular=spec*(396.f*shine+172.f*fresnel*lambert)*vis;
        float coarse=.925f+.097f*a+.119f*b+.075f*c+.064f*t;
        float film=.74f-.225f*turn+.04f*end;
        // Soft sky fill and a second, cool bounce from the cloud bed.
        float fill=film*(11+34*distance+9*(1-turn)+sky*(29.f+24*distance));
        V ambientLight=V(.46f,.81f,1.f)*(fill+rim*rim*9)+V(8,5,2)*sky;
        if(s.m==Brass||s.m==Chrome||s.m==Aged||s.m==Glass){
            V refl=n*(2*n.z)-V(0,0,1);
            float top=ease(.55f,.94f,-refl.y+.12f*a);
            float edge=ease(.49f,.94f,-refl.z);
            float env=22.f+65.f*top+29.f*edge+21.f*sq(sat(refl.x-.11f));
            if(s.m==Brass){
                env+=76*sat(-refl.y)*sky;
                coarse*=.967f+.093f*noise(s.uv*12)+.125f*c+.048f*sin(s.uv.y*111);
                base=mix(base,V{.68f,.63f,.51f},(1-ease(11,44,frame))*.89f);
                float glint=std::pow(sat(dot(n,N(V(-.65f,.65f,.42f)))),42.f);
                env+=117*glint+100*sat((c+b*.3f-.6f)*3.f)*sky;
                diffuse*=.53f;specular+=(122*std::pow(h,13.f)+1409*std::pow(h,355.f))*vis;
                float muted=1-ease(8,36,frame);
                specular*=1-.836f*muted;
                diffuse*=1-.327f*muted;
                // Grazing reflections from the broad bank beneath the sun.
                float broad=std::pow(sat(dot(n,N(V(-.69f,.57f,.45f)))),28.f);
                float thin=std::pow(sat(dot(n,N(V(-.68f,.60f,.403f)))),128.f);
                env+=broad*45+thin*111+44*sq(rim);
            }
            ambientLight=V{1,.89f,.72f}*env*(.36f+.82f*sky)+V{.54f,.82f,.99f}*(58*top+29*edge*sky);
        }
        if(s.m==Tank||s.m==Cap){
            ambientLight+=V{20,28,31}*(.49f+.49f*sky+.96f*sq(n.x));
            coarse*=.964f+.064f*a+.103f*b;
            float tubeShine=std::pow(sat(-dot(n,body.x)*.65f+dot(n,body.z)*.76f),5.f);
            ambientLight+=V{62,60,55}*(tubeShine*(.26f+.72f*early+.76f*distance));
            ambientLight+=V{14,16,17}*ease(2.06f,2.72f,body.proj(p).y);
            if(s.m==Cap)ambientLight+=V{37,36,27}*sky;
        }
        if(s.m==Sole||s.m==Tread){
            diffuse*=.14f;specular*=.19f;
            ambientLight=V{20,28,42}*(.64f+.8f*sky);
        }
        V key=(base*illum)*(coarse*diffuse)+V{1,.943f,.846f}*specular;
        V indirect=(base*ambientLight)*(occ*coarse);
        V col=indirect+key*(.58f+.42f*occ);
        if(s.m==Tank||s.m==Cap||s.m==Band){
            // Curved reflection of the opening in the clouds. The initial
            // head-on view catches a broad line, contracting as he turns.
            float bright=1-ease(61,91,frame);
            float cloud=std::pow(sat(dot(n,N(V(-.265f,-.18f,.931f)))),6.f);
            float edge=std::pow(1-sat(n.z),2.f);
            float y=lp.y-1.435f;
            float ribs=ease(2.33f,2.53f,y);
            float mount=1-.49f*ease(.26f,.11f,std::min(std::abs(y-.46f),std::abs(y-2.32f)));
            if(s.m==Tank){
                V steel=V{.7f,13.f,21.f}+V{22,27,24}*bright+V{2,8,11}*end+V{3,4,9}*ribs;
                steel+=V{8,9,8}*(1-edge)+V{66,65,56}*(cloud*bright)+V{31,30,28}*edge*(.7f+.3f*bright);
                steel+=V{31,40,41}*sat(-n.x-.56f)*(1+.21f*bright);
                steel+=V{9,15,18}*ribs;
                steel=steel*(1-.11f*distance);
                float thin=std::pow(sat(dot(n,N(V(-.94f,-.11f,.32f)))),20.f);
                steel+=V{27,29,31}*(thin*sat(.7f+b));
                col=mix(col,(steel*coarse)*mount+key*.3f,.905f);
            }else if(s.m==Cap){
                col+=V{24,20,13}*(cloud+.22f)*mount;
            }else col+=V{12,13,14}*(cloud+.52f)*(.58f+.54f*bright);
        }
        if(s.m==Leather||s.m==Aged||s.m==Chrome||s.m==Collar){
            float shine=ease(.24f,.87f,-n.y);
            col+=V{30,26,20}*(shine+.18f)*(.62f+.4f*early+.47f*distance)*occ;
            if(s.m==Chrome)col+=V{14,29,41}*occ;
        }
        if(s.m==Brass)col+=V{39,28,9}*sky+V{14,16,17}*distance;
        if(s.m==Canvas){
            col+=V{5,9,12}*(.36f+sky+rim*rim)*(1-turn*.33f)*occ;
            col=col*(1-.18f*distance);
            // Shoulder facing the opening catches cool light even when
            // shaded by the helmet in projection.
            float bounceLift=ease(3.55f,2.44f,p.y)*ease(.29f,1.04f,-p.x);
            col+=V{26,25,20}*(bounceLift*(.75f+sky)*distance*occ);
        }
        if(s.m==Knuckle||s.m==Gauntlet)col+=V{17,13,9}*(.48f+sky)*occ;
        if(s.m==Leather||s.m==Sole||s.m==Tread){
            float leatherSheen=std::pow(sat(dot(n,N(V{-.59f,-.67f,.45f}))),6.f);
            col+=V{21,25,26}*(leatherSheen*distance);
        }
        // Highlights desaturate on the curved visor and shoulder folds.
        float peak=std::max(col.x,std::max(col.y,col.z));
        col=mix(col,V{290,274,244},ease(245,497,peak)*.73f);
        col+=V{.78f,1.47f,3.67f};
        float haze=(.147f+.077f*sat((p.y-4.f)/4.f))*distance;
        col=mix(col,V{133,178,207},haze);
        return col;
    }
    void render(unsigned char *rgb,int W,float *matte,float weight){
        torso();animateLimbs();apparatus();
        for(int y=0;y<h;y+=ns)for(int x=0;x<w;x+=ns){
            unsigned char* p=rgb+((sy+y/ns)*W+sx+x/ns)*3;
            V sum{};int count=0;
            for(int v=0;v<ns;v++)for(int u=0;u<ns;u++){
                auto& q=pixels[(y+v)*w+x+u];
                if(q.z<=-9999)continue;
                V col=shade(x+u,y+v,q);
                sum+=V{std::min(255.f,col.x),std::min(255.f,col.y),std::min(255.f,col.z)};
                count++;
            }
            if(count>0){
                if(matte)matte[(sy+y/ns)*W+sx+x/ns]+=weight*float(count)/(ns*ns);
                sum=(sum+V(p[0],p[1],p[2])*float(ns*ns-count))/float(ns*ns);
                p[0]=uint8_t(sum.x+.5f);p[1]=uint8_t(sum.y+.5f);p[2]=uint8_t(sum.z+.5f);
            }
        }
    }
};
inline void draw(unsigned char* rgb,int W,int H,double frame,float *matte=nullptr,float weight=1){
    Figure figure(W,H,(float)frame);figure.render(rgb,W,matte,weight);
}
} // namespace diver
#endif
