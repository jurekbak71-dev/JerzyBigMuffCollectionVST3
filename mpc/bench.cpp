// SPDX-License-Identifier: GPL-3.0-only
// Hardware benchmark: exercise the actual MPC VST2 binary, no audio device.
#include "mpc_vst2_abi.h"
#include <dlfcn.h>
#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <thread>
#include <string>
#include <vector>
using Clock=std::chrono::steady_clock;
static VstIntPtr host(AEffect*,VstInt32 op,VstInt32,VstIntPtr,void*,float){
 if(op==audioMasterVersion)return 2400;
 if(op==audioMasterGetSampleRate)return 44100;
 if(op==audioMasterGetBlockSize)return 128;
 return 0;
}
int main(int argc,char**argv){
 if(argc<2){std::fprintf(stderr,"usage: muff-bench plugin.so [seconds] [model 0..19, default all] [--strict]\n");return 2;}
 const double seconds=argc>2?std::atof(argv[2]):2.;
 const int selected=argc>3?std::atoi(argv[3]):-1;
 const bool strict=argc>4&&std::string(argv[4])=="--strict";
 if(!std::isfinite(seconds)||seconds<.1||seconds>60||selected< -1||selected>19)return 2;
 void* lib=dlopen(argv[1],RTLD_NOW|RTLD_LOCAL);if(!lib){std::fprintf(stderr,"%s\n",dlerror());return 2;}
 auto create=reinterpret_cast<AEffect*(*)(audioMasterCallback)>(dlsym(lib,"VSTPluginMain"));if(!create)return 2;
 auto* e=create(host);if(!e||e->magic!=kEffectMagic||e->numInputs!=2||e->numOutputs!=2||e->numParams<13)return 2;
 auto dispatch=[&](int op,int i=0,VstIntPtr v=0,void* p=nullptr,float f=0){return e->dispatcher(e,op,i,v,p,f);};
 dispatch(effOpen);dispatch(effSetSampleRate,0,0,nullptr,44100);dispatch(effSetBlockSize,0,128);
 dispatch(effMainsChanged,0,1);dispatch(effStartProcess);
 constexpr int block=128;constexpr double budget=1e6*block/44100.;
 std::array<float,block> l{},r{},ol{},orr{};float* in[]={l.data(),r.data()};float* out[]={ol.data(),orr.data()};
 bool failed=false,over=false;uint64_t sample=0;
 auto fill=[&]{for(int i=0;i<block;++i,++sample){double t=sample/44100.;l[i]=float(.25*std::sin(6.283185307179586*110*t)+.07*std::sin(6.283185307179586*733*t));r[i]=float(.2*std::sin(6.283185307179586*147*t));}};
 std::puts("model,avg_us,p99_us,max_us,overruns,blocks,state_max_us,peak,latency_samples");
 for(int model=0;model<20;++model){
  if(selected>=0&&selected!=model)continue;
  e->setParameter(e,3,model/19.f);e->setParameter(e,4,0);
  for(int b=0;b<20;++b){fill();e->processReplacing(e,in,out,block);}
  const int count=int(seconds*44100/block);std::vector<double> times;times.reserve(count);
  double sum=0,stateMax=0;float peak=0;int misses=0;
  auto deadline=Clock::now();
  for(int b=0;b<count;++b){
   fill();auto start=Clock::now();e->processReplacing(e,in,out,block);
   const double us=std::chrono::duration<double,std::micro>(Clock::now()-start).count();
   times.push_back(us);sum+=us;if(us>budget)++misses;
   for(int i=0;i<block;++i){if(!std::isfinite(ol[i])||!std::isfinite(orr[i]))failed=true;peak=std::max({peak,std::abs(ol[i]),std::abs(orr[i])});}
   if(b%86==0){void* chunk=nullptr;auto t=Clock::now();auto n=dispatch(effGetChunk,0,0,&chunk);stateMax=std::max(stateMax,std::chrono::duration<double,std::micro>(Clock::now()-t).count());if(n<=0||!chunk)failed=true;}
   deadline+=std::chrono::duration_cast<Clock::duration>(std::chrono::duration<double,std::micro>(budget));std::this_thread::sleep_until(deadline);
   if(Clock::now()>deadline+std::chrono::milliseconds(20))deadline=Clock::now();
  }
  std::sort(times.begin(),times.end());over|=misses>0;
  std::printf("%d,%.2f,%.2f,%.2f,%d,%d,%.2f,%.6f,%d\n",model,sum/count,times[std::min(count-1,int(.99*count))],times.back(),misses,count,stateMax,peak,e->initialDelay);
 }
 dispatch(effStopProcess);dispatch(effMainsChanged,0,0);dispatch(effClose);dlclose(lib);
 return failed?1:(strict&&over?3:0);
}
