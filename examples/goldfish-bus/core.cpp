#include "core.h"
#include <CoreFoundation/CoreFoundation.h>
#include <CoreGraphics/CoreGraphics.h>
#include <ImageIO/ImageIO.h>
#include <cstring>
static CFURLRef localURL(const std::string& path){
    return CFURLCreateFromFileSystemRepresentation(nullptr,(const UInt8*)path.data(),path.size(),false);
}
Image loadPNG(const std::string& path){
    auto url=localURL(path);
    auto png=CGImageSourceCreateWithURL(url,nullptr); CFRelease(url);
    if(!png)throw std::runtime_error("File not found: "+path);
    auto img=CGImageSourceCreateImageAtIndex(png,0,nullptr); CFRelease(png);
    if(!img)throw std::runtime_error("Cannot read: "+path);
    int w=int(CGImageGetWidth(img)),h=int(CGImageGetHeight(img));
    struct Size {const char* name;int w,h;};
    static constexpr Size plates[]={
        {"cels/coast_roofs.png",1264,316},
        {"cels/coast_sea.png",832,353},
        {"cels/coast_town.png",464,317},
        {"cels/coast_window.png",792,353},
        {"cels/face_blink.png",303,776},
        {"cels/face_lips.png",88,1428},
        {"cels/face_skin.png",88,68},
        {"cels/fish_body.png",520,365},
        {"cels/fish_fin.png",520,365},
        {"cels/fish_lips.png",45,50},
        {"cels/fish_sky.png",520,365},
        {"cels/original.png",1672,941},
        {"cels/strap.png",176,336},
        {"cels/strap_window.png",176,336},
    };
    for(auto plate:plates) if(path==plate.name&&(w!=plate.w||h!=plate.h)){
        CGImageRelease(img);
        throw std::runtime_error("Unexpected cel dimensions: "+path);
    }
    Image result(w,h);
    // Keep straight RGBA values intact (including RGB in partially transparent pixels).
    int bpp=int(CGImageGetBitsPerPixel(img)),bpc=int(CGImageGetBitsPerComponent(img));
    auto alpha=CGImageGetAlphaInfo(img);
    auto type=CGColorSpaceGetModel(CGImageGetColorSpace(img));
    bool isGray=type==kCGColorSpaceModelMonochrome;
    bool hasAlpha=alpha==kCGImageAlphaLast;
    int n=(isGray?1:3)+int(hasAlpha);
    if((isGray||type==kCGColorSpaceModelRGB)&&bpc==8&&bpp==n*8&&(alpha==kCGImageAlphaNone||hasAlpha)){
        auto buf=CGDataProviderCopyData(CGImageGetDataProvider(img));
        auto raw=CFDataGetBytePtr(buf);
        for(int y=0;y<h;y++){
            auto p=raw+y*CGImageGetBytesPerRow(img);
            for(int x=0;x<w;++x,p+=n){
                result(x,y)={float(p[0]),float(p[isGray?0:1]),float(p[isGray?0:2]),hasAlpha?p[n-1]/255.f:1.f};
            }
        }
        CFRelease(buf);
    }else{
        std::vector<unsigned char> bytes(w*h*4);
        auto cs=CGColorSpaceCreateDeviceRGB();
        auto ctx=CGBitmapContextCreate(bytes.data(),w,h,8,w*4,cs,kCGImageAlphaPremultipliedLast|kCGBitmapByteOrder32Big);
        CGContextDrawImage(ctx,CGRectMake(0,0,w,h),img);
        for(int i=0;i<w*h;++i){
            auto p=bytes.data()+i*4;
            float scale=p[3]?255.f/p[3]:0;
            result.data[i]={p[0]*scale,p[1]*scale,p[2]*scale,p[3]/255.f};
        }
        CGContextRelease(ctx); CGColorSpaceRelease(cs);
    }
    CGImageRelease(img);
    return result;
}
void savePNG(const Image& image,const std::string& path){
    auto url=localURL(path);
    auto dst=CGImageDestinationCreateWithURL(url,CFSTR("public.png"),1,nullptr);CFRelease(url);
    if(!dst)throw std::runtime_error("Cannot save: "+path);
    std::vector<unsigned char> bytes(image.w*image.h*4);
    auto b=[](float v){return (unsigned char)std::clamp(int(v+.5f),0,255);};
    for(size_t i=0;i<image.data.size();i++){
        const auto& p=image.data[i];
        bytes[i*4]=b(p.r);bytes[i*4+1]=b(p.g);bytes[i*4+2]=b(p.b);bytes[i*4+3]=b(p.a*255);
    }
    auto provider=CGDataProviderCreateWithData(nullptr,bytes.data(),bytes.size(),nullptr);
    auto cs=CGColorSpaceCreateDeviceRGB();
    auto img=CGImageCreate(image.w,image.h,8,32,image.w*4,cs,kCGImageAlphaLast|kCGBitmapByteOrder32Big,provider,nullptr,false,kCGRenderingIntentDefault);
    CGImageDestinationAddImage(dst,img,nullptr);
    if(!CGImageDestinationFinalize(dst))throw std::runtime_error("PNG write failed: "+path);
    CFRelease(dst);CGImageRelease(img); CGColorSpaceRelease(cs); CGDataProviderRelease(provider);
}
