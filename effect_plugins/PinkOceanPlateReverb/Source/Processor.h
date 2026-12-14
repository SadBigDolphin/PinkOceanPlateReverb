#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "Plate.h"

namespace ocean
{
struct Spec
{
    const char *name;
    float initial, min=0, max=100, step=.1f, centre=0;
    const char *unit="%";
};
inline constexpr Spec specs[] {
    {"Plate",0},{"Shimmer Mode",0},
    {"Pre-Delay",25,0,500,.1f,60," ms"},{"Decay",2.4f,.1f,60,.01f,4," s"},
    {"Size",50},{"Diffusion",85},{"Brightness",55},{"Modulation",15},
    {"Width",100,0,200},{"Mix",25},{"Bloom",15},{"Shimmer",0},
    {"Low Cut",85,20,2000,1,250," Hz"},{"High Cut",16000,1000,20000,1,7000," Hz"},
    {"Bass Decay",.87f,.1f,2,.01f,1," x"},{"Treble Decay",.68f,.1f,2,.01f,1," x"},
    {"Bass Split",280,60,1000,1,300," Hz"},{"Treble Split",4200,1200,16000,1,4500," Hz"},
    {"Early",36},{"Saturation",0},{"Mod Rate",.32f,.02f,3,.01f,.5f," Hz"},
    {"Mod Depth",1.25f,0,2.5f,.01f,0," ms"},{"Wander",38},{"Ducking",0},
    {"Pitch A",12,-24,24,1,0," st"},{"Pitch B",7,-24,24,1,0," st"},
    {"Balance",50},{"Shimmer Feedback",38},{"Grain Size",80,20,250,1,85," ms"},
    {"Detune",0,-50,50,1,0," ct"},{"Shimmer Low Cut",180,20,2000,1,280," Hz"},
    {"Shimmer High Cut",9500,1000,20000,1,7000," Hz"},{"Spread",68},
    {"Freeze",0},{"Mix Lock",0},{"Bypass FX",0},
    {"Input",0,-24,12,.1f,0," dB"},{"Output",0,-24,12,.1f,0," dB"}
};
static_assert(std::size(specs)==count);
inline const juce::StringArray types {"Classic","Vintage","Modern","Silk","Dark","Dream"};
inline const juce::StringArray shifts {"Sunrise","Heaven","Halo","Mist","Moonlight","Stardust","Custom"};
inline const juce::StringArray programs {"Pink Ocean","Coral Room","Glass Tide","Silk Vocal","Deep Water",
                                         "Halo","First Light","Cloud Choir","Sea Mist","Midnight","Stardust","Pearl Drift"};
class Processor final : public juce::AudioProcessor
{
public:
    Processor();
    juce::AudioProcessorValueTreeState state;
    std::atomic<int> preset{0};
    std::atomic<float> meters[2]{};
    float value(int k) const {return params[k]->load();}
    void set(int k,float v);
    void loadPreset(int);
    void prepareToPlay(double,int) override;
    void reset() override;
    void releaseResources() override {}
    void processBlock(juce::AudioBuffer<float>&,juce::MidiBuffer&) override;
    bool isBusesLayoutSupported(const BusesLayout&) const override;
    const juce::String getName() const override {return JucePlugin_Name;}
    bool hasEditor() const override {return true;}
    juce::AudioProcessorEditor* createEditor() override;
    bool acceptsMidi() const override {return false;}
    bool producesMidi() const override {return false;}
    double getTailLengthSeconds() const override {return value(freeze)>.5f ? 3600. : 180.;}
    int getNumPrograms() override {return 1;}
    int getCurrentProgram() override {return 0;}
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override {return {};}
    void changeProgramName(int,const juce::String&) override {}
    void getStateInformation(juce::MemoryBlock&) override;
    void setStateInformation(const void*,int) override;
private:
    Plate engine;
    std::atomic<float>* params[count]{};
};
}
