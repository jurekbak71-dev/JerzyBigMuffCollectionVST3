#pragma once
#include "MuffAudioEngine.h"

class MuffProcessor : public juce::AudioProcessor {
    static constexpr size_t circuitCount=muff::circuit::revisions.size();
    MuffAudioEngine engine;
    std::atomic<float> *volumeParam,*toneParam,*sustainParam,*modelParam,*bypassParam,*circuitParam;
    MuffAudioEngine::Controls controls() const {
        return {volumeParam->load(),toneParam->load(),sustainParam->load(),selectedModel(),bypassParam->load()>.5f};
    }
public:
    juce::AudioProcessorValueTreeState state;
    static juce::AudioProcessorValueTreeState::ParameterLayout layout() {
        juce::AudioProcessorValueTreeState::ParameterLayout p;
        p.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"volume",1},"Volume",0.f,1.f,.5f));
        p.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"tone",1},"Tone",0.f,1.f,.5f));
        p.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"sustain",1},"Sustain",0.f,1.f,.5f));
        // Keep the old parameter IDs and six-choice range for existing automation.
        p.add(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID{"model",1},"Legacy voice",juce::StringArray{"Triangle","Ram's Head","Op-Amp","Civil War","Green Russian","NYC"},0));
        p.add(std::make_unique<juce::AudioParameterBool>(juce::ParameterID{"bypass",1},"Bypass",false));
        juce::StringArray names{"Legacy 0.1.0"};
        for(const auto& r:muff::circuit::revisions)names.add(r.name);
        p.add(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID{"circuit",1},"Circuit revision",names,int(circuitCount)));
        return p;
    }
    MuffProcessor():AudioProcessor(BusesProperties().withInput("Input",juce::AudioChannelSet::stereo(),true).withOutput("Output",juce::AudioChannelSet::stereo(),true)),state(*this,nullptr,"MuffState",layout()) {
        volumeParam=state.getRawParameterValue("volume");toneParam=state.getRawParameterValue("tone");sustainParam=state.getRawParameterValue("sustain");
        modelParam=state.getRawParameterValue("model");bypassParam=state.getRawParameterValue("bypass");circuitParam=state.getRawParameterValue("circuit");
    }
    int selectedModel() const {
        int c=juce::jlimit(0,int(circuitCount),int(circuitParam->load()));
        return c==0?juce::jlimit(0,5,int(modelParam->load())):5+c;
    }
    void selectModelFromEditor(int index) {
        auto set=[&](const char* id,float raw){auto* p=state.getParameter(id);p->beginChangeGesture();p->setValueNotifyingHost(p->convertTo0to1(raw));p->endChangeGesture();};
        if(index<6){set("model",float(index));set("circuit",0);}
        else set("circuit",float(index-5));
    }
    bool circuitsReady() const{return engine.circuitsReady();}
    uint64_t solverFailures() const {return engine.solverFailures();}
    const juce::String getName() const override{return "Jerzy Muff Collection";}
    bool acceptsMidi() const override{return false;}
    bool producesMidi() const override{return false;}
    bool isMidiEffect() const override{return false;}
    double getTailLengthSeconds() const override{return 2.;}
    int getNumPrograms() override{return 1;}
    int getCurrentProgram() override{return 0;}
    void setCurrentProgram(int) override{}
    const juce::String getProgramName(int) override{return "Default";}
    void changeProgramName(int,const juce::String&) override{}
    bool isBusesLayoutSupported(const BusesLayout& l) const override {
        auto c=l.getMainOutputChannelSet();return (c==juce::AudioChannelSet::mono()||c==juce::AudioChannelSet::stereo())&&c==l.getMainInputChannelSet();
    }
    void prepareToPlay(double rate,int size) override {
        engine.prepare(rate,size,controls());setLatencySamples(engine.latencySamples());
    }
    void releaseResources() override {engine.reset();}
    void processBlock(juce::AudioBuffer<float>& buffer,juce::MidiBuffer&) override {
        engine.process(buffer,controls());
    }
    juce::AudioProcessorParameter* getBypassParameter() const override{return state.getParameter("bypass");}
    bool hasEditor() const override{return true;}
    juce::AudioProcessorEditor* createEditor() override;
    void getStateInformation(juce::MemoryBlock& b) override{auto xml=state.copyState().createXml();copyXmlToBinary(*xml,b);}
    void setStateInformation(const void* d,int n) override {
        auto xml=getXmlFromBinary(d,n);if(!xml||!xml->hasTagName("MuffState"))return;
        auto tree=juce::ValueTree::fromXml(*xml);
        bool hasCircuit=false;for(auto child:tree)if(child.getProperty("id").toString()=="circuit")hasCircuit=true;
        if(!hasCircuit){juce::ValueTree legacyMode("PARAM");legacyMode.setProperty("id","circuit",nullptr);legacyMode.setProperty("value",0.f,nullptr);tree.addChild(legacyMode,-1,nullptr);}
        state.replaceState(tree);
    }
};
