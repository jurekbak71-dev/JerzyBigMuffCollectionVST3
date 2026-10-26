#pragma once
#include <juce_dsp/juce_dsp.h>
#include "MuffDSP.h"
#include "Circuit/AnalogCircuit.h"

// Shared, GUI-free signal path for the VST3 and classic-port LV2 adapters.
// Allocate/initialise only in prepare(); process() accepts arbitrary block sizes.
class MuffAudioEngine {
    static constexpr size_t legacyCount=6;
    static constexpr size_t circuitCount=muff::circuit::revisions.size();
    static constexpr size_t totalModels=legacyCount+circuitCount;
    std::array<muff::Engine,legacyCount> legacy;
    std::array<std::array<muff::circuit::AnalogCircuit,2>,circuitCount> circuits;
    std::array<juce::SmoothedValue<float>,totalModels> modelWeights;
    std::unique_ptr<juce::dsp::Oversampling<float>> oversampling;
    juce::SmoothedValue<float> volumeSmooth,toneSmooth,sustainSmooth,wet;
    std::vector<float> volumes,tones,sustains,mixes,inputScratch,outputScratch;
    std::array<std::vector<float>,totalModels> weights;
    size_t factor=4;
    bool ready=false, channelsAligned=true;
    int latency=0;
public:
    struct Controls {float volume=.5f,tone=.5f,sustain=.5f;int model=19;bool bypass=false;};
    bool circuitsReady() const{return ready;}
    int latencySamples() const{return latency;}
    uint64_t solverFailures() const {uint64_t n=0;for(const auto& model:circuits)for(const auto& c:model)n+=c.statistics().failures;return n;}
    void prepare(double rate,int size,const Controls& controls) {
        // Keep the internal rate near 176.4/192 kHz at the usual host rates.
        const size_t stages=rate>=176400?0u:(rate>=88200?1u:2u);
        factor=size_t(1)<<stages;
        oversampling=std::make_unique<juce::dsp::Oversampling<float>>(2,stages,juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR,true,true);
        oversampling->initProcessing(static_cast<size_t>(std::max(1,size)));oversampling->reset();
        const double internalRate=rate*double(factor);
        ready=true;channelsAligned=true;
        for(auto& e:legacy)e.prepare(internalRate);
        for(size_t m=0;m<circuitCount;++m)for(auto& c:circuits[m])ready=c.prepare(internalRate,m,controls.sustain,controls.tone,controls.volume)&&ready;
        latency=int(oversampling->getLatencyInSamples());
        const size_t capacity=static_cast<size_t>(std::max(1,size))*factor;
        for(size_t m=0;m<totalModels;++m){modelWeights[m].reset(internalRate,.02);modelWeights[m].setCurrentAndTargetValue(int(m)==controls.model?1.f:0.f);weights[m].resize(capacity);}
        volumeSmooth.reset(internalRate,.02);toneSmooth.reset(internalRate,.02);sustainSmooth.reset(internalRate,.02);wet.reset(internalRate,.01);
        volumeSmooth.setCurrentAndTargetValue(controls.volume);toneSmooth.setCurrentAndTargetValue(controls.tone);sustainSmooth.setCurrentAndTargetValue(controls.sustain);wet.setCurrentAndTargetValue(controls.bypass?0.f:1.f);
        volumes.resize(capacity);tones.resize(capacity);sustains.resize(capacity);mixes.resize(capacity);inputScratch.resize(capacity);outputScratch.resize(capacity);
    }
    void reset(){if(oversampling)oversampling->reset();for(auto& e:legacy)e.reset();}
    void process(juce::AudioBuffer<float>& buffer,const Controls& controls) {
        juce::ScopedNoDenormals noDenormals;
        const int count=buffer.getNumSamples();if(count==0)return;
        if(volumes.empty()||!oversampling){buffer.clear();return;}
        for(int c=0;c<buffer.getNumChannels();++c)for(int i=0;i<count;++i)if(!std::isfinite(buffer.getSample(c,i)))buffer.setSample(c,i,0);
        bool mirror=channelsAligned&&buffer.getNumChannels()==2&&std::memcmp(buffer.getReadPointer(0),buffer.getReadPointer(1),size_t(count)*sizeof(float))==0;
        if(buffer.getNumChannels()==2&&!mirror)channelsAligned=false;
        juce::dsp::AudioBlock<float> full(buffer);
        volumeSmooth.setTargetValue(controls.volume);toneSmooth.setTargetValue(controls.tone);sustainSmooth.setTargetValue(controls.sustain);wet.setTargetValue(controls.bypass?0.f:1.f);
        const int selected=controls.model;
        std::array<size_t,totalModels> active{};size_t activeCount=0;
        for(size_t m=0;m<totalModels;++m){modelWeights[m].setTargetValue(int(m)==selected?1.f:0.f);if(modelWeights[m].isSmoothing()||modelWeights[m].getCurrentValue()!=0)active[activeCount++]=m;}
        for(size_t offset=0;offset<static_cast<size_t>(count);){
            size_t length=std::min(volumes.size()/factor,static_cast<size_t>(count)-offset);
            auto block=full.getSubBlock(offset,length);auto up=oversampling->processSamplesUp(block);size_t n=up.getNumSamples();
            for(size_t i=0;i<n;++i){volumes[i]=volumeSmooth.getNextValue();tones[i]=toneSmooth.getNextValue();sustains[i]=sustainSmooth.getNextValue();mixes[i]=wet.getNextValue();}
            for(size_t a=0;a<activeCount;++a){size_t m=active[a];for(size_t i=0;i<n;++i)weights[m][i]=modelWeights[m].getNextValue();}
            for(int channel=0;channel<(mirror?1:buffer.getNumChannels());++channel){
                auto* data=up.getChannelPointer(static_cast<size_t>(channel));std::copy(data,data+n,inputScratch.begin());std::fill(outputScratch.begin(),outputScratch.begin()+static_cast<ptrdiff_t>(n),0.f);
                for(size_t a=0;a<activeCount;++a){size_t m=active[a];
                    for(size_t i=0;i<n;++i){float y=m<legacyCount?legacy[m].process(inputScratch[i],channel,int(m),sustains[i],tones[i])*2*volumes[i]:circuits[m-legacyCount][static_cast<size_t>(channel)].process(inputScratch[i]*float(muff::circuit::voltsPerFullScale),sustains[i],tones[i],volumes[i])/float(muff::circuit::voltsPerFullScale);outputScratch[i]+=y*weights[m][i];}
                }
                for(size_t i=0;i<n;++i)data[i]=inputScratch[i]+(outputScratch[i]-inputScratch[i])*mixes[i];
            }
            if(mirror){
                std::copy(up.getChannelPointer(0),up.getChannelPointer(0)+n,up.getChannelPointer(1));
                for(size_t a=0;a<activeCount;++a){size_t m=active[a];if(m<legacyCount)legacy[m].mirrorChannel();else circuits[m-legacyCount][1]=circuits[m-legacyCount][0];}
            }
            oversampling->processSamplesDown(block);offset+=length;
        }
    }
};
