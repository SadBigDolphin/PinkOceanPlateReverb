#pragma once
#include <juce_gui_basics/juce_gui_basics.h>

namespace ocean
{
using namespace juce;
struct Seascape
{
    static constexpr int w=1040,h=272,horizon=158;
    static constexpr float sunX=604;
    Image sky{Image::RGB,w*2,h*2,true}, coast{Image::ARGB,w*2,h*2,true};
    static float unit(float x) {return jlimit(0.f,1.f,x);}
    static float sq(float x) {return x*x;}
    static float noise(float x,float y)
    {
        auto hash=[](int i,int j)
        {
            unsigned m=unsigned(i)*0x9e3779b1u+unsigned(j)*0x7f4a7c15u;
            m=(m^(m>>16))*0x7feb352du;
            m=(m^(m>>15))*0x846ca68bu;
            return float(m^(m>>16))/4294967296.f;
        };
        int i=int(std::floor(x)),j=int(std::floor(y));
        x-=i; y-=j; x=x*x*(3-2*x); y=y*y*(3-2*y);
        return (1-y)*((1-x)*hash(i,j)+x*hash(i+1,j))+y*((1-x)*hash(i,j+1)+x*hash(i+1,j+1));
    }
    static float fractal(float x,float y)
    {
        return .48f*noise(x,y)+.28f*noise(2.13f*x,2.13f*y)+.14f*noise(4.3f*x,4.3f*y)
            +.07f*noise(8.2f*x,8.2f*y)+.03f*noise(17*x,17*y);
    }
    Seascape()
    {
        Random rng(47231);
        {
            Image::BitmapData pixels(sky,Image::BitmapData::writeOnly);
            for(int j=0;j<h*2;++j)
                for(int i=0;i<w*2;++i)
                {
                    float x=.5f*i,y=.5f*j, t=y/horizon, dx=std::abs(x-sunX);
                    float light=std::exp(-sq(dx/330));
                    Colour col;
                    if(y<horizon)
                    {
                        col=Colour(0xff655389).interpolatedWith(Colour(0xffec83a2),unit(t*1.55f))
                            .interpolatedWith(Colour(0xffffb69c),unit((t-.59f)*2.5f));
                        col=col.interpolatedWith(Colour(0xffffd897),light*(.08f+.52f*t*t));
                        float u=x*.0078f+4, v=y*.046f+.9f*std::sin(x*.008f)+3;
                        float density=fractal(u,v)+.09f*fractal(x*.032f,y*.45f);
                        float shadow=unit((density-.54f)*9);
                        float rim=unit((density-.477f)*14)*(1-shadow);
                        col=col.interpolatedWith(Colour(0xffb56395),shadow*(.56f-.23f*t))
                               .interpolatedWith(Colour(0xffffb298),.48f*rim*t+.17f*rim);
                        col=col.interpolatedWith(Colour(0xff312857),.62f*unit((485-x)/310)*(1-.38f*t));
                    }
                    else
                    {
                        float z=(y-horizon)/(h-horizon);
                        float wave=fractal(.021f*x+4,34*std::log(1+z*5)+.25f*std::sin(x*.019f));
                        float micro=noise(x*.083f,y*1.26f);
                        float foam=unit((wave+.17f*micro-.535f)*3.8f);
                        float path=std::exp(-sq((dx+10*(micro-.5f))/(34+84*z)));
                        col=Colour(0xffd57a9e).interpolatedWith(Colour(0xff342b5c),std::sqrt(z))
                            .interpolatedWith(Colour(0xffff8fa2),foam*(.33f+.55f*light))
                            .interpolatedWith(Colour(0xffffc190),light*.38f*(1-z)+.18f*path)
                            .interpolatedWith(Colour(0xfffff1c3),path*unit((wave+micro*.2f-.54f)*8));
                    }
                    pixels.setPixelColour(i,j,col.interpolatedWith(Colours::white,rng.nextFloat()*.034f));
                }
        }
        Graphics g(coast);
        g.addTransform(AffineTransform::scale(2));
        // Broken silhouettes and their reflections at three depths.
        for(int layer=0;layer<3;++layer)
            for(int bank=0;bank<2;++bank)
            {
                float length=(bank ? 385.f : 543.f)-layer*(bank ? 73.f : 97.f);
                Colour c=Colour(0xffb2678f).interpolatedWith(Colour(0xff322952),layer*.4f);
                Path p;
                p.startNewSubPath(bank ? float(w) : 0.f,horizon);
                for(int i=0;i<=int(length);++i)
                {
                    float x=bank ? float(w-i) : float(i), f=1-i/length;
                    float a=fractal(x*.013f,17.3f*layer+bank*4.2f+1.5f);
                    float ridge=std::max(0.f,(a-.28f)*132*f+7*std::sin(x*.024f)*f);
                    p.lineTo(x,horizon-ridge);
                    g.setColour(c.withAlpha(.19f));
                    g.drawVerticalLine(int(x),horizon,horizon+ridge*(.35f+.4f*rng.nextFloat()));
                }
                p.closeSubPath();
                g.setColour(c.withAlpha(.82f));
                g.fillPath(p);
            }
        for(int i=0;i<1340;++i)
        {
            float z=rng.nextFloat(),x=rng.nextFloat()*w, y=horizon+z*(h-horizon);
            float len=(1+z*15)*rng.nextFloat();
            bool gold=std::abs(x-sunX)<(15+90*z)*rng.nextFloat();
            g.setColour((gold ? Colour(0xfffff5c9) : Colour(0xffffb7bd)).withAlpha((gold ? .96f : .34f)*rng.nextFloat()));
            g.drawLine(x-len,y,x+len,y,.3f+z*rng.nextFloat());
        }
        for(auto b:std::array<std::array<float,3>,7>{{
            {770,78,9},{807,63,14},{840,72,8},{866,45,10},{754,93,5},{820,90,6},{905,51,5}}})
        {
            float x=b[0],y=b[1],r=b[2];
            Path p;
            p.startNewSubPath(x-r,y-r*.38f);
            p.quadraticTo(x-r*.32f,y-r*.38f,x,y);
            p.quadraticTo(x+.22f*r,y-.54f*r,x+r,y-.61f*r);
            p.quadraticTo(x+.34f*r,y-.37f*r,x,y+.2f*r);
            p.quadraticTo(x-.33f*r,y-.18f*r,x-r,y-r*.38f);
            g.setColour(Colour(0xcc492e58));g.fillPath(p);
        }
        g.setGradientFill(ColourGradient(Colour(0x001c1836),0,184,Colour(0xf71c1933),0,h,false));
        g.fillRect(0,184,w,h-184);
    }
    static float sunY(float b) {return 133-b*.82f;}
    void paint(Graphics& g,float b,float sh,float phase)
    {
        g.drawImage(sky,Rectangle<float>(0,0,w,h));
        float y=sunY(b);
        ColourGradient glow(Colour(0xffffecad),sunX,y,Colour(0x00ffbd87),sunX+172,y,true);
        glow.addColour(.26,Colour(0x99ffbc7c));
        g.setGradientFill(glow);
        g.fillRect(420,0,370,horizon);
        g.setGradientFill(ColourGradient(Colour(0xfffffbd9),0,y-33,Colour(0xffffd293),0,y+33,false));
        g.saveState();
        g.reduceClipRegion(0,0,w,horizon);
        g.fillEllipse(sunX-34,y-34,68,68);
        g.restoreState();
        g.drawImage(coast,Rectangle<float>(0,0,w,h));
        Random rng(769);
        for(int i=0;i<int(18+sh*1.14f);++i)
        {
            float x=340+rng.nextFloat()*675, sy=7+rng.nextFloat()*209;
            float pulse=.5f+.5f*std::sin(phase+13*i);
            float r=(i%7==0 ? 3.2f : 1.1f)*(.55f+.65f*pulse);
            g.setColour(Colour(0xfffff2cf).withAlpha(.25f+.73f*pulse));
            if(i%7==0)
            {
                g.drawLine(x-r,sy,x+r,sy,.9f);
                g.drawLine(x,sy-1.45f*r,x,sy+1.45f*r,.9f);
            }
            else g.fillEllipse(x-r,sy-r,2*r,2*r);
        }
    }
};
}
