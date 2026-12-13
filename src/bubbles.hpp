#ifndef RISEI_BUBBLES_HPP
#define RISEI_BUBBLES_HPP

// Exhaled air. Projected dimensions use the 1280 x 720 framing of the camera.
// Each knot follows the core of a gas pocket. Small bubbles released along it
// lag behind in the wake. All turbulence is a function of space and time.
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace bubbles {
namespace detail {

inline float sat(float x) { return std::clamp(x,0.f,1.f); }
inline float ramp(float a,float b,float x) {
    x = sat((x-a)/(b-a));
    return x*x*(3.f-2.f*x);
}
inline float mix(float a,float b,float x){return a+(b-a)*x;}
inline float sq(float x){return x*x;}
struct Random {
    uint32_t state;
    float next() {
        state ^= state<<13; state ^= state>>17; state ^= state<<5;
        return float(state >> 8)*(1.f/16777216.f);
    }
    float spread(){float a=next(),b=next(),c=next();return a+b+c-1.5f;}
};
struct Key {float frame,x,y,radius;};
template<std::size_t N> inline Key at(const Key (&k)[N], float t) {
    if(t<=k[0].frame)return k[0];
    if(t>=k[N-1].frame)return k[N-1];
    std::size_t i=0;while(k[i+1].frame<t)++i;
    const Key &a=k[i?i-1:0], &b=k[i], &c=k[i+1], &d=k[std::min(i+2,N-1)];
    float span=c.frame-b.frame, f=(t-b.frame)/span;
    auto interpolate=[&](float Key::*p){
        return mix(b.*p,c.*p,f*f*(3-2*f))+
            span*f*(1-f)*((1-f)*(c.*p-a.*p)/(c.frame-a.frame)-f*(d.*p-b.*p)/(d.frame-b.frame));
    };
    return {t,interpolate(&Key::x),interpolate(&Key::y),interpolate(&Key::radius)};
}

struct Drop {
    float x,y,z,r,opacity,phase,wave; // depth runs from -1 (far) to +1
};
struct Stream {
    std::vector<Drop> drops;
    float frame;
    Key dome;
    explicit Stream(float t):frame(t) {
        static constexpr Key helmet[]={
            {0,769,351,21},{12,761,342,22},{24,751,336,23},{36,745,327,24},
            {48,738,312,26},{60,732,285,27},{72,725,255,28},{84,719,230,29},
            {96,713,218,30},{108,707,218,31},{120,703,230,32},{132,700,241,33},
            {144,698,252,34},{156,697,261,35},{168,695,268,36},{180,688,271,37},
            {191,683,271,37}};
        dome=at(helmet,t);
        drops.reserve(5000);
    }
    void add(float x,float y,float z,float r,float a,float p,float w) {
        if(y<-r*1.2f||r<.055f||a<.008f)return;
        // Most air starts behind the crown. A few droplets travel on its near side.
        const float delta=y-dome.y;
        float shadow=ramp(dome.radius+12,dome.radius-6,std::abs(x-dome.x))*
            ramp(-6-r,5-r,delta);
        a*=1.f-shadow*(1.f-.20f*ramp(.25f,.9f,z)*ramp(5,1,r));
        a*=ramp(60.f,22.f,delta);
        if(frame>125)a*=.18f+.82f*ramp(160,181,frame);
        if(a>.008f)drops.push_back({x,y,z,r,a,p,w});
    }
    template<std::size_t N> void trail(const Key (&k)[N], uint32_t id,
            int rate,float upward,float life,float spread,float breakup,float mass) {
        float t=frame;
        if (t<k[0].frame||t>k[N-1].frame+life*1.2f)return;
        float seed=id*.971f;
        Key head=at(k,t);
        float rise=ramp(k[0].frame,k[0].frame+3,t);
        float proximity=.50f+.50f*ramp(0,20,t);
        float gas=mass*rise*proximity;
        float wave=std::max(breakup,ramp(190,58,head.y));
        // A few of the over-expanded pockets tear apart in the light.
        float burst=id==2?ramp(30,51,t):id==3?ramp(38,52,t):id==4?ramp(52,71,t):id==5?ramp(72,83,t):0.f;
        if(t<k[N-1].frame) {
            // As the pocket flattens, shed smaller satellite lobes on its rim.
            float rx=head.radius*(.99f+.042f*std::sin(seed+t*.59f));
            add(head.x,head.y,.36f,rx,gas*(.97f-.17f*wave)*(1-.63f*burst),seed,wave);
            Random rng{(id+11u)*19810291u};
            for(int i=0;i<29;i++) {
                float p=6.28318f*rng.next();
                float width=.57f+(.53f+.57f*burst)*rng.next();
                float depth=rng.next()*1.5f-.65f;
                float r=rx*(.04f+.50f*sq(rng.next()));
                float shape=ramp(.12f+rng.next()*.48f,.95f,wave);
                float bx=head.x+rx*width*std::cos(p+.18f*std::sin(t*.51f+p*3));
                float by=head.y+rx*width*(.69f*std::sin(p+.044f*t)+.30f);
                add(bx,by,depth,r*shape,gas*shape*(1-.43f*burst),seed+p,wave*.83f);
            }
        }
        int first=std::max(int(k[0].frame),int(std::floor(t-life*1.2f)));
        int last=std::min(int(std::floor(t)),int(k[N-1].frame)-1);
        for(int b=first;b<=last;++b) {
            uint32_t batch=(id*203483u+uint32_t(b+201))*2654435761u;
            Key start=at(k,float(b)), end=at(k,float(b+1));
            for(int i=0;i<rate;++i) {
                Random rng{batch^(uint32_t(i)*1743517993u)};
                float u=rng.next(),age=t-(b+u);
                if(age<0)continue;
                float lifei=life*(.65f+.55f*rng.next());
                if(age>lifei)continue;
                float p=rng.next()*6.28318f, d=rng.next(), z=rng.spread();
                float vx=rng.spread(), vy=rng.spread(), size=rng.next();
                float tiny=rng.next(), bright=rng.next();
                float x=mix(start.x,end.x,u),y=mix(start.y,end.y,u),r=mix(start.radius,end.radius,u);
                float vortex=.08f*b+seed;
                float roll=p+age*(.125f+.05f*z)+.28f*std::cos(vortex);
                float cloud=spread*(.15f+age*.022f);
                float edge=(.23f+.89f*d)*r;
                float drift=(1-std::exp(-.08f*age));
                x+=std::cos(roll)*edge+cloud*vx+drift*(8*std::sin(.192f*b+seed+.075f*t)+.21f*age);
                y+=std::sin(roll)*edge*.73f+r*.41f-
                    upward*age*(.99f+vy*.17f+size*.08f)+cloud*.26f*z;
                // Curl the expanding wake, including its boundary.
                float s=seed*.47f+.09f*t;
                x+=drift*(6.5f*std::sin(.12f*y+s)+1.6f*std::sin(.26f*y+s-x*.151f));
                y+=drift*(6.5f*std::cos(.123f*x-.072f*y+s)+2.0f*std::sin(.19f*x+s));
                float gain=std::max(.39f,r/14.f);
                float rr=(.17f+.46f*tiny+.88f*std::pow(size,8.f))*std::sqrt(gain);
                float eddy=std::max(breakup,ramp(205,104,y));
                if(size>.938f)rr+=std::pow((size-.938f)/.062f,3.f)*r*.28f*eddy;
                // Short-lived coalescence along high-pressure ripples in the wake.
                float ring=.5f+.5f*std::sin(vortex*3.7f+.025f*age+z);
                rr*=.76f+.58f*ring;
                if(size>.97f&&id<11)rr+=ramp(25,34,t)*sq((size-.97f)/.03f)*r*.30f*ring;
                float a=mass*proximity*(.40f+.60f*bright)*ramp(0.f,2.5f,age)*ramp(lifei,.54f*lifei,age);
                add(x,y,z*.75f,rr,a,seed+13.f*p,eddy);
            }
        }
    }

    void breathe(int from,int to,int rate,float offset,float velocity,float force) {
        for(int b=std::max(from,int(std::floor(frame))-21);b<=std::min(to,int(std::floor(frame)));++b) {
            uint32_t batch=(uint32_t(150+from)*45331u+uint32_t(b+200))*1738751u;
            for(int j=0;j<rate;++j) {
                Random rng{batch^(uint32_t(j)*1832014379u)};
                float age=frame-(b+rng.next());
                if(age<0)continue;
                float spin=rng.next()*6.28318f;
                float w=rng.spread();
                float px=offset+6.f*std::sin(.21f*b)+w*(4+.75f*age);
                float cx=dome.x+px+age*.35f+std::cos(age*.39f+spin)*(2+.27f*age);
                float cy=dome.y+16.f-(velocity+.55f*rng.spread())*age+5.f*std::sin(age*.29f+spin)+rng.spread()*5.f;
                float rr=.14f+.48f*rng.next()+1.1f*std::pow(rng.next(),12.f);
                float a=force*ramp(0,3,age)*ramp(21,9,age)*(.4f+.6f*rng.next());
                if(frame>125.f)a*=.16f+.84f*ramp(160,181,frame);
                if(a>.01f)drops.push_back({cx,cy,.98f+w*.08f,rr,a,spin,.33f});
            }
        }
    }
    void make() {
        // Earlier breath already in shot, a pair of pockets just above the visor.
        static constexpr Key a1[]={{-49,740,360,3},{-23,711,274,6},{0,699,196,7},
          {12,700,149,10},{24,701,94,14},{36,705,31,19},{48,710,-35,23}};
        static constexpr Key a2[]={{-45,748,356,3},{-21,728,267,6},{0,732,192,7},
          {12,728,144,10},{24,726,89,13},{36,727,31,17},{48,722,-35,20}};
        static constexpr Key b1[]={{-16,752,357,3},{0,750,298,8},{12,744,250,10},
          {24,740,195,11},{36,739,140,13},{44,741,110,15},{52,756,79,17},
          {60,762,31,20},{72,753,-44,20}};
        // The next release grows as the camera follows the diver upwards.
        static constexpr Key c1[]={{10,760,366,4},{16,758,320,10},{24,755,267,12},
          {32,753,207,14},{40,748,165,14},{48,743,108,16},{56,752,54,17},{72,760,-40,20}};
        static constexpr Key c2[]={{13,756,358,4},{20,760,315,8},{32,763,258,13},
          {44,766,189,15},{56,773,115,17},{64,774,75,17},{72,758,32,18},{86,733,-40,23}};
        static constexpr Key c3[]={{32,756,344,4},{40,750,298,11},{48,747,250,15},
          {56,749,195,17},{64,750,140,19},{72,757,74,19},{80,769,17,21},{89,772,-39,26}};
        static constexpr Key c4[]={{48,738,318,4},{52,725,298,10},{60,719,254,11},
          {68,715,213,12},{76,712,166,9},{84,721,119,8},{94,738,50,7},{108,764,-40,7}};
        static constexpr Key c5[]={{47,758,327,3},{54,770,278,7},{64,768,220,10},
          {72,781,176,11},{80,796,120,15},{88,801,67,14},{104,806,-36,18}};
        // Last breath appears through the bloom, then splits into two turbulent jets.
        static constexpr Key d1[]={{151,659,309,4},{160,672,223,10},{168,678,169,18},
          {176,677,105,25},{184,678,42,30},{192,678,-23,36},{198,675,-70,38}};
        static constexpr Key d2[]={{164,661,305,6},{172,650,243,13},{180,641,184,17},
          {188,640,123,20},{196,653,52,23}};
        static constexpr Key d3[]={{168,721,278,5},{176,713,222,17},{184,718,168,21},
          {191,715,101,23},{197,722,54,24}};
        trail(a1,117,46,2.06f,45,31,.1f,.88f);
        trail(a2,147,45,2.02f,42,29,.1f,.83f);
        trail(b1,2,11,1.86f,43,18,.11f,.94f);
        trail(c1,3,8,3.25f,32,23,.04f,.92f);
        trail(c2,4,14,3.3f,36,19,.13f,.89f);
        trail(c3,5,28,3.46f,36,25,.23f,1.f);
        trail(c4,6,10,3.9f,32,28,.60f,.78f);
        trail(c5,7,32,3.56f,36,36,.78f,.79f);
        trail(d1,8,65,3.65f,45,37,.91f,.94f);
        trail(d2,9,57,2.91f,37,33,.83f,.82f);
        static constexpr Key d4[]={{177,668,300,3},{183,660,256,10},{191,664,202,12},{203,671,117,18}};
        trail(d4,11,78,2.81f,35,42,.64f,.82f);
        trail(d3,10,52,2.92f,37,36,.84f,.82f);
        breathe(-13,5,5,-18.f,4.8f,.69f);
        breathe(10,38,15,5.f,4.5f,.58f);
        breathe(30,55,16,18.f,4.6f,.50f);
        breathe(53,69,7,44.f,4.2f,.42f);
        breathe(147,170,11,-33.f,5.8f,.52f);
        breathe(168,192,32,23.f,5.8f,.60f);
        breathe(177,192,39,-6.f,6.85f,.78f);
        std::sort(drops.begin(),drops.end(),[](const Drop&a,const Drop&b){return a.z<b.z;});
    }
};

struct Color {
    float r,g,b;
    Color operator*(float s) const {return {r*s,g*s,b*s};}
    Color operator+(Color c) const {return {r+c.r,g+c.g,b+c.b};}
};
inline Color lerp(Color a,Color b,float t){return a*(1.f-t)+b*t;}
inline Color tex(const unsigned char* p){return {float(p[0]),float(p[1]),float(p[2])};}
inline void put(unsigned char* p,Color c) {
    p[0]=(unsigned char)std::clamp(c.r+.5f,0.f,255.f);
    p[1]=(unsigned char)std::clamp(c.g+.5f,0.f,255.f);
    p[2]=(unsigned char)std::clamp(c.b+.5f,0.f,255.f);
}
struct Water {
    unsigned char* pixels;
    int W,H,left,top,right,bottom;
    float scale,t;
    std::vector<unsigned char> glass;
    Water(unsigned char* rgb,int w,int h,float time):pixels(rgb),W(w),H(h),scale(w/1280.f),t(time) {
        // A small untouched portion of the finished CG scene for the refracted rays.
        left=int(485*scale);top=0;right=std::min(W,int(930*scale)+1);bottom=std::min(H,int(454*scale)+1);
        glass.resize((right-left)*(bottom-top)*3);
        for(int y=top;y<bottom;++y) {
            auto p=pixels+(y*W+left)*3;
            std::copy(p,p+(right-left)*3,glass.data()+(y-top)*(right-left)*3);
        }
    }
    Color background(float x,float y) const {
        int i=std::clamp((int)x,left,right-1),j=std::clamp((int)y,top,bottom-1);
        return tex(glass.data()+((j-top)*(right-left)+i-left)*3);
    }
    // Integrated subpixel disks, with an overhead glint and a shaded underside.
    void speck(float x,float y,float r,float a,float spark,float light) {
        float radius=std::sqrt(.23f+.83f*r*r);
        float size=radius*1.8f;
        float amp=a*std::min(1.f,r*r/(radius*radius)*1.48f);
        float gain=mix(.39f,.99f,spark);
        Color hi={294.f+114.f*spark,311.f+107.f*spark,321.f+110.f*spark};
        Color lo={16.f,34.f,51.f};
        const int y0=std::max(0,int(y-size)),y1=std::min(H-1,int(y+size)),
            x0=std::max(0,int(x-size)),x1=std::min(W-1,int(x+size));
        for(int j=y0;j<=y1;++j) {
            float dy=(j+.5f-y)/radius;
            for(int i=x0;i<=x1;++i) {
                float dx=(i+.5f-x)/radius;
                float w=std::max(0.f,1.f-.4f*(dx*dx+dy*dy));
                if(w<=0)continue;
                unsigned char* p=pixels+3*(j*W+i);
                float shade=ramp(-.39f,.4f,dy+.48f*dx+1.18f*light-.78f*spark);
                Color c=lerp(hi,lo,shade);
                put(p,lerp(tex(p),c,amp*gain*w*w));
            }
        }
    }
    void drawDrop(const Drop& drop) {
        const float x=drop.x*scale,y=drop.y*scale,r=drop.r*scale,a=drop.opacity;
        const float phase=drop.phase+t*.43f;
        const float w=drop.wave;
        const float spark=.50f+.50f*std::sin(phase+2.f*std::sin(phase*.49f));
        const float sun=ramp(240,85,drop.y+(.8f*std::max(t-125.f,0.f)))*ramp(0,15,t);
        if(r<1.3f) {
            speck(x,y,r,a,spark,sun);return;
        }
        float mass=ramp(1.3f,9.f,r);
        float tilt=.19f*std::sin(phase*.69f)+.11f*std::sin(phase*.38f)-.07f;
        float ry=r*mix(.82f,.54f+.085f*std::sin(phase)+.13f*w,mass);
        float turbulence=(.032f+.092f*w)*mass;
        int x0=std::max(0,int(x-1.34f*r-1)),x1=std::min(W-1,int(x+1.34f*r+1));
        int y0=std::max(0,int(y-1.47f*ry-.35f*r-1)),y1=std::min(H-1,int(y+1.47f*ry+.35f*r+1));
        float p1=phase*.79f,p2=phase*.48f,p3=phase*.95f,p4=.47f*phase;
        float pitch=.92f+.22f*std::cos(drop.phase);
        float ca=std::cos(drop.phase),sa=std::sin(drop.phase);
        // Pixel footprint for moderate depth of field and shutter integration.
        float blur=.35f+.25f*std::abs(drop.z)+.30f*w;
        int samples=r>3.f?2:1;
        float step=1.f/samples;
        for(int j=y0;j<=y1;++j)for(int i=x0;i<=x1;++i) {
            unsigned char *pix=pixels+3*(j*W+i);
            Color out={0,0,0};
            float weight=0;
            for(int sj=0;sj<samples;++sj) for(int si=0;si<samples;++si) {
                float du=(i+(si+.5f)*step-x)/r, dv=(j+(sj+.5f)*step-y)/ry-tilt*du;
                // A traveling deformation of an oblate spheroid. Derivatives
                // transform its normals along with the displaced silhouette.
                float a1=pitch*(4.1f*dv+1.7f*du)+p1;
                float a2=pitch*(4.2f*du-2.2f*dv)+p2;
                float a3=9.6f*du+7.2f*dv+p3;
                float a4=18.1f*du-8.2f*dv+p4;
                float a5=27.f*du+23.f*dv+p1;
                float q1=std::sin(a1),q2=std::sin(a2),q3=std::sin(a3),q4=std::sin(a4),q5=std::sin(a5);
                float u=du+turbulence*(q1+.33f*q3+.20f*q4);
                float v=dv+turbulence*(1.25f*q2+.42f*q3-.21f*q4+.12f*q5)-.19f*du*du*mass;
                float d2=u*u+v*v;
                float cover=sat(.5f+(1-d2)*std::sqrt(r*ry)*.32f/blur);
                if(cover<=0.f)continue;
                float k1=pitch*turbulence*std::cos(a1),k2=pitch*turbulence*std::cos(a2),
                    k3=turbulence*std::cos(a3),k4=turbulence*std::cos(a4),k5=turbulence*std::cos(a5);
                float nx=u*(1+1.7f*k1+3.168f*k3+3.62f*k4)+v*(5.25f*k2+4.03f*k3-3.80f*k4+3.24f*k5-.38f*du*mass);
                float ny=u*(4.1f*k1+2.38f*k3-1.64f*k4)+v*(1-2.75f*k2+3.02f*k3+1.72f*k4+2.76f*k5);
                // Small capillary ripples beyond the silhouette-scale motion.
                float ss=ca*du+sa*dv,tt=ca*dv-sa*du;
                float rippleA=std::sin(34*ss+25*tt+p3+q3);
                float rippleB=std::sin(61*tt-17*ss-p1+rippleA);
                float rippleC=std::sin(73*ss+42*tt+p2+q4-rippleB);
                float strength=mass*(.052f+.152f*w)*(.5f+.85f*d2);
                nx+=strength*(rippleA+.7f*rippleB-.6f*rippleC);
                ny+=strength*(rippleB+.4f*rippleA+.9f*rippleC);
                nx-=ny*tilt;ny*=r/ry;
                float nz=std::sqrt(std::max(0.f,1.f-d2));
                float inv=1.f/std::sqrt(nx*nx+ny*ny+nz*nz+.0001f);
                nx*=inv;ny*=inv;nz*=inv;
                // External water to gas. Above the critical angle, the ray
                // reflects the dark depths, or the bright sky in Snell's window.
                constexpr float eta=1.3333f;
                float discr=1-eta*eta*(1-nz*nz);
                float cosAir=std::sqrt(std::max(0.f,discr));
                float fresnel=.5f*(sq((eta*nz-cosAir)/(eta*nz+cosAir+.0001f))+
                                     sq((nz-eta*cosAir)/(nz+eta*cosAir+.0001f)));
                fresnel=std::max(fresnel,ramp(.10f,-.03f,discr));
                float bend=(eta*nz-cosAir)*6.5f;
                Color through=background(x+r*(du+nx*bend),y+ry*(dv+ny*bend));
                float light=-2.f*nz*(ny+.21f*nx)+.08f*std::sin(phase*.69f);
                Color sky=lerp({13,26,37},{105,135,148},ramp(-.63f,.4f,light));
                sky=lerp(sky,{276,288,293},ramp(.33f,.64f,light));
                Color c=lerp(through*.88f,sky,fresnel);
                float silvery=ramp(-.30f,.86f,.78f*rippleA+.48f*rippleB+.47f*rippleC);
                float transmission=.048f+.085f*w+.17f*silvery;
                c=lerp(c,through*1.08f,transmission);
                // Narrow reflected caustic and broad softbox of sunlight.
                float glint=ramp(.53f,.90f,light);
                float crown=ramp(.03f,-.37f,ny+.16f*nx)*ramp(.14f,.59f,nz);
                float edge=ramp(.87f,.96f,d2);
                float band=ramp(.90f,.997f,d2)*(.40f+.3f*std::sin(p1+u*6.f+v*2.f));
                c=lerp(c,{258,266,268},crown*(1-.24f*silvery));
                c=c+Color{55,59,58}*(glint*.79f);
                c=c+Color{21,22,23}*((.55f-silvery)*(rippleC+rippleB));
                c=lerp(c,through*(.86f+.43f*silvery),sat(w*.13f+silvery*.09f));
                // Preserve split highlights when a large bubble is silhouetted
                // against the sun, even after lens scatter.
                float luma=.25f*c.r+.55f*c.g+.20f*c.b;
                float contrast=.11f+.45f*w;
                c=c+Color{1,1,1}*(contrast*(luma-167.f));
                c=lerp(c,{37,61,75},edge*.55f);
                c=lerp(c,{226,240,247},band);
                out=out+c*cover;
                weight+=cover;
            }
            if(weight>.001f)put(pix,lerp(tex(pix),out*(1.f/weight),a*weight*step*step));
        }
    }
};
} // namespace detail

inline void draw(unsigned char* rgb,int W,int H,double frame) {
    if(!rgb||W<8||H<8||frame<0||frame>192)return;
    if(frame>143&&frame<151)return;
    detail::Stream plume{float(frame)};
    plume.make();
    if(plume.drops.empty())return;
    detail::Water surface(rgb,W,H,float(frame));
    for(const auto& d:plume.drops)surface.drawDrop(d);
}
} // namespace bubbles
#endif
