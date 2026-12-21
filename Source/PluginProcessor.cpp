#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <cmath>
#include <algorithm>
namespace { constexpr double tau = 6.2831853071795864769; }
juce::AudioProcessorValueTreeState::ParameterLayout ProteinProcessor::createParameters() {
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> p;
    auto add=[&](const char* id,const char* name,float lo,float hi,float def){ p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{id,1},name,juce::NormalisableRange<float>(lo,hi),def)); };
    add("cutoff","Cutoff",60,16000,6000);add("res","Resonance",0,0.95f,0.2f);
    add("wave1","Wave 1",0,1,0.35f);add("wave2","Wave 2",0,1,0.7f);add("mix","Oscillator Mix",0,1,0.5f);
    add("attack","Attack",0.002f,4,0.012f);add("release","Release",0.01f,6,0.35f);
    add("gain","Gain",0,0.8f,0.24f);return {p.begin(),p.end()};
}
ProteinProcessor::ProteinProcessor():AudioProcessor(BusesProperties().withOutput("Output",juce::AudioChannelSet::stereo(),true)),parameters(*this,nullptr,"PARAMETERS",createParameters()){}
void ProteinProcessor::prepareToPlay(double sr,int) {sampleRateHz=sr;for(auto& v:voices)v={};}
void ProteinProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi) {
    buffer.clear();
    auto val=[&](const char* s){return parameters.getRawParameterValue(s)->load();};
    const float cutoff=val("cutoff"),res=val("res"),w1=val("wave1"),w2=val("wave2"),mix=val("mix"),attack=val("attack"),release=val("release"),gain=val("gain");
    auto smooth=1.0-std::exp(-tau*cutoff/sampleRateHz);
    auto f=[](double phase,float shape){auto saw=2.0*phase-1.0;auto sine=std::sin(tau*phase);return float((1.0-shape)*sine+shape*saw);};
    juce::MidiBuffer::Iterator it(midi);juce::MidiMessage msg;int eventSample=0;bool has=it.getNextEvent(msg,eventSample);
    for(int s=0;s<buffer.getNumSamples();++s){
        while(has && eventSample<=s){
            if(msg.isAllNotesOff()||msg.isAllSoundOff()){for(auto& v:voices)v.gate=false;}
            if(msg.isNoteOff()||(msg.isNoteOn()&&msg.getVelocity()==0))for(auto& v:voices)if(v.note==msg.getNoteNumber())v.gate=false;
            if(msg.isNoteOn()&&msg.getVelocity()>0){
                int chosen=-1;for(int i=0;i<8;++i)if(voices[size_t(i)].note<0){chosen=i;break;}
                if(chosen<0){chosen=int(std::min_element(voiceAges.begin(),voiceAges.end())-voiceAges.begin());}
                auto& v=voices[size_t(chosen)];v={};v.note=msg.getNoteNumber();v.velocity=msg.getFloatVelocity();v.gate=true;voiceAges[size_t(chosen)]=++age;
            }
            has=it.getNextEvent(msg,eventSample);
        }
        float x=0;
        for(auto& v:voices){if(v.note<0)continue;
            auto step=v.gate?1.0/(attack*sampleRateHz):1.0/(release*sampleRateHz);
            v.env=juce::jlimit(0.0,1.0,v.env+(v.gate?step:-step));
            if(!v.gate&&v.env<=0){v.note=-1;continue;}
            double hz=juce::MidiMessage::getMidiNoteInHertz(v.note);
            v.phase1=std::fmod(v.phase1+hz/sampleRateHz,1.0);
            v.phase2=std::fmod(v.phase2+hz*1.003/sampleRateHz,1.0);
            auto raw=(1.0f-mix)*f(v.phase1,w1)+mix*f(v.phase2,w2);
            v.lp+=float(smooth)*(raw-v.lp);
            x+=float(v.env)*v.velocity*((1.0f-res*0.5f)*v.lp+res*0.5f*(raw-v.lp));
        }
        x=std::tanh(x*gain);
        for(int c=0;c<buffer.getNumChannels();++c)buffer.setSample(c,s,x);
    }
}
void ProteinProcessor::getStateInformation(juce::MemoryBlock& dest){auto xml=parameters.copyState().createXml();copyXmlToBinary(*xml,dest);}
void ProteinProcessor::setStateInformation(const void* data,int size){auto xml=getXmlFromBinary(data,size);if(xml&&xml->hasTagName(parameters.state.getType()))parameters.replaceState(juce::ValueTree::fromXml(*xml));}
juce::AudioProcessorEditor* ProteinProcessor::createEditor(){return new ProteinEditor(*this);}
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter(){return new ProteinProcessor();}
