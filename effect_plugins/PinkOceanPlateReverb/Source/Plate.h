#pragma once
#include <array>
#include <vector>
#include <cmath>
#include <algorithm>

namespace ocean
{
enum Key {
    plate, shiftMode, pre, decay, sizeKnob, diffusion, bright, modulation, width, mix, bloom, shimmer,
    lowCut, highCut, bassTime, trebleTime, bassSplit, trebleSplit, early, drive,
    rate, depth, wander, duck, pitchA, pitchB, balance, feedback, grain, detune, shiftLo, shiftHi, spread,
    freeze, lockMix, bypass, input, output, count
};
using Values = std::array<float,count>;
using Pair = std::array<float,2>;
inline constexpr int intervals[][2]={{12,12},{12,19},{7,12},{12,-12},{-12,-12},{24,24}};

class Plate
{
    static constexpr float pi = 3.14159265f;
    struct Ring
    {
        std::vector<float> data;
        int head=0;
        void allocate(float samples) { data.resize(size_t(samples)+8); clear(); }
        void clear() { std::fill(data.begin(),data.end(),0.f); head=0; }
        void push(float x)
        {
            data[size_t(head)]=x;
            if (++head==int(data.size())) head=0;
        }
        float tap(float delay) const
        {
            int d=int(delay), i=head-d;
            if(i<0) i+=int(data.size());
            if(i==int(data.size())) i=0;
            float a=data[size_t(i)], b=data[size_t(i==0 ? int(data.size())-1 : i-1)];
            return a+(delay-float(d))*(b-a);
        }
        float diffuse(float x,float delay,float k)
        {
            float y=tap(delay);
            push(x+k*y);
            return y*(1-k*k)-k*x;
        }
    };
    // Crossfade between stationary heads when changing size or pre-delay.
    struct Time
    {
        float from=0, to=0, fade=1;
        void advance(float target, float step, bool init)
        {
            if(init) { from=to=target; fade=1; }
            if(fade>=1 && target!=to) { from=to; to=target; fade=0; }
            fade=std::min(1.f,fade+step);
        }
        float read(const Ring& r, float k, float offset=0) const
        {
            float b=r.tap(std::round(to*k)+offset);
            if(fade>=1) return b;
            float a=r.tap(std::round(from*k)+offset);
            return a+fade*(b-a);
        }
    } geometry, leading;
    struct LP
    {
        float z=0;
        float go(float x,float a) { return z+=a*(x-z); }
    };
    struct Voice
    {
        float phase=0;
        float go(const Ring& r,float speed,float span,float offset)
        {
            phase+=speed;
            phase-=std::floor(phase);
            float a=phase+offset;
            a-=std::floor(a);
            float b=a<.5f ? a+.5f : a-.5f;
            float w=.5f-.5f*std::cos(2*pi*a);
            return w*r.tap(2+span*a)+(1-w)*r.tap(2+span*b);
        }
    };
    struct Side
    {
        Ring predelay, smear[4], ap1, line1, ap2, line2, grains, swell;
        LP hp,lp,bass,treble,pitchHP,pitchLP,aa1,aa2;
        Voice voice[2];
        float returned=0, shifted=0, phase=0, drift=0, next=0;
        int until=0;
        void prepare(float fs)
        {
            predelay.allocate(.501f*fs);
            for(auto& s:smear) s.allocate(.018f*fs);
            ap1.allocate(.067f*fs); line1.allocate(.31f*fs);
            ap2.allocate(.13f*fs); line2.allocate(.27f*fs);
            grains.allocate(.252f*fs); swell.allocate(.25f*fs);
        }
        void clear()
        {
            predelay.clear(); for(auto& s:smear) s.clear();
            ap1.clear(); line1.clear(); ap2.clear(); line2.clear(); grains.clear(); swell.clear();
            hp=lp=bass=treble=pitchHP=pitchLP=aa1=aa2={};
            voice[0]=voice[1]={};
            returned=shifted=phase=drift=next=0;
            until=0;
        }
    } side[2];

    // Each voicing changes tank geometry, diffusion, HF loss, motion and drive.
    struct Profile { float scale,density,air,motion,warmth; };
    static constexpr Profile profiles[] {
        {1,0,.92f,.72f,.04f}, {.89f,-.06f,.56f,.5f,.38f},
        {.96f,.035f,1.24f,.85f,0}, {1.06f,.084f,.88f,.62f,.02f},
        {1.14f,.012f,.32f,.58f,.18f}, {1.21f,.044f,.86f,1.65f,.06f}
    };
    Values v{};
    float fs=48000, ms=48, envelope=0, attack=0, release=0, smooth=0;
    float hp=0,lp=0,lo=0,hi=0,gL=0,gM=0,gH=0, density=0, warmth=0, motion=0;
    float pitchHP=0,pitchLP=0,aa=0,span=0,voiceMix=0, speed[2]{},inGain=1,outGain=1;
    float plateScale=1, driftSpeed=0, compensation=1, wetLevel=0, pitchReturn=0;
    float actualSpan=0,actualGain=1,actualInput=1,actualMix=0,actualBypass=0, glide=0;
    unsigned seed=1;
    int tick=0;
    bool first=true;
    float pole(float hz) const { return 1-std::exp(-2*pi*hz/fs); }
    static float soft(float x)
    {
        float a=std::abs(x);
        return a<=.7f ? x : std::copysign(.7f+.3f*(a-.7f)/(a-.4f),x);
    }
    void update(const Values& target)
    {
        auto follow=[&](float& a,float b)
        {
            float value=first ? b : a+smooth*(b-a);
            a=value==a ? b : value;
        };
        for(int i=0;i<count;++i) follow(v[i],target[i]);
        auto& p=profiles[int(target[plate])];
        auto scale=(.52f+.0096f*target[sizeKnob])*p.scale;
        plateScale=scale*ms;
        float b=.01f*v[bloom];
        follow(density,std::clamp(.22f+.0052f*v[diffusion]+p.density+.04f*b,.12f,.81f));
        follow(warmth,std::min(1.f,.01f*v[drive]+p.warmth));
        follow(motion,p.motion);
        hp=pole(v[lowCut]);
        follow(lp,pole(std::min(v[highCut],(2400+158*v[bright])*p.air)));
        lo=pole(v[bassSplit]); hi=pole(v[trebleSplit]);
        float t=std::max(.1f,v[decay])*(1+.28f*b);
        // One traversal between the two tank inputs, in seconds.
        float loss=-6.907755f*.336f*scale/t;
        follow(gL,std::exp(loss/v[bassTime]));
        follow(gM,std::exp(loss));
        follow(gH,std::exp(loss/(v[trebleTime]*(.23f+.012f*v[bright])*p.air*(1-.25f*b))));
        compensation=std::sqrt(std::max(.08f,1-gM*gM));
        inGain=std::pow(10.f,v[input]*.05f);
        outGain=std::pow(10.f,v[output]*.05f);
        pitchHP=pole(v[shiftLo]); pitchLP=pole(v[shiftHi]);
        // Reserve headroom even when both user-set voices are at unison.
        // Reduce the send as either the tank or the pitch loop approaches unity.
        pitchReturn=.28f*(1-std::max({gL,gM,gH}))*(1-.0078f*v[feedback]);
        int mode=int(target[shiftMode]);
        span=v[grain]*ms;
        float maxRatio=1;
        for(int j=0;j<2;++j)
        {
            float semis=mode==6 ? v[pitchA+j] : float(intervals[mode][j]);
            float ratio=std::exp2((semis+(j==0 ? -1 : 1)*v[detune]*.01f)/12);
            maxRatio=std::max(maxRatio,ratio);
            follow(speed[j],(1-ratio)/span);
        }
        aa=pole(.38f*fs/maxRatio);
        voiceMix=.01f*v[balance];
        driftSpeed=3/fs;
        wetLevel=.01f*v[mix];
    }

    float pitch(Side& s,float x,int c)
    {
        x+=s.shifted*.0078f*v[feedback];
        x=s.aa2.go(s.aa1.go(x,aa),aa);
        s.grains.push(x);
        float off=c*.0027f*v[spread];
        float a=s.voice[0].go(s.grains,speed[0],actualSpan,off);
        float b=s.voice[1].go(s.grains,speed[1],actualSpan,off+.213f);
        x=a+voiceMix*(b-a);
        return s.shifted=soft(s.pitchLP.go(x-s.pitchHP.go(x,pitchHP),pitchLP));
    }

public:
    void prepare(double sampleRate)
    {
        fs=float(sampleRate); ms=fs*.001f;
        for(auto& s:side) s.prepare(fs);
        attack=1-std::exp(-1/(.006f*fs)); release=1-std::exp(-1/(.24f*fs));
        smooth=1-std::exp(-16/(.012f*fs));
        glide=1-std::exp(-1/(.002f*fs));
        reset();
    }
    void reset()
    {
        for(auto& s:side) s.clear();
        side[1].phase=.31f;
        envelope=0; first=true; tick=0; seed=1337;
    }
    Pair process(Pair dry,const Values& target)
    {
        if(tick==0) update(target);
        tick=(tick+1)%16;
        geometry.advance(plateScale,1/(.06f*fs),first);
        leading.advance(ms*target[pre],1/(.03f*fs),first);
        auto ramp=[&](float& a,float goal)
        {
            float value=first ? goal : a+glide*(goal-a);
            a=value==a ? goal : value;
        };
        ramp(actualSpan,span);
        ramp(actualGain,outGain);
        ramp(actualInput,inGain);
        ramp(actualMix,wetLevel);
        ramp(actualBypass,v[bypass]);
        first=false;
        const float hold=v[freeze], feed=1-hold, b=v[bloom]*.01f, sh=v[shimmer]*.01f;
        float level=std::max(std::abs(dry[0]),std::abs(dry[1]))*inGain;
        envelope+=(level-envelope)*(level>envelope ? attack : release);
        Pair diffuse{}, tails{}, wet{}, source{side[1].returned,side[0].returned};
        for(int c=0;c<2;++c)
        {
            auto& s=side[c];
            float x=dry[c]*actualInput*feed;
            x=s.lp.go(x-s.hp.go(x,hp),lp);
            s.predelay.push(x);
            x=leading.read(s.predelay,1,1);
            constexpr float times[][4]={{4.77f,3.59f,12.73f,9.31f},{4.31f,3.83f,11.91f,10.37f}};
            for(int i=0;i<4;++i)
                x=s.smear[i].diffuse(x,std::round(ms*times[c][i]),i<2 ? density : density*.82f);
            diffuse[c]=x;
        }
        for(int c=0;c<2;++c)
        {
            auto& s=side[c];
            if(--s.until<=0)
            {
                seed=seed*1664525u+1013904223u;
                s.next=float(seed>>8)*(2.f/16777216)-1;
                s.until=int(fs*(.7f+.27f*s.next));
            }
            s.drift+=driftSpeed*(s.next-s.drift);
            s.phase+=(c ? 1.127f : 1.f)*v[rate]/fs;
            if(s.phase>=1) s.phase-=1;
            float lfo=std::sin(2*pi*s.phase)+.012f*v[wander]*s.drift;
            float mod=ms*motion*(.01f*v[modulation]+.12f*b)*v[depth]*lfo*feed;
            float x=(.8f*diffuse[c]+.2f*diffuse[1-c])*feed*compensation;
            // Keep the pitch return out of the lossless freeze loop.
            x+=source[c]+s.shifted*sh*feed*pitchReturn;
            float k=-.38f-.39f*density;
            float y=geometry.read(s.ap1,c ? 30.51f : 22.58f,mod);
            s.ap1.push(x+k*y);
            s.line1.push(y*(1-k*k)-k*x);
            x=geometry.read(s.line1,c ? 141.69f : 149.63f);
            float bass=s.bass.go(x,lo), top=x-s.treble.go(x,hi);
            float damped=gM*x+(gL-gM)*bass+(gH-gM)*top;
            damped/=1+warmth*std::abs(damped)*.65f;
            x+=feed*(damped-x);
            k=.24f+.41f*density;
            y=geometry.read(s.ap2,c ? 60.47f : 50.17f);
            s.ap2.push(x+k*y);
            s.line2.push(y*(1-k*k)-k*x);
            s.returned=geometry.read(s.line2,c ? 106.28f : 124.99f);
            if(std::abs(s.returned)>1.5f) s.returned=std::copysign(1.5f,s.returned);
        }
        for(int c=0;c<2;++c)
        {
            auto& s=side[c]; auto& o=side[1-c];
            auto tap=[&](const Ring& r,float time){return geometry.read(r,time);};
            float earlyTaps=tap(s.line1,c ? 4.7f : 7.1f)+tap(s.line1,c ? 28.2f : 33.3f)
                           -tap(o.line1,c ? 46.8f : 38.7f);
            float late=tap(s.line2,c ? 73.f : 92.f)-tap(o.line2,c ? 9.1f : 18.1f)
                      -tap(s.ap2,c ? 43.f : 31.f)+tap(o.ap2,c ? 8.1f : 19.6f)
                      +tap(o.line1,c ? 93.f : 111.f);
            float glow=0;
            if(sh>.00001f) glow=pitch(s,.38f*late+.22f*earlyTaps,c);
            else { s.grains.push(0); s.shifted=0; }
            float e=.01f*v[early]*(1-b);
            float field=.64f*earlyTaps*e+.56f*late*(1-e);
            s.swell.push(field);
            float slow=.42f*field+.52f*s.swell.tap(ms*68)+.58f*s.swell.tap(ms*139)
                       +.36f*s.swell.tap(ms*233);
            tails[c]=field+b*(slow-field)+sh*1.3f*glow;
        }
        float mid=.5f*(tails[0]+tails[1]);
        float diff=.005f*std::min(200.f,v[width]*(1+.2f*b))*(tails[0]-tails[1]);
        float gain=1/(1+.16f*v[duck]*envelope);
        for(int c=0;c<2;++c)
        {
            float fx=soft(1.32f*gain*(mid+(c ? -diff : diff)));
            float processed=actualGain*((1-actualMix)*dry[c]*actualInput+actualMix*fx);
            wet[c]=actualBypass>=.99999f ? dry[c] : processed+actualBypass*(dry[c]-processed);
        }
        return wet;
    }
};
}
