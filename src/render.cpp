// Risei / Hooks. C++17, no assets, no image input. stdout receives packed RGB.
#include <cstdio>
#include <cstdlib>
#include <string>
#include <chrono>
#include <vector>
#include "sky.hpp"
#include "world.hpp"
#include "bubbles.hpp"
#include "lens.hpp"
#include "diver.hpp"

int main(int argc,char **argv){
 const int first=argc>1?atoi(argv[1]):0, last=argc>2?atoi(argv[2]):191;
 const int samples=argc>3?atoi(argv[3]):5, W=argc>4?atoi(argv[4]):1280,H=W*9/16;
 const int stride=argc>5?atoi(argv[5]):1;
 if(first<0||last>191||first>last||samples<1||samples>8||W%64||W<320||W>2560||stride<1){
  fprintf(stderr,"Usage: render [first=0] [last=191] [samples=5] [width=1280, multiple of 64] [stride=1]\n");
  return 2;
 }
 size_t count=W*H*3;
 std::vector<unsigned char> sample(count);
 std::vector<float> matte(W*H);
 std::vector<uint32_t> sum(count);
 auto start=std::chrono::steady_clock::now();
 sky::Dome clouds(W<1000?.70f:1.08f);
 for(int frame=first;frame<=last;frame+=stride){
  std::fill(sum.begin(),sum.end(),0u);
  std::fill(matte.begin(),matte.end(),0.f);
  for(int sub=0;sub<samples;sub++){
   // A centred, slightly narrow shutter keeps the bubbles readable at 24 Hz.
   double instant=std::clamp(frame+((sub+.5)/samples-.5)*.41,0.,191.);
   clouds.draw(sample.data(),W,H,instant);
   world::draw(sample.data(),W,H,instant);
   lens::particles(sample.data(),W,H,instant);
   diver::draw(sample.data(),W,H,instant,matte.data(),1.f/samples);
   bubbles::draw(sample.data(),W,H,instant);
   if(samples>1)for(size_t i=0;i<count;i++)sum[i]+=sample[i]*sample[i];
  }
  if(samples>1)for(size_t i=0;i<count;i++)sample[i]=sky::u8(std::sqrt(float(sum[i])/samples));
  double hx=705,hy=250,r=33;
  diver::helmet(frame,hx,hy,r);
  lens::finish(sample.data(),W,H,frame,hx,hy,r,matte.data());
  if(fwrite(sample.data(),1,count,stdout)!=count)return 1;
  if(frame==first||frame%12==11||frame==last){
   double s=std::chrono::duration<double>(std::chrono::steady_clock::now()-start).count();
   fprintf(stderr,"frame %d   %.1fs\n",frame,s);
  }
 }
 return fflush(stdout)==0?0:1;
}
