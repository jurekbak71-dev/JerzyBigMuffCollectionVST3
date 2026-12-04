#include "mpc_plugin.h"
#include "../../Source/MuffAudioEngine.h"
class MuffMpc final: public mpc::Plugin {
 MuffAudioEngine engine;
 bool ready=false;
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
 }
 void prepare(double rate,int block) override {engine.prepare(rate,std::max(512,block),controls());ready=engine.circuitsReady();setLatency(engine.latencySamples());}
 void reset() override {engine.reset();}
 void process(mpc::ProcessContext& ctx) override {
  if(ctx.numOutputs<2||!ctx.outputs[0]||!ctx.outputs[1])return;
  const auto p=controls();
  for(int offset=0;offset<ctx.numFrames;){
   const int n=std::min(512,ctx.numFrames-offset);
   float* ptrs[2]={scratch[0].data(),scratch[1].data()};
   for(int c=0;c<2;++c){const float* in=ctx.inputs&&c<ctx.numInputs?ctx.inputs[c]:nullptr;if(in)std::copy_n(in+offset,n,ptrs[c]);else std::fill_n(ptrs[c],n,0.f);}
   juce::AudioBuffer<float> buffer(ptrs,2,n);
   if(ready)engine.process(buffer,p);else buffer.clear();
   for(int c=0;c<2;++c)std::copy_n(ptrs[c],n,ctx.outputs[c]+offset);
   offset+=n;
  }
 }
private:
 std::array<std::array<float,512>,2> scratch{};
};
MPC_PLUGIN_ENTRY(MuffMpc)
