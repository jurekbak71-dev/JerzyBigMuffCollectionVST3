#include "mpc_plugin.h"
#include "../../Source/MuffAudioEngine.h"
class MuffMpc final: public mpc::Plugin {
 MuffAudioEngine engine;
 bool ready=false;
 double meterRate=44100, meterClock=0;
 std::array<double,4> energy{};
 std::array<float,4> peak{};
 unsigned meterSamples=0;
 void publishMeters(){
  for(int i=0;i<4;++i){
   const float rms=meterSamples?float(std::sqrt(energy[i]/meterSamples)):0.f;
   for(int k=0;k<2;++k){const int index=5+2*i+k;const float x=k?rms:peak[i];const float db=20.f*std::log10(std::max(1e-6f,x));const float q=std::round(std::clamp((db+60.f)/66.f,0.f,1.f)*60.f)/60.f;if(std::abs(getNormalised(index)-q)>0.001f){setNormalised(index,q);notifyHostParameterChanged(index);}}
  }
  energy.fill(0);peak.fill(0);meterSamples=0;
 }
 void measure(int channel,float sample){if(!std::isfinite(sample))return;peak[channel]=std::max(peak[channel],std::abs(sample));energy[channel]+=double(sample)*sample;}

 static mpc::PluginInfo makeInfo(){mpc::PluginInfo i;i.name="Jerzy Muff Collection";i.vendor="Jerzy";i.uniqueId=MPC_FOURCC('J','m','u','f');i.version=200;i.isInstrument=false;i.numInputs=2;i.numOutputs=2;i.tailSamples=88200;return i;}
 MuffAudioEngine::Controls controls() const {return {getNormalised(0),getNormalised(1),getNormalised(2),getInt(3),getBool(4)};}
public:
 MuffMpc():mpc::Plugin(makeInfo()){
  addParam(mpc::floatParam("volume","Volume",0,100,50,"%"));
  addParam(mpc::floatParam("tone","Tone",0,100,50,"%"));
  addParam(mpc::floatParam("sustain","Sustain",0,100,50,"%"));
  std::vector<std::string> names={"Legacy Triangle","Legacy Ram's Head","Legacy Op-Amp","Legacy Civil War","Legacy Green Russian","Legacy NYC"};
  for(auto& r:muff::circuit::revisions)names.emplace_back(r.name);
  addParam(mpc::choiceParam("model","Circuit",names,19));
  addParam(mpc::boolParam("bypass","Bypass",false));
  for(const char* name:{"In L Peak","In L RMS","In R Peak","In R RMS","Out L Peak","Out L RMS","Out R Peak","Out R RMS"}){auto p=mpc::floatParam(name,name,0,1,0,"",3);p.automatable=false;p.telemetry=true;addParam(p);}

 }
 void prepare(double rate,int block) override {meterRate=rate;engine.prepare(rate,std::max(512,block),controls());ready=engine.circuitsReady();setLatency(engine.latencySamples());}
 void reset() override {engine.reset();meterClock=0;energy.fill(0);peak.fill(0);meterSamples=0;}
 void process(mpc::ProcessContext& ctx) override {
  if(ctx.numOutputs<2||!ctx.outputs[0]||!ctx.outputs[1])return;
  const auto p=controls();
  for(int offset=0;offset<ctx.numFrames;){
   const int n=std::min(512,ctx.numFrames-offset);
   float* ptrs[2]={scratch[0].data(),scratch[1].data()};
   for(int c=0;c<2;++c){const float* in=ctx.inputs&&c<ctx.numInputs?ctx.inputs[c]:nullptr;if(in)std::copy_n(in+offset,n,ptrs[c]);else std::fill_n(ptrs[c],n,0.f);}
   for(int i=0;i<n;++i)for(int ch=0;ch<2;++ch)measure(ch,ptrs[ch][i]);
   juce::AudioBuffer<float> buffer(ptrs,2,n);
   if(ready)engine.process(buffer,p);else buffer.clear();
   for(int i=0;i<n;++i)for(int ch=0;ch<2;++ch)measure(ch+2,ptrs[ch][i]);
   meterSamples+=n;meterClock+=n;if(meterClock>=meterRate/15.0){meterClock=std::fmod(meterClock,meterRate/15.0);publishMeters();}
   for(int c=0;c<2;++c)std::copy_n(ptrs[c],n,ctx.outputs[c]+offset);
   offset+=n;
  }
 }
private:
 std::array<std::array<float,512>,2> scratch{};
};
MPC_PLUGIN_ENTRY(MuffMpc)
