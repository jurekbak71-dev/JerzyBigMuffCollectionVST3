#include "../Source/MuffAudioEngine.h"
#include <lv2/core/lv2.h>
#include <dlfcn.h>
#include <iostream>
#include <chrono>
#include <stdexcept>

void require(bool value,const char* message){if(!value)throw std::runtime_error(message);}
MuffAudioEngine::Controls settings(const std::array<float,6>& p){int m=int(std::round(p[3]));return {p[0],p[1],p[2],m<14?m+6:m-14,p[4]<.5f};}
int main(int argc,char** argv){
 try{
  require(argc>=2,"Supply plugin shared library path");
  auto* library=dlopen(argv[1],RTLD_NOW|RTLD_LOCAL);if(!library){std::cerr<<dlerror()<<'\n';return 1;}
  auto descriptor=reinterpret_cast<const LV2_Descriptor*(*)(uint32_t)>(dlsym(library,"lv2_descriptor"));
  require(descriptor&&descriptor(0)&&descriptor(1)&&!descriptor(2),"Descriptor enumeration");
  const bool smoke=argc>2&&std::string(argv[2])=="--smoke";
  int cases=0;
  for(int channels:{1,2})for(double rate:smoke?std::vector<double>{48000}:std::vector<double>{44100,48000,96000})for(int model=0;model<20;++model){
   if(smoke&&model!=0&&model!=13&&model!=14)continue;
   auto* d=descriptor(uint32_t(channels-1));require(!d->instantiate(d,0,"",nullptr),"Invalid rate rejected");
   auto handle=d->instantiate(d,rate,"",nullptr);require(handle,"Instantiation");
   struct Cleanup{const LV2_Descriptor* d;LV2_Handle h;~Cleanup(){d->cleanup(h);}} cleanup{d,handle};
   std::array<float,6> parameters{{.31f,.26f,.73f,float(model),1.f,0.f}};
   for(int p=0;p<6;++p)d->connect_port(handle,uint32_t(2*channels+p),&parameters[size_t(p)]);
   d->activate(handle);
   auto reference=std::make_unique<MuffAudioEngine>();reference->prepare(rate,256,settings(parameters));
   require(reference->circuitsReady(),"Reference circuit DC preparation");
   require(parameters[5]==reference->latencySamples(),"Latency port");
   size_t position=0;
   for(int pass=0;pass<2;++pass){
    if(pass){d->deactivate(handle);d->activate(handle);reference->prepare(rate,256,settings(parameters));}
    int block=0;
    for(int n:{0,1,63,256,511,17}){
     if(block==2){parameters[1]=.82f;parameters[2]=.19f;}
     if(block==3)parameters[3]=float((model+1)%20);
     if(block==4)parameters[4]=0.f;
     juce::AudioBuffer<float> expected(channels,n);
     std::array<std::vector<float>,2> input,output;
     for(int c=0;c<channels;++c){input[size_t(c)].resize(size_t(n));output[size_t(c)].resize(size_t(n));for(int i=0;i<n;++i){float x=.12f*std::sin(float(position+size_t(i))*(c==0?.057f:.091f));if(block==2&&i==3)x=std::numeric_limits<float>::quiet_NaN();input[size_t(c)][size_t(i)]=x;expected.setSample(c,i,x);}
      d->connect_port(handle,uint32_t(c),input[size_t(c)].data());d->connect_port(handle,uint32_t(channels+c),(block%2?input[size_t(c)]:output[size_t(c)]).data());}
     reference->process(expected,settings(parameters));d->run(handle,uint32_t(n));
     for(int c=0;c<channels;++c)for(int i=0;i<n;++i){float actual=(block%2?input[size_t(c)]:output[size_t(c)])[size_t(i)];require(std::isfinite(actual),"Finite audio");require(std::abs(actual-expected.getSample(c,i))<1e-6f,"LV2/reference parity including controls, in-place and model/bypass crossfades");}
     position+=size_t(n);++block;
    }
   }
   require(reference->solverFailures()==0,"No solver failures");d->deactivate(handle);++cases;
  }
  // Missing audio/control connections are tolerated safely; no GUI/URID features required.
  auto* d=descriptor(0);auto h=d->instantiate(d,48000,"",nullptr);require(h,"Default instance");d->activate(h);d->run(h,257);d->deactivate(h);d->cleanup(h);
  dlclose(library);
  std::cout<<"PASS "<<cases<<" rate/channel/model cases: LV2 ABI, controls, latency, reference audio, model/bypass changes, in-place, NaN input, arbitrary/zero blocks, reactivation, missing connections\n";
  return 0;
 }catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}
}
