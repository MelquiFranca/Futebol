#pragma once
#include <SDL3/SDL.h>
#include <cmath>
#include "core/simulation.hpp"
namespace futebol {
class DesktopSound {
    SDL_AudioStream* stream=nullptr;
    bool muted=false;
    unsigned kick=0,impact=0;
    int phase=-1;
    void play(float hz,float end,float seconds,float gain){
        if(!stream||muted||SDL_GetAudioStreamQueued(stream)>48000*4/2)return;
        float data[24000];int n=int(48000*seconds);if(n>24000)n=24000;
        double angle=0;
        for(int i=0;i<n;++i){double t=double(i)/n,env=(t<.07?t/.07:1.0)*(1-t)*(1-t);
            angle+=6.283185307179586*(hz+(end-hz)*t)/48000.0;
            data[i]=float(std::sin(angle)*env*gain);
        }
        SDL_PutAudioStreamData(stream,data,n*int(sizeof(float)));
    }
public:
    DesktopSound(){SDL_AudioSpec spec{};spec.format=SDL_AUDIO_F32;spec.channels=1;spec.freq=48000;
        stream=SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK,&spec,nullptr,nullptr);
        if(stream)SDL_ResumeAudioStreamDevice(stream);else SDL_Log("Audio unavailable: %s",SDL_GetError());
    }
    ~DesktopSound(){if(stream)SDL_DestroyAudioStream(stream);}
    DesktopSound(const DesktopSound&)=delete;DesktopSound& operator=(const DesktopSound&)=delete;
    bool enabled()const{return !muted;}
    void set_enabled(bool value){muted=!value;if(muted&&stream)SDL_ClearAudioStream(stream);}
    void toggle(){set_enabled(muted);}
    void update(const Simulation& sim){
        auto k=sim.ball().launch_serial,i=sim.ball().impact_serial;
        int p=sim.match().enabled?static_cast<int>(sim.match().phase):-1;
        if(!sim.paused()){
            if(k!=kick)play(155,45,.085f,.15f);
            if(i!=impact)play(90,45,.065f,.10f);
            if(p!=phase){
                if(p==1&&sim.match().restart.kind==gameplay::RestartKind::Goal)play(620,880,.42f,.12f);
                else if(p==2||p==3||p==4)play(2300,1800,.26f,.065f);
            }
        }
        kick=k;impact=i;phase=p;
    }
};
}
