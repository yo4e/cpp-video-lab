// A seven-second multiplane cel shot. All compositing is done in source coordinates.
// Build on macOS with render.command. The encoder only receives packed RGB.
#include "core.h"
#include "face.h"
#include "strap.h"
#include "fish.h"
#include "coast.h"
#include <cstdlib>
#include <iostream>

constexpr int width=1672,height=941,rate=24,count=7*rate;
static Image expose(const Image& original,int f){
    if(f<0||f>=count) throw std::runtime_error("Frame outside 0..167");
    Image frame=original;
    if(f==0) return frame;
    const double t=double(f)/rate;
    drawFace(frame,original,t);
    drawStrap(frame,original,t);
    drawCoast(frame,original,t);
    drawFish(frame,original,t);
    return frame;
}
static void rgb(const Image& frame){
    static std::vector<unsigned char> data(width*height*3);
    auto channel=[](float v){return static_cast<unsigned char>(std::clamp(v+.5f,0.f,255.f));};
    auto p=data.data();
    for(const auto& c:frame.data){
        *p++=channel(c.r);*p++=channel(c.g);*p++=channel(c.b);
    }
    if(std::fwrite(data.data(),1,data.size(),stdout)!=data.size())throw std::runtime_error("Encoder disconnected");
}
int main(int argc,char** argv){
    try{
        if(argc<2)throw std::runtime_error("Use --rgb for the full stream or --frame 123 still.png");
        const Image src=loadPNG("cels/original.png");
        if(src.w!=width||src.h!=height)throw std::runtime_error("Expected the original 1672 x 941 PNG");
        const auto mode=std::string(argv[1]);
        if(mode=="--frame"&&argc==4)savePNG(expose(src,std::stoi(argv[2])),argv[3]);
        else if(mode=="--rgb"&&argc==2){
            for(int i=0;i<count;i++)rgb(expose(src,i));
            if(std::fflush(stdout)!=0)throw std::runtime_error("Write failed");
        }else throw std::runtime_error("Use --rgb or --frame frame-number output.png");
    }catch(const std::exception& e){
        std::cerr<<e.what()<<"\n";return 1;
    }
    return 0;
}
