#include "Processor.h"

namespace ocean
{
using namespace juce;
static AudioProcessorValueTreeState::ParameterLayout parameters()
{
    AudioProcessorValueTreeState::ParameterLayout layout;
    for (int k=0;k<count;++k)
    {
        const auto& s=specs[k];
        ParameterID id{s.name,1};
        if(k==plate || k==shiftMode)
            layout.add(std::make_unique<AudioParameterChoice>(id,s.name,k==plate ? types : shifts,0));
        else if(k>=freeze && k<=bypass)
            layout.add(std::make_unique<AudioParameterBool>(id,s.name,false));
        else
        {
            NormalisableRange<float> r(s.min,s.max,s.step);
            if(s.centre!=0) r.setSkewForCentre(s.centre);
            layout.add(std::make_unique<AudioParameterFloat>(id,s.name,r,s.initial,
                AudioParameterFloatAttributes().withLabel(s.unit)));
        }
    }
    return layout;
}

Processor::Processor() : AudioProcessor(BusesProperties()
    .withInput("Input",AudioChannelSet::stereo(),true)
    .withOutput("Output",AudioChannelSet::stereo(),true)),
    state(*this,nullptr,"PinkOcean",parameters())
{
    for(int k=0;k<count;++k) params[k]=state.getRawParameterValue(specs[k].name);
}

void Processor::set(int k,float v)
{
    auto* p=state.getParameter(specs[k].name);
    p->beginChangeGesture();
    p->setValueNotifyingHost(p->convertTo0to1(v));
    p->endChangeGesture();
}

void Processor::loadPreset(int index)
{
    if(!isPositiveAndBelow(index,programs.size())) return;
    Values v;
    for(int k=0;k<count;++k) v[k]=specs[k].initial;
    switch(index)
    {
        case 1: v[plate]=1; v[decay]=.88f; v[sizeKnob]=21; v[pre]=7; v[early]=58; v[drive]=33; break;
        case 2: v[plate]=2; v[decay]=2.85f; v[bright]=78; v[width]=127; v[pre]=38; break;
        case 3: v[plate]=3; v[pre]=63; v[duck]=29; v[lowCut]=185; v[diffusion]=96; v[decay]=3.1f; break;
        case 4: v[plate]=4; v[decay]=6.3f; v[bright]=28; v[bloom]=60; v[bassTime]=1.2f; v[mix]=36; break;
        case 5: v[plate]=5; v[shiftMode]=2; v[shimmer]=68; v[bloom]=52; v[decay]=5.8f; v[mix]=45; break;
        case 6: v[plate]=3; v[shimmer]=41; v[decay]=4.1f; v[bright]=66; v[mix]=33; break;
        case 7: v[plate]=5; v[shiftMode]=1; v[decay]=8; v[shimmer]=60; v[mix]=44; v[width]=138; break;
        case 8: v[plate]=3; v[shiftMode]=3; v[decay]=6; v[shimmer]=50; v[bloom]=82; v[mix]=42; break;
        case 9: v[plate]=4; v[shiftMode]=4; v[decay]=4; v[shimmer]=64; v[balance]=26; v[shiftLo]=70; break;
        case 10: v[plate]=2; v[shiftMode]=5; v[decay]=5; v[shimmer]=37; v[feedback]=21; v[bright]=82; break;
        case 11: v[plate]=5; v[shiftMode]=6; v[pitchA]=-5; v[pitchB]=12; v[detune]=8; v[modulation]=46;
                 v[decay]=7.8f; v[shimmer]=53; v[bloom]=68; v[mix]=40; break;
        default: break;
    }
    const bool locked=value(lockMix)>.5f;
    for(int k=0;k<lockMix;++k)
        if(!(locked && k==mix) && v[k]!=value(k)) set(k,v[k]);
    preset.store(index);
}

bool Processor::isBusesLayoutSupported(const BusesLayout& b) const
{
    auto out=b.getMainOutputChannelSet();
    return (out==AudioChannelSet::stereo() || out==AudioChannelSet::mono())
        && b.getMainInputChannelSet()==out;
}

void Processor::prepareToPlay(double sr,int) {engine.prepare(sr);}
void Processor::reset() {engine.reset();}

void Processor::processBlock(AudioBuffer<float>& audio,MidiBuffer&)
{
    ScopedNoDenormals guard;
    Values v;
    for(int k=0;k<count;++k) v[k]=value(k);
    auto* l=audio.getWritePointer(0);
    auto* r=audio.getNumChannels()>1 ? audio.getWritePointer(1) : nullptr;
    float in=0,out=0;
    for(int i=0;i<audio.getNumSamples();++i)
    {
        Pair x{l[i],r ? r[i] : l[i]};
        in=std::max({in,std::abs(x[0]),std::abs(x[1])});
        auto y=engine.process(x,v);
        if(r) {l[i]=y[0]; r[i]=y[1];} else l[i]=.5f*(y[0]+y[1]);
        out=std::max({out,std::abs(l[i]),r ? std::abs(r[i]) : 0.f});
    }
    float fall=std::exp(-audio.getNumSamples()/float(.18*getSampleRate()));
    meters[0]=std::max(in,meters[0].load()*fall);
    meters[1]=std::max(out,meters[1].load()*fall);
}

void Processor::getStateInformation(MemoryBlock& data)
{
    auto tree=state.copyState();
    tree.setProperty("preset",preset.load(),nullptr);
    copyXmlToBinary(*tree.createXml(),data);
}
void Processor::setStateInformation(const void* data,int bytes)
{
    if(auto xml=getXmlFromBinary(data,bytes); xml && xml->hasTagName("PinkOcean"))
    {
        preset=jlimit(0,programs.size()-1,xml->getIntAttribute("preset"));
        state.replaceState(ValueTree::fromXml(*xml));
    }
}
}
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() {return new ocean::Processor();}
