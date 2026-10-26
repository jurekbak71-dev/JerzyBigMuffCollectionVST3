#include "../Source/MuffAudioEngine.h"
#include <lv2/core/lv2.h>
#include <new>

namespace {
constexpr const char* monoUri="https://jurekbak71-dev.github.io/plugins/jerzy-muff/mono";
constexpr const char* stereoUri="https://jurekbak71-dev.github.io/plugins/jerzy-muff/stereo";
constexpr int blockSize=256;
struct Instance {
    MuffAudioEngine engine;
    double rate;
    int channels;
    std::array<float*,10> ports{};
    std::array<std::array<float,blockSize>,2> samples{};
    bool ready=false;
    Instance(double sampleRate,int channelCount):rate(sampleRate),channels(channelCount){}
    float control(int index,float fallback,float maximum=1.f) const {
        auto* p=ports[size_t(channels*2+index)];
        return p&&std::isfinite(*p)?std::clamp(*p,0.f,maximum):fallback;
    }
    MuffAudioEngine::Controls controls() const {
        const int choice=int(std::round(control(3,13.f,19.f)));
        // Classic enumeration: 0..13 schematic modes, 14..19 legacy voices.
        return {control(0,.5f),control(1,.5f),control(2,.5f),
                choice<14?choice+6:choice-14,control(4,1.f)<.5f};
    }
    void reportLatency() const {
        if(auto* p=ports[size_t(channels*2+5)])*p=float(engine.latencySamples());
    }
};
LV2_Handle instantiate(const LV2_Descriptor* descriptor,double rate,const char*,const LV2_Feature* const*) {
    if(!std::isfinite(rate)||rate<8000||rate>384000)return nullptr;
    try{return new Instance(rate,std::strcmp(descriptor->URI,monoUri)==0?1:2);}
    catch(...){return nullptr;}
}
void connect(LV2_Handle handle,uint32_t port,void* data) {
    auto& self=*static_cast<Instance*>(handle);
    if(port<uint32_t(self.channels*2+6))self.ports[port]=static_cast<float*>(data);
}
void activate(LV2_Handle handle) {
    auto& self=*static_cast<Instance*>(handle);
    try{self.engine.prepare(self.rate,blockSize,self.controls());self.ready=self.engine.circuitsReady();}
    catch(...){self.ready=false;}
    self.reportLatency();
}
void run(LV2_Handle handle,uint32_t count) {
    auto& self=*static_cast<Instance*>(handle);
    auto controls=self.controls();
    // Fixed scratch buffers support arbitrary host blocks and in-place audio.
    for(uint32_t offset=0;offset<count;){
        const int n=int(std::min(uint32_t(blockSize),count-offset));
        float* pointers[2]={self.samples[0].data(),self.samples[1].data()};
        for(int c=0;c<self.channels;++c){
            const auto* input=self.ports[size_t(c)];
            if(input)std::copy_n(input+offset,n,pointers[c]);
            else std::fill_n(pointers[c],n,0.f);
        }
        juce::AudioBuffer<float> buffer(pointers,self.channels,n);
        if(self.ready)self.engine.process(buffer,controls);else buffer.clear();
        for(int c=0;c<self.channels;++c)
            if(auto* output=self.ports[size_t(self.channels+c)])std::copy_n(pointers[c],n,output+offset);
        offset+=uint32_t(n);
    }
    self.reportLatency();
}
void deactivate(LV2_Handle handle){auto& self=*static_cast<Instance*>(handle);self.engine.reset();self.ready=false;}
void cleanup(LV2_Handle handle){delete static_cast<Instance*>(handle);}
const void* extension(const char*){return nullptr;}
const LV2_Descriptor descriptors[]={
    {monoUri,instantiate,connect,activate,run,deactivate,cleanup,extension},
    {stereoUri,instantiate,connect,activate,run,deactivate,cleanup,extension}
};
}
extern "C" LV2_SYMBOL_EXPORT const LV2_Descriptor* lv2_descriptor(uint32_t index) {
    return index<2?&descriptors[index]:nullptr;
}
