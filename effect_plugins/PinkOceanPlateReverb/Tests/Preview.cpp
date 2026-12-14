#include "../Source/Processor.h"
#include <iostream>

using namespace juce;
using namespace ocean;
int main(int argc,char** argv)
try
{
    ScopedJuceInitialiser_GUI init;
    if(argc!=2) return 1;
    auto root=File::getCurrentWorkingDirectory().getChildFile(argv[1]);
    root.createDirectory();
    Processor p;
    p.setRateAndBufferSizeDetails(48000,256);
    p.prepareToPlay(48000,256);
    p.set(lockMix,1);
    p.set(mix,100);
    p.loadPreset(5);
    if(p.value(mix)!=100) throw std::runtime_error("Mix lock");
    p.set(lockMix,0);
    p.loadPreset(0);
    p.set(mix,100);
    AudioBuffer<float> audio(2,256);
    MidiBuffer midi;
    double held=0,final=0;
    for(int block=0;block<2400;++block)
    {
        audio.clear();
        if(block==0) audio.setSample(0,0,1);
        if(block==54) p.set(ocean::freeze,1);
        if(block==1800) p.set(ocean::freeze,0);
        p.processBlock(audio,midi);
        auto power=std::pow(audio.getRMSLevel(0,0,256),2);
        if(block>=200 && block<400) held+=power;
        if(block>=1550 && block<1750) final+=power;
    }
    std::cout<<"Freeze energy ratio "<<final/held<<std::endl;
    if(!(held>0 && final/held>.65 && final/held<1.5 && audio.getMagnitude(0,256)<.0001))
        throw std::runtime_error("Freeze/release");
    auto verifySound=[&]
    {
        p.reset();
        double energy=0;
        for(int block=0;block<190;++block)
        {
            audio.clear();
            if(block==0) audio.setSample(0,0,.5f);
            p.processBlock(audio,midi);
            if(block>32)
                energy+=std::pow(audio.getRMSLevel(0,0,256),2)+std::pow(audio.getRMSLevel(1,0,256),2);
        }
        if(!(energy>1.e-9 && energy<1)) throw std::runtime_error("Invalid impulse response");
    };
    for(int i=0;i<programs.size();++i)
    {
        p.loadPreset(i);
        verifySound();
    }
    p.loadPreset(5);
    p.set(mix,100);
    for(int i=0;i<types.size();++i)
        for(int j=0;j<shifts.size();++j)
        {
            p.set(plate,float(i));
            p.set(shiftMode,float(j));
            verifySound();
        }
    std::cout<<"12 presets and all 42 plate / shimmer combinations passed"<<std::endl;
    p.loadPreset(0);
    p.reset();
    audio.clear();
    p.processBlock(audio,midi);
    auto editor=std::unique_ptr<AudioProcessorEditor>(p.createEditor());
    for(int page=0;page<3;++page)
    {
        if(page==1) p.loadPreset(5);
        if(page==2) p.loadPreset(11);
        if(page!=0)
        {
            auto* button=dynamic_cast<Button*>(editor->findChildWithID(page==1 ? "tone" : "pitch"));
            if(!button) return 2;
            button->onClick();
        }
        Timer::callPendingTimersSynchronously();
        auto image=editor->createComponentSnapshot(editor->getLocalBounds());
        FileOutputStream stream(root.getChildFile(page==0 ? "Pink Ocean.png" : page==1 ? "Tone.png" : "Shimmer.png"));
        stream.setPosition(0); stream.truncate();
        if(!PNGImageFormat().writeImageToStream(image,stream)) return 3;
    }
    return 0;
}
catch(const std::exception& e)
{
    std::cerr<<e.what()<<std::endl;
    return 1;
}
