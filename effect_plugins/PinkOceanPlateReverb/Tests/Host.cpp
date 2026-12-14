#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include <iostream>
#include <set>

using namespace juce;
static void check (bool ok, const String& msg)
{
    if (!ok) throw std::runtime_error (msg.toStdString());
}

static AudioBuffer<float> keys()
{
    constexpr int sr = 48000;
    const int chords[][5] {{50,57,61,64,66},{47,54,57,62,66},{43,50,57,59,66},{45,52,55,59,64}};
    AudioBuffer<float> audio (2, sr*16);
    audio.clear();
    for (int j = 0; j < 4; ++j)
        for (int k = 0; k < 5; ++k)
        {
            double hz = MidiMessage::getMidiNoteInHertz (chords[j][k]);
            int start = j * sr * 2 + k * 4200;
            for (int i = start; i < audio.getNumSamples(); ++i)
            {
                double t = double (i-start) / sr, phase = MathConstants<double>::twoPi * hz * t;
                double env = (1.-std::exp (-t*180)) * std::exp (-1.38*t-std::max (0.,t-1.75)*7);
                auto sample = float (.147 * env * (std::sin (phase + 1.3*std::exp(-5*t)*std::sin(phase*2.002))
                    + .26*std::sin (phase*2.001) + .08*std::sin (phase*3.01)));
                for (int ch = 0; ch < 2; ++ch) audio.addSample (ch,i,sample);
            }
        }
    audio.applyGainRamp (audio.getNumSamples()-9600,9600,1.f,0.f);
    return audio;
}

static void save (File f, const AudioBuffer<float>& audio)
{
    std::unique_ptr<OutputStream> stream = f.createOutputStream();
    check (stream && stream->setPosition (0), "File creation failed");
    static_cast<FileOutputStream*> (stream.get())->truncate();
    auto writer = WavAudioFormat().createWriterFor (stream, AudioFormatWriterOptions()
                            .withSampleRate (48000).withNumChannels (2).withBitsPerSample (24));
    check (writer && writer->writeFromAudioSampleBuffer (audio,0,audio.getNumSamples()), "WAV failed");
}

int main (int argc, char** argv)
try
{
    ScopedJuceInitialiser_GUI gui;
    check (argc == 3, "Pass bundle and output directory");
    File out = File::getCurrentWorkingDirectory().getChildFile (argv[2]);
    check (out.createDirectory().wasOk(), "Output dir");
    VST3PluginFormat format;
    OwnedArray<PluginDescription> found;
    format.findAllTypesForFile (found, File::getCurrentWorkingDirectory().getChildFile (argv[1]).getFullPathName());
    check (found.size() == 1, "Scan failed");
    auto& desc = *found[0];
    std::cout << desc.name << " / " << desc.manufacturerName << " / " << desc.version << std::endl;
    check (desc.manufacturerName == "Melancholy Dolphin" && desc.name == "Pink Ocean Plate Reverb", "Identity");
    String error;
    auto plugin = format.createInstanceFromDescription (desc,48000,512,error);
    check (plugin != nullptr, error);
    auto& p = *plugin;
    auto param = [&] (String name) -> AudioProcessorParameter*
    {
        for (auto* q : p.getParameters()) if (q->getName (128) == name) return q;
        throw std::runtime_error ("Missing " + name.toStdString());
    };
    auto set = [&] (String name, float value) { param(name)->setValueNotifyingHost (value); };
    auto render = [&] (AudioBuffer<float>& data, int block, int sr)
    {
        p.setPlayConfigDetails (data.getNumChannels(),data.getNumChannels(),sr,block);
        p.prepareToPlay (sr,block);
        MidiBuffer midi;
        for (int i = 0; i < data.getNumSamples(); i += block)
        {
            AudioBuffer<float> part (data.getArrayOfWritePointers(),data.getNumChannels(),i,
                                     jmin (block,data.getNumSamples()-i));
            p.processBlock (part,midi);
        }
        for (int c = 0; c < data.getNumChannels(); ++c)
            for (int i = 0; i < data.getNumSamples(); ++i)
                if (!std::isfinite (data.getSample(c,i)) || std::abs (data.getSample(c,i)) >= 4.f)
                {
                    std::cerr << "sample " << i << " value " << data.getSample(c,i) << " ch " << c << " sr " << sr << std::endl;
                    for (auto* q : p.getParameters()) std::cerr << q->getName(64) << " " << q->getCurrentValueAsText() << "  ";
                    throw std::runtime_error ("Invalid sample");
                }
        p.releaseResources();
    };

    auto number = [&] (String name, String value) { set (name,param(name)->getValueForText(value)); };
    const auto original = keys();
    save (out.getChildFile ("01 Dry.wav"),original);
    auto wet = original;
    render (wet,257,48000);
    save (out.getChildFile ("02 Pink Ocean.wav"),wet);
    check (wet.getRMSLevel (0,400000,30000) > .00001f, "Missing tail");
    set ("Plate",1);
    set ("Shimmer",.68f);
    set ("Shimmer Mode",2.f/6);
    set ("Bloom",.52f);
    set ("Mix",.45f);
    number ("Decay","5.8");
    wet = original;
    render (wet,512,48000);
    save (out.getChildFile ("03 Halo.wav"),wet);
    MemoryBlock state;
    p.getStateInformation (state);
    set ("Mix",.9f);
    render (wet,127,48000);
    p.setStateInformation (state.getData(),int(state.getSize()));
    check (std::abs (param("Mix")->getValue()-.45f)<.002f, "State");
    for (int sr : {44100,48000,96000,192000})
    {
        AudioBuffer<float> a (2,sr/2);
        auto impulse = [&] (int block)
        {
            a.clear();
            a.setSample (0,0,.8f);
            render (a,block,sr);
        };
        set ("Mix",0);
        impulse (64);
        check (a.getSample(0,0)==.8f && a.getMagnitude(0,1,sr/2-1)==0, "Dry path");
        set ("Mix",1);
        set ("Shimmer",0);
        std::set<int> signatures;
        for (int mode=0; mode<6; ++mode)
        {
            set ("Plate",mode/5.f);
            impulse (mode==0 ? 1 : 131);
            check (a.getMagnitude(0,0,sr/50)==0, "Pre-delay");
            check (a.getMagnitude(1,0,sr/2)>.0001f, "Stereo");
            signatures.insert (int(a.getRMSLevel(0,0,sr/2)*1.e9f));
        }
        check (signatures.size()==6, "Plate modes");
        std::cout << sr << " Hz dry, stereo and six plate modes passed" << std::endl;
    }
    set ("Shimmer",1);
    set ("Bloom",0);
    set ("Modulation",0);
    set ("Plate",.4f);
    number ("Pitch A","3");
    number ("Pitch B","10");
    std::set<int> shifts;
    for (int mode=0; mode<7; ++mode)
    {
        set ("Shimmer Mode",mode/6.f);
        AudioBuffer<float> a (2,96000);
        for (int i=0;i<96000;++i)
            for(int c=0;c<2;++c)
                a.setSample(c,i,i<48000 ? .12f*std::sin(juce::MathConstants<float>::twoPi*250*i/48000.f) : 0.f);
        render(a,113,48000);
        shifts.insert (int(a.getRMSLevel(0,35000,31000)*1.e8f));
        if (mode==0)
        {
            auto bin=[&](double hz)
            {
                double re=0,im=0;
                for(int i=24000;i<48000;++i)
                {
                    double t=MathConstants<double>::twoPi*hz*i/48000.;
                    re+=std::cos(t)*a.getSample(0,i);
                    im+=std::sin(t)*a.getSample(0,i);
                }
                return std::hypot(re,im);
            };
            double octave=bin(500);
            std::cout<<"Sunrise 500 / 250 Hz amplitude ratio "<<octave/bin(250)<<std::endl;
            check(octave>10 && octave>5*std::max(bin(485),bin(515)),"Octave shift");
        }
    }
    check(shifts.size()==7,"Shimmer modes");
    // Worst case for a pitched feedback loop: no frequency change or modulation.
    number("Pitch A","0");
    number("Pitch B","0");
    number("Decay","2.4");
    set("Shimmer Feedback",1);
    AudioBuffer<float> pulse(2,48000*8);
    pulse.clear();
    pulse.setSample(0,0,1);
    render(pulse,512,48000);
    std::cout<<"Unison residual "<<pulse.getMagnitude(7*48000,48000)<<std::endl;
    check(pulse.getMagnitude(7*48000,48000)<.00001f,"Self oscillation");
    number("Decay","5.8");
    set("Pitch A",1);
    set("Pitch B",0);
    set("Bypass FX",1);
    wet=original;
    render(wet,512,48000);
    for (int c=0;c<2;++c)
        check(std::memcmp(wet.getReadPointer(c),original.getReadPointer(c),sizeof(float)*wet.getNumSamples())==0,"Bypass");
    set("Bypass FX",0);
    AudioBuffer<float> mono(1,48000);
    mono.clear();
    mono.setSample(0,0,1);
    render(mono,32,44100);
    check (p.getTotalNumInputChannels()==1 && mono.getMagnitude(0,48000)>.001f,"Mono");
    p.setPlayConfigDetails (2,2,48000,257);
    p.prepareToPlay(48000,257);
    MidiBuffer midi;
    AudioBuffer<float> block(2,257);
    double peak=0;
    for(int n=0;n<5500;++n)
    {
        if(n%11==0)
        {
            set("Plate",float(n%6)/5);
            set("Shimmer Mode",float(n%7)/6);
            set("Size",float(n%17)/16);
            set("Pre-Delay",float(n%23)/22);
            set("Freeze",float(n%53<10));
            for (String key : {"Decay","Shimmer Feedback","Width","Modulation","Saturation","Grain Size"})
                set (key,1);
        }
        for (int c=0;c<2;++c)
            for(int i=0;i<257;++i) block.setSample(c,i,.2f*std::sin((n*257+i)*.031f));
        p.processBlock(block,midi);
        for (int c=0;c<2;++c)
            for(int i=0;i<257;++i)
            {
                const float s=block.getSample(c,i);
                check(std::isfinite(s),"Nonfinite");
                peak=std::max(peak,std::abs(double(s)));
            }
    }
    std::cout<<"Automation peak "<<peak<<std::endl;
    check(peak<4.,"Stress");
    p.setStateInformation(state.getData(),int(state.getSize()));
    {
        std::unique_ptr<AudioProcessorEditor> editor(p.createEditorIfNeeded());
        check(editor && editor->getWidth()>400,"Editor");
        std::cout<<"Editor "<<editor->getWidth()<<" x "<<editor->getHeight()<<std::endl;
    }
    p.releaseResources();
    std::cout<<"All checks passed"<<std::endl;
    return 0;
}
catch(const std::exception& e)
{
    std::cerr<<"FAILED: "<<e.what()<<std::endl;
    return 1;
}
