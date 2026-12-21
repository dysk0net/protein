#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <algorithm>
#include <cmath>
#include <limits>
namespace {
constexpr double pi = 3.14159265358979323846;
constexpr double tau = 2.0 * pi;
double polyBlep(double t, double dt) noexcept {
    if (t < dt) { t /= dt; return t+t-t*t-1.0; }
    if (t > 1.0-dt) { t = (t-1.0)/dt; return t*t+t+t+1.0; }
    return 0.0;
}
float oscillator(double phase, double delta, float shape) noexcept {
    const float sine = float(std::sin(tau*phase));
    const float saw = float(2.0*phase-1.0-polyBlep(phase,delta));
    // Continuously morph sine into band-limited saw.
    return sine + juce::jlimit(0.0f,1.0f,shape)*(saw-sine);
}
}
juce::AudioProcessorValueTreeState::ParameterLayout ProteinProcessor::createParameters() {
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> p;
    auto add=[&](const char* id,const char* name,float lo,float hi,float def) {
        p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{id,1},name,juce::NormalisableRange<float>(lo,hi),def));
    };
    // Preserve previous IDs for existing DAW projects.
    add("cutoff","Cutoff",60,16000,6000); add("res","Resonance",0,0.95f,0.2f);
    add("wave1","Wave 1",0,1,0.35f); add("wave2","Wave 2",0,1,0.7f);
    add("mix","Oscillator Mix",0,1,0.5f);
    add("attack","Attack",0.002f,4,0.012f); add("release","Release",0.01f,6,0.35f);
    add("gain","Gain",0,0.8f,0.24f);
    add("decay","Decay",0.005f,5.0f,0.3f);
    add("sustain","Sustain",0,1,0.75f);
    add("layer1","Layer 1 Level",0,1,0.85f);
    add("layer2","Layer 2 Level",0,1,0.35f);
    add("layer3","Layer 3 Level",0,1,0.20f);
    add("layer4","Layer 4 Level",0,1,0.15f);
    add("detune","Layer Detune",0,25,5.0f);
    return {p.begin(),p.end()};
}
ProteinProcessor::ProteinProcessor()
: AudioProcessor(BusesProperties().withOutput("Output",juce::AudioChannelSet::stereo(),true)),
  parameters(*this,nullptr,"PARAMETERS",createParameters()) {}
void ProteinProcessor::prepareToPlay(double sr,int) {
    sampleRateHz=std::max(8000.0,sr);
    for(auto& voice:voices) voice={};
    voiceAges.fill(0);
    age=0;
}
void ProteinProcessor::processBlock(juce::AudioBuffer<float>& buffer,juce::MidiBuffer& midi) {
    juce::ScopedNoDenormals noDenormals;
    buffer.clear();
    if(buffer.getNumChannels()==0) return;
    auto value=[&](const char* id) {return parameters.getRawParameterValue(id)->load();};
    const float cutoff=value("cutoff"),res=value("res"),w1=value("wave1"),w2=value("wave2"),
                mix=value("mix"),attack=value("attack"),decay=value("decay"),
                sustain=value("sustain"),release=value("release"),gain=value("gain"),
                detune=value("detune");
    const std::array<float,4> levels {value("layer1"),value("layer2"),value("layer3"),value("layer4")};
    constexpr std::array<double,4> cents {0.0,-1.0,1.0,0.5};
    constexpr std::array<double,4> semis {0.0,0.0,12.0,-12.0};
    const double g=std::tan(pi*std::min(double(cutoff),0.45*sampleRateHz)/sampleRateHz);
    const double damping=2.0-1.8*double(res);
    const double a1=1.0/(1.0+g*(g+damping)), a2=g*a1, a3=g*a2;
    juce::MidiBuffer::Iterator iterator(midi);
    juce::MidiMessage message;
    int nextPosition=0;
    bool hasEvent=iterator.getNextEvent(message,nextPosition);
    for(int sample=0;sample<buffer.getNumSamples();++sample) {
        while(hasEvent && nextPosition<=sample) {
            if(message.isAllNotesOff()||message.isAllSoundOff()) {
                for(auto& v:voices) {
                    v.held=false;
                    if(message.isAllSoundOff()) {v={};continue;}
                    if(v.stage!=Stage::off) {
                        v.stage=Stage::release;
                        v.releaseStep=v.envelope/std::max(1.0,double(release)*sampleRateHz);
                    }
                }
            }
            if(message.isNoteOff()||(message.isNoteOn()&&message.getVelocity()==0)) {
                for(auto& v:voices) if(v.note==message.getNoteNumber()&&v.held) {
                    v.held=false;
                    v.stage=Stage::release;
                    v.releaseStep=v.envelope/std::max(1.0,double(release)*sampleRateHz);
                }
            }
            if(message.isNoteOn()&&message.getVelocity()>0) {
                int index=-1;
                for(int i=0;i<8;++i) if(voices[size_t(i)].stage==Stage::off){index=i;break;}
                if(index<0) {
                    // Prefer stealing a released voice rather than a held note.
                    uint64_t oldest=std::numeric_limits<uint64_t>::max();
                    for(int i=0;i<8;++i) if(!voices[size_t(i)].held&&voiceAges[size_t(i)]<oldest) {
                        oldest=voiceAges[size_t(i)];index=i;
                    }
                }
                if(index<0) index=int(std::min_element(voiceAges.begin(),voiceAges.end())-voiceAges.begin());
                auto& v=voices[size_t(index)];
                v={};
                v.note=message.getNoteNumber();
                v.velocity=message.getFloatVelocity();
                v.held=true;
                v.stage=Stage::attack;
                voiceAges[size_t(index)]=++age;
            }
            hasEvent=iterator.getNextEvent(message,nextPosition);
        }
        double left=0.0,right=0.0;
        for(auto& voice:voices) {
            if(voice.stage==Stage::off) continue;
            switch(voice.stage) {
                case Stage::attack:
                    voice.envelope+=1.0/std::max(1.0,double(attack)*sampleRateHz);
                    if(voice.envelope>=1.0){voice.envelope=1.0;voice.stage=Stage::decay;}
                    break;
                case Stage::decay:
                    voice.envelope-=(1.0-double(sustain))/std::max(1.0,double(decay)*sampleRateHz);
                    if(voice.envelope<=sustain){voice.envelope=sustain;voice.stage=Stage::sustain;}
                    break;
                case Stage::sustain: voice.envelope=sustain;break;
                case Stage::release:
                    voice.envelope-=voice.releaseStep;
                    if(voice.envelope<=0.0){voice={};continue;}
                    break;
                case Stage::off:break;
            }
            const double fundamental=juce::MidiMessage::getMidiNoteInHertz(voice.note);
            for(size_t i=0;i<4;++i) {
                if(levels[i]<=0.0001f) continue;
                auto& layer=voice.layers[i];
                const double ratio=std::exp2((semis[i]+cents[i]*double(detune)*0.01)/12.0);
                const double freq=fundamental*ratio;
                const double d1=std::min(0.49,freq/sampleRateHz);
                const double d2=std::min(0.49,freq*1.002/sampleRateHz);
                if(freq>=sampleRateHz*0.45) continue;
                layer.phase1+=d1;if(layer.phase1>=1.0)layer.phase1-=1.0;
                layer.phase2+=d2;if(layer.phase2>=1.0)layer.phase2-=1.0;
                const double waveA=oscillator(layer.phase1,d1,w1);
                const double waveB=oscillator(layer.phase2,d2,w2);
                const double input=waveA*(1.0-double(mix))+waveB*double(mix);
                // Stable trapezoidal state-variable low-pass filter.
                const double v3=input-layer.lp;
                const double v1=a1*layer.bp+a2*v3;
                const double v2=layer.lp+a2*layer.bp+a3*v3;
                layer.bp=2.0*v1-layer.bp;
                layer.lp=2.0*v2-layer.lp;
                const double amp=double(levels[i])*voice.envelope*double(voice.velocity)*0.18;
                const double pan= i==0?0.0:(i==1?-0.27:(i==2?0.27:-0.12));
                left += amp*v2*(1.0-pan);
                right+= amp*v2*(1.0+pan);
            }
        }
        const float l=std::tanh(float(left*double(gain)*2.0));
        const float r=std::tanh(float(right*double(gain)*2.0));
        buffer.setSample(0,sample,l);
        if(buffer.getNumChannels()>1)buffer.setSample(1,sample,r);
        for(int ch=2;ch<buffer.getNumChannels();++ch)buffer.setSample(ch,sample,0.5f*(l+r));
    }
}
void ProteinProcessor::getStateInformation(juce::MemoryBlock& dest) {
    auto xml=parameters.copyState().createXml();copyXmlToBinary(*xml,dest);
}
void ProteinProcessor::setStateInformation(const void* data,int size) {
    auto xml=getXmlFromBinary(data,size);
    if(xml&&xml->hasTagName(parameters.state.getType()))
        parameters.replaceState(juce::ValueTree::fromXml(*xml));
}
juce::AudioProcessorEditor* ProteinProcessor::createEditor(){return new ProteinEditor(*this);}
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter(){return new ProteinProcessor();}
