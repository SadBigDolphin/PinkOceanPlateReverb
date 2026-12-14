#include "Processor.h"
#include "Ocean.h"

namespace ocean
{
namespace
{
using Box=Rectangle<float>;
const Colour paper(0xfffff1ee), muted(0xffc3b9d2), rose(0xffff99b0), gold(0xffffc597),
    lilac(0xffc0acf9), panel(0xff1c192f), edge(0xff423951), base(0xff151326);

void captionText(Graphics& g,String s,Box box,float height,Colour ink,bool bold=false,
          int align=Justification::centred,float tracking=0)
{
    g.setFont(Font(FontOptions("Segoe UI",height,bold ? Font::bold : Font::plain)).withExtraKerningFactor(tracking));
    g.setColour(ink);
    g.drawText(s,box,align,false);
}
void arc(Graphics& g,float x,float y,float r,float from,float to,float weight,Colour ink)
{
    Path p;
    p.addCentredArc(x,y,r,r,0,from,to,true);
    g.setColour(ink);
    g.strokePath(p,PathStrokeType(weight,PathStrokeType::curved,PathStrokeType::rounded));
}
struct ButtonFace : TextButton
{
    bool lit=false, dropdown=false, flat=false, power=false;
    Colour ink=rose;
    void paintButton(Graphics& g,bool hot,bool down) override
    {
        auto b=getLocalBounds().toFloat().reduced(.65f);
        auto fg=lit ? ink : (hot ? paper : muted);
        if(!flat || hot || lit)
        {
            g.setColour(lit ? ink.withAlpha(down ? .28f : .14f) : hot ? edge : panel);
            g.fillRoundedRectangle(b,7);
            g.setColour(lit ? ink.withAlpha(.58f) : edge);
            g.drawRoundedRectangle(b,7,1);
        }
        if(power)
        {
            float x=b.getCentreX(),y=b.getCentreY();
            arc(g,x,y,7,.65f,5.63f,1.9f,fg);
            g.drawLine(x,y-9,x,y,2);
            return;
        }
        if(dropdown)
        {
            float x=b.getRight()-16,y=b.getCentreY();
            g.setColour(fg);
            g.drawLine(x-4,y-2,x,y+2,1.4f);
            g.drawLine(x,y+2,x+4,y-2,1.4f);
            b.removeFromRight(16);
        }
        captionText(g,getButtonText(),b,15.2f,fg,true);
    }
};

struct Control : Slider
{
    std::unique_ptr<AudioProcessorValueTreeState::SliderAttachment> attachment;
    int key=0;
    int interval=0;
    Colour ink=rose;
    void connect(Processor& p,int k)
    {
        key=k;
        const auto& s=specs[k];
        setName(s.name);
        setSliderStyle(k==bloom || k==shimmer ? LinearHorizontal : RotaryHorizontalVerticalDrag);
        setTextBoxStyle(NoTextBox,false,0,0);
        setMouseDragSensitivity(190);
        setTooltip(String(s.name)+"   /   Double-click to reset");
        attachment=std::make_unique<AudioProcessorValueTreeState::SliderAttachment>(p.state,s.name,*this);
        if(k==shimmer || k==mix || k==modulation || k==width || (k>=pitchA && k<=spread)) ink=lilac;
        if(k==bloom || k==pre || k==decay || k==bright) ink=gold;
    }
    void paint(Graphics& g) override
    {
        auto b=getLocalBounds().toFloat();
        float x=b.getCentreX(),y=b.getCentreY();
        float norm=float(valueToProportionOfLength(getValue()));
        auto s=specs[key];
        String value=String(getValue(),s.step<.1f ? 2 : s.step<1 && String(s.unit)!="%" ? 1 : 0)+s.unit;
        if(!isEnabled() && (key==pitchA || key==pitchB))
        {
            norm=float(valueToProportionOfLength(interval));
            value=String(interval)+" st";
        }
        if(key==bloom || key==shimmer)
        {
            captionText(g,getName().toUpperCase(),{0,0,b.getWidth(),23},15,paper,true,Justification::centredLeft,.12f);
            captionText(g,value,{0,0,b.getWidth(),23},16,ink,true,Justification::centredRight);
            float u=6+(b.getWidth()-12)*norm;
            g.setColour(Colour(0x60fff3f0)); g.fillRoundedRectangle(6,32,b.getWidth()-12,3,1.5f);
            g.setColour(ink); g.fillRoundedRectangle(6,32,u-6,3,1.5f);
            g.setColour(ink.withAlpha(.23f)); g.fillEllipse(u-9,24.5f,18,18);
            g.setColour(ink); g.fillEllipse(u-5.5f,28,11,11);
            return;
        }
        if(key==input || key==output)
        {
            captionText(g,key==input ? "IN" : "OUT",{0,0,34,b.getHeight()},14,muted,true);
            captionText(g,value,b.withTrimmedLeft(33),15,isMouseOver() ? gold : paper,true);
            return;
        }
        float r=getHeight()>130 ? 34.f : 26.f;
        float start=-2.43f, angle=start+4.86f*norm;
        float zero=s.min<0 ? 0.f : start;
        auto accent=isEnabled() ? ink : edge;
        auto caption=getName();
        if(key==feedback) caption="Feedback";
        if(key==shiftLo) caption="Low Cut";
        if(key==shiftHi) caption="High Cut";
        captionText(g,caption,{0,0,b.getWidth(),24},16,isEnabled()?paper:muted,true);
        arc(g,x,y,r+5,start,-start,3.3f,edge);
        if(std::abs(angle-zero)>.001f)
            arc(g,x,y,r+5,std::min(angle,zero),std::max(angle,zero),3.3f,accent);
        g.setColour(Colour(0x90090516));g.fillEllipse(x-r-1,y-r+2,r*2+2,r*2+3);
        g.setGradientFill(ColourGradient(Colour(0xff5f546f),x,y-r,Colour(0xff262138),x,y+r,false));
        g.fillEllipse(x-r,y-r,2*r,2*r);
        g.setColour(Colour(0x50c2a6c7));g.drawEllipse(x-r,y-r,2*r,2*r,1);
        g.setGradientFill(ColourGradient(Colour(0xff403951),x,y-r,Colour(0xff211e34),x,y+r,false));
        g.fillEllipse(x-r+3,y-r+3,2*r-6,2*r-6);
        g.setColour(accent);
        g.drawLine(x+(r-14)*std::sin(angle),y-(r-14)*std::cos(angle),
                   x+(r-4)*std::sin(angle),y-(r-4)*std::cos(angle),2.8f);
        captionText(g,value,b.removeFromBottom(25),16.5f,isEnabled()?accent:muted,true);
    }
};

class Editor final : public AudioProcessorEditor, private Timer
{
    Processor& p;
    Seascape scene;
    Control dials[count];
    ButtonFace plates[6], pages[3], program, prev, next, mode, lock, hold, power;
    int page=0;
    bool dragging=false;
    float phase=0, initialBloom=0;
    TooltipWindow tooltip{this,800};
    void refresh()
    {
        auto select=[](ButtonFace& b,bool lit)
        {
            if(b.lit!=lit) {b.lit=lit; b.repaint();}
        };
        for(int i=0;i<6;++i) select(plates[i],int(p.value(plate))==i);
        for(int i=0;i<3;++i) select(pages[i],page==i);
        select(lock,p.value(lockMix)>.5f);
        select(power,p.value(bypass)<.5f);
        select(hold,p.value(freeze)>.5f);
        int index=p.preset.load();
        program.setButtonText(String(index+1).paddedLeft('0',2)+"    "+programs[index]);
        mode.setButtonText(shifts[int(p.value(shiftMode))]);
        for(int j=0;j<2;++j)
        {
            auto& d=dials[pitchA+j];
            int id=int(p.value(shiftMode));
            if(id!=6 && d.interval!=intervals[id][j]) {d.interval=intervals[id][j]; d.repaint();}
            d.setEnabled(id==6);
        }
        repaint(130,569,150,14);
        repaint(755,569,150,14);
        if(page==0) repaint(332,56,708,218);
    }
    void timerCallback() override
    {
        phase+=.09f;
        refresh();
    }
    void menu(bool factory)
    {
        auto& labels=factory ? programs : shifts;
        auto& button=factory ? program : mode;
        int index=factory ? p.preset.load() : int(p.value(shiftMode));
        PopupMenu m;
        for(int i=0;i<labels.size();++i) m.addItem(i+1,labels[i],true,index==i);
        m.showMenuAsync(PopupMenu::Options().withTargetComponent(button).withMinimumWidth(button.getWidth()),
            [safe=Component::SafePointer<Editor>(this),factory](int result)
            {
                if(safe && result>0)
                {
                    if(factory) safe->p.loadPreset(result-1);
                    else safe->p.set(shiftMode,float(result-1));
                    safe->refresh();
                }
            });
    }
    void showPage(int index)
    {
        page=index;
        for(int k=bloom;k<=spread;++k)
            dials[k].setVisible(k==bloom ? page==0 : k==shimmer ? page!=1 : k<pitchA ? page==1 : page==2);
        dials[shimmer].setBounds(page==0 ? Rectangle<int>(744,267,257,47) : Rectangle<int>(827,223,170,47));
        repaint();
        refresh();
    }
    void mouseDown(const MouseEvent& e) override
    {
        if(page==0 && e.position.getDistanceFrom({Seascape::sunX,56+Seascape::sunY(p.value(bloom))})<39)
        {
            initialBloom=p.value(bloom);
            p.state.getParameter("Bloom")->beginChangeGesture();
            dragging=true;
        }
    }
    void mouseDrag(const MouseEvent& e) override
    {
        if(dragging) p.state.getParameter("Bloom")->setValueNotifyingHost(
            jlimit(0.f,1.f,(initialBloom-e.getDistanceFromDragStartY()/.82f)*.01f));
    }
    void mouseUp(const MouseEvent&) override {endDrag();}
    void endDrag()
    {
        if(dragging) p.state.getParameter("Bloom")->endChangeGesture();
        dragging=false;
    }
    void mouseMove(const MouseEvent& e) override
    {
        bool sun=page==0 && e.position.getDistanceFrom({Seascape::sunX,56+Seascape::sunY(p.value(bloom))})<39;
        setMouseCursor(sun ? MouseCursor::UpDownResizeCursor : MouseCursor::NormalCursor);
    }
public:
    explicit Editor(Processor& proc) : AudioProcessorEditor(proc),p(proc)
    {
        setOpaque(true);
        setSize(1040,604);
        auto button=[&](ButtonFace& b,String name,int x,int y,int w,auto fn)
        {
            addAndMakeVisible(b);
            b.setName(name); b.setButtonText(name); b.setBounds(x,y,w,33); b.onClick=fn;
            b.setMouseCursor(MouseCursor::PointingHandCursor);
        };
        for(int k=pre;k<count;++k)
        {
            if(k>=freeze && k<=bypass) continue;
            auto& d=dials[k];
            addAndMakeVisible(d);
            d.connect(p,k);
            if(k<=mix) d.setBounds(16+(k-pre)*126,391,126,142);
            else if(k<=shimmer) d.setBounds(k==bloom ? 39 : 744,267,257,47);
            else if(k<pitchA) d.setBounds(26+((k-lowCut)%6)*165,64+((k-lowCut)/6)*135,163,120);
            else if(k<=spread) d.setBounds(25+((k-pitchA)%5)*198,64+((k-pitchA)/5)*135,196,120);
            else d.setBounds(k==input ? 16 : 916,559,108,32);
        }
        button(prev,"<",349,12,34,[this]{p.loadPreset((p.preset.load()+programs.size()-1)%programs.size());refresh();});
        button(program,"",388,12,264,[this]{menu(true);});
        button(next,">",657,12,34,[this]{p.loadPreset((p.preset.load()+1)%programs.size());refresh();});
        program.dropdown=true;
        button(hold,"Freeze",774,12,88,[this]{p.set(freeze,1-p.value(freeze));refresh();});
        hold.ink=lilac;
        button(lock,"Mix Lock",871,12,100,[this]{p.set(lockMix,1-p.value(lockMix));refresh();});
        button(power,"Power",980,12,38,[this]{p.set(bypass,1-p.value(bypass));refresh();});
        power.power=true; power.setTooltip("Bypass effect");
        for(int i=0;i<6;++i)
        {
            button(plates[i],types[i],88+101*i,342,96,[this,i]{p.set(plate,float(i));refresh();});
            plates[i].flat=true;
        }
        button(mode,"",830,342,186,[this]{menu(false);});
        mode.ink=lilac; mode.lit=true; mode.dropdown=true;
        StringArray names{"Ocean","Tone & Motion","Shimmer Lab"};
        for(int i=0;i<3;++i)
        {
            button(pages[i],names[i],309+i*143,558,137,[this,i]{showPage(i);});
            pages[i].flat=true;
            pages[i].setComponentID(i==0?"main":i==1?"tone":"pitch");
        }
        showPage(0);
        startTimerHz(20);
    }
    ~Editor() override {stopTimer(); endDrag();}
    void paint(Graphics& g) override
    {
        g.fillAll(base);
        // Brand mark
        for(int i=0;i<3;++i)
        {
            Path line;
            float y=23+i*6.f;
            line.startNewSubPath(24,y);
            line.cubicTo(35,y-10,44,y+10,56,y-2);
            g.setColour(i==0?gold:i==1?rose:lilac);
            g.strokePath(line,PathStrokeType(2.1f,PathStrokeType::curved,PathStrokeType::rounded));
        }
        captionText(g,"Melancholy Dolphin",{68,0,252,56},18,paper,true,Justification::centredLeft,.025f);
        if(page==0 && g.clipRegionIntersects({0,56,1040,272}))
        {
            Graphics::ScopedSaveState save(g);
            g.setOrigin(0,56);
            scene.paint(g,p.value(bloom),p.value(shimmer),phase);
            g.setFont(Font(FontOptions("Georgia",67,Font::italic)));
            g.setColour(Colour(0x47361c40));
            g.drawText("Pink Ocean",40,47,355,82,Justification::centredLeft);
            g.setColour(Colour(0xfffff2e4));
            g.drawText("Pink Ocean",39,45,355,82,Justification::centredLeft);
            captionText(g,"PLATE REVERB",{45,116,305,28},17,Colour(0xffffe7d7),true,Justification::centredLeft,.32f);
        }
        else if(page!=0)
        {
            g.setGradientFill(ColourGradient(Colour(0xff342741),0,56,panel,0,328,false));
            g.fillRect(0,56,1040,272);
            if(page==2)
            {
                captionText(g,"Custom unlocks Pitch A / B",{812,278,200,22},14,muted);
            }
        }
        g.setColour(panel); g.fillRect(0,328,1040,219);
        captionText(g,"PLATE",{16,342,70,33},13.5f,rose,true,Justification::centred,.12f);
        captionText(g,"SHIMMER",{713,342,107,33},13.5f,lilac,true,Justification::centred,.1f);
        g.setColour(edge);g.drawVerticalLine(704,346,371);
        g.drawHorizontalLine(383,24,1016);g.drawHorizontalLine(547,0,1040);
        for(int i=0;i<2;++i)
        {
            float x=i==0 ? 132.f : 760.f;
            float db=Decibels::gainToDecibels(p.meters[i].load(),-54.f);
            for(int j=0;j<29;++j)
            {
                g.setColour(db>-54+j*2 ? (j>=27 ? rose : j>=23 ? gold : lilac) : edge);
                g.fillRoundedRectangle(x+j*5,571,3,9,1.2f);
            }
        }
    }
};
}
juce::AudioProcessorEditor* Processor::createEditor() {return new Editor(*this);}
}
