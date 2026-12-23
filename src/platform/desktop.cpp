#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include "core/simulation.hpp"
#include <cmath>
#include <algorithm>
#include <memory>
#include <cstdio>
#include <fstream>
#include <string>
int main(int, char**){
    if(!SDL_Init(SDL_INIT_VIDEO|SDL_INIT_GAMEPAD|SDL_INIT_AUDIO)){SDL_LogError(SDL_LOG_CATEGORY_APPLICATION,"%s",SDL_GetError());return 1;}
    struct Quit{~Quit(){SDL_Quit();}} quit;
    std::unique_ptr<SDL_Window,decltype(&SDL_DestroyWindow)> win(SDL_CreateWindow("Futebol 2.0 | Foundation",960,600,SDL_WINDOW_RESIZABLE),SDL_DestroyWindow);
    if(!win){SDL_LogError(SDL_LOG_CATEGORY_APPLICATION,"%s",SDL_GetError());return 1;}
    std::unique_ptr<SDL_Renderer,decltype(&SDL_DestroyRenderer)> renderer(SDL_CreateRenderer(win.get(),nullptr),SDL_DestroyRenderer);
    if(!renderer){SDL_LogError(SDL_LOG_CATEGORY_APPLICATION,"%s",SDL_GetError());return 1;}
    SDL_SetRenderVSync(renderer.get(),1);
    SDL_SetRenderLogicalPresentation(renderer.get(),960,600,SDL_LOGICAL_PRESENTATION_LETTERBOX);
    futebol::Simulation sim;
    futebol::Config config; std::ifstream settings("config/foundation.cfg"); std::string key; double value;
    while(settings>>key>>value){if(key=="speed")config.speed=value;else if(key=="sprint_multiplier")config.sprint_multiplier=value;}
    sim.configure(config);
    std::unique_ptr<SDL_Gamepad,decltype(&SDL_CloseGamepad)> pad(nullptr,SDL_CloseGamepad);
    auto open_pad=[&](){int count=0; auto ids=SDL_GetGamepads(&count); if(ids&&count>0)pad.reset(SDL_OpenGamepad(ids[0]));SDL_free(ids);}; open_pad();
    bool running=true,paused=false,focused=true; Uint64 prev=SDL_GetTicksNS(), last_title=prev; unsigned frames=0;
    while(running){SDL_Event e; while(SDL_PollEvent(&e)){
        if(e.type==SDL_EVENT_QUIT)running=false;
        if(e.type==SDL_EVENT_GAMEPAD_ADDED&&!pad)open_pad();
        if(e.type==SDL_EVENT_GAMEPAD_REMOVED&&pad&&SDL_GetGamepadID(pad.get())==e.gdevice.which){pad.reset();open_pad();}
        if(e.type==SDL_EVENT_WINDOW_FOCUS_LOST){focused=false;sim.pause(true);}
        if(e.type==SDL_EVENT_WINDOW_FOCUS_GAINED){focused=true;sim.pause(paused);prev=SDL_GetTicksNS();}
        if(e.type==SDL_EVENT_KEY_DOWN&&!e.key.repeat){if(e.key.scancode==SDL_SCANCODE_ESCAPE)running=false; if(e.key.scancode==SDL_SCANCODE_P){paused=!paused;sim.pause(paused||!focused);}if(e.key.scancode==SDL_SCANCODE_R){sim.reset();paused=false;sim.pause(!focused);}}
    }
    if(!running)break;
    auto now=SDL_GetTicksNS();double dt=double(now-prev)/1e9;prev=now;
    auto k=SDL_GetKeyboardState(nullptr); double x=double(k[SDL_SCANCODE_D]||k[SDL_SCANCODE_RIGHT])-double(k[SDL_SCANCODE_A]||k[SDL_SCANCODE_LEFT]);double z=double(k[SDL_SCANCODE_S]||k[SDL_SCANCODE_DOWN])-double(k[SDL_SCANCODE_W]||k[SDL_SCANCODE_UP]); bool sprint=k[SDL_SCANCODE_LSHIFT]||k[SDL_SCANCODE_RSHIFT];
    if(pad){double a=SDL_GetGamepadAxis(pad.get(),SDL_GAMEPAD_AXIS_LEFTX)/32768.0,b=SDL_GetGamepadAxis(pad.get(),SDL_GAMEPAD_AXIS_LEFTY)/32768.0;double m=std::hypot(a,b);if(m>0.15&&x==0&&z==0){double f=std::min(1.0,(m-0.15)/0.85)/m;x=a*f;z=b*f;}sprint=sprint||SDL_GetGamepadAxis(pad.get(),SDL_GAMEPAD_AXIS_RIGHT_TRIGGER)>12000;}
    sim.advance(dt,focused?futebol::Input{x,z,sprint}:futebol::Input{}); auto p=sim.interpolated();
    auto r=renderer.get();SDL_SetRenderDrawColor(r,12,23,25,255);SDL_RenderClear(r);
    SDL_FRect field{80,60,800,480};SDL_SetRenderDrawColor(r,34,105,70,255);SDL_RenderFillRect(r,&field);SDL_SetRenderDrawColor(r,220,239,222,255);SDL_RenderRect(r,&field);SDL_RenderLine(r,480,60,480,540);
    SDL_FRect marker{float(480+p.x*20-8),float(300+p.z*20-8),16,16};SDL_SetRenderDrawColor(r,103,187,255,255);SDL_RenderFillRect(r,&marker);SDL_RenderPresent(r);
    ++frames;if(now-last_title>=1000000000ULL){char title[180];std::snprintf(title,sizeof(title),"Futebol 2.0 | %.0f FPS | ticks %u | %s | WASD / Shift / P / R",frames/(double(now-last_title)/1e9),sim.state().ticks,sim.paused()?"PAUSA":"ATIVO");SDL_SetWindowTitle(win.get(),title);frames=0;last_title=now;}
    }
    return 0;
}
