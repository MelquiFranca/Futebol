#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include "core/simulation.hpp"
#include "renderer/desktop_gl.hpp"
#include "platform/desktop_sound.hpp"
#include <cmath>
#include <algorithm>
#include <memory>
#include <cstdio>
#include <fstream>
#include <string>
int main(int, char**){
    if(!SDL_Init(SDL_INIT_VIDEO|SDL_INIT_GAMEPAD|SDL_INIT_AUDIO)){SDL_LogError(SDL_LOG_CATEGORY_APPLICATION,"%s",SDL_GetError());return 1;}
    struct Quit{~Quit(){SDL_Quit();}} quit;
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION,3);SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION,3);SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK,SDL_GL_CONTEXT_PROFILE_CORE);SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE,24);SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER,1);
    std::unique_ptr<SDL_Window,decltype(&SDL_DestroyWindow)> win(SDL_CreateWindow("Futebol 2.0 | Polish",960,600,SDL_WINDOW_RESIZABLE|SDL_WINDOW_OPENGL|SDL_WINDOW_HIGH_PIXEL_DENSITY),SDL_DestroyWindow);
    if(!win){SDL_LogError(SDL_LOG_CATEGORY_APPLICATION,"%s",SDL_GetError());return 1;}
    struct Context{SDL_GLContext value;~Context(){if(value)SDL_GL_DestroyContext(value);}} context{SDL_GL_CreateContext(win.get())};
    if(!context.value){SDL_LogError(SDL_LOG_CATEGORY_APPLICATION,"%s",SDL_GetError());return 1;}
    SDL_GL_SetSwapInterval(1);
    auto renderer=std::make_unique<futebol::render::DesktopRenderer>();
    try{renderer->init();}catch(const std::exception& e){SDL_LogError(SDL_LOG_CATEGORY_APPLICATION,"OpenGL: %s",e.what());return 1;}
    int mode=3;float zoom=1;bool trail=false,padKick=false,padPass=false,padLob=false,padTackle=false,padSwitch=false,debug=false;
    futebol::Simulation sim;
    futebol::DesktopSound sound;
    futebol::Config config; std::ifstream settings("config/foundation.cfg"); std::string key; double value;
    while(settings>>key>>value){if(key=="speed")config.speed=value;else if(key=="sprint_multiplier")config.sprint_multiplier=value;else if(key=="acceleration")config.acceleration=value;else if(key=="braking")config.braking=value;else if(key=="agility")config.agility=value;else if(key=="turn_rate")config.turn_rate=value;else if(key=="sprint_turn_factor")config.sprint_turn_factor=value;else if(key=="response_curve")config.response_curve=value;else if(key=="collisions")config.collisions=value!=0;}
    sim.configure(config);sim.set_match(true);
    std::unique_ptr<SDL_Gamepad,decltype(&SDL_CloseGamepad)> pad(nullptr,SDL_CloseGamepad);
    auto open_pad=[&](){int count=0; auto ids=SDL_GetGamepads(&count); if(ids&&count>0)pad.reset(SDL_OpenGamepad(ids[0]));SDL_free(ids);}; open_pad();
    auto launch=[&](int preset){if(sim.paused())return;sim.set_sandbox(false);auto& b=sim.ball();if(preset==0){b.reset();b.launch({12,0,0},{});}else if(preset==1){b.reset();b.launch({20,10,0},{});}else if(preset==2){b.reset();b.launch({20,8,0},{0,35,0});}else if(preset==3){b.reset({12,.11,3});b.launch({32,0,0},{});}else{b.reset({12,2,0});b.launch({32,1.25,0},{});}};
    using futebol::gameplay::Action;
    auto action=[&](Action a){sim.football_action(a);};
    auto switch_mode=[&](){bool was=sim.paused();if(sim.match().enabled)sim.set_team(true);else if(sim.team().enabled)sim.set_duel(true);else if(sim.duel().enabled)sim.set_sandbox(true);else if(sim.sandbox().enabled)sim.set_sandbox(false);else sim.set_match(true);sim.pause(was);};
    bool running=true,paused=false,focused=true; Uint64 prev=SDL_GetTicksNS(), last_title=prev; unsigned frames=0;
    while(running){SDL_Event e; while(SDL_PollEvent(&e)){
        if(e.type==SDL_EVENT_QUIT)running=false;
        if(e.type==SDL_EVENT_MOUSE_WHEEL)zoom=std::clamp(zoom+e.wheel.y*.05f,.65f,1.5f);
        if(e.type==SDL_EVENT_GAMEPAD_ADDED&&!pad)open_pad();
        if(e.type==SDL_EVENT_GAMEPAD_REMOVED&&pad&&SDL_GetGamepadID(pad.get())==e.gdevice.which){pad.reset();open_pad();}
        if(e.type==SDL_EVENT_WINDOW_FOCUS_LOST){focused=false;sim.pause(true);}
        if(e.type==SDL_EVENT_WINDOW_FOCUS_GAINED){focused=true;sim.pause(paused);prev=SDL_GetTicksNS();}
        if(e.type==SDL_EVENT_KEY_DOWN&&!e.key.repeat){if(e.key.scancode==SDL_SCANCODE_ESCAPE)running=false;if(e.key.scancode==SDL_SCANCODE_1)mode=0;if(e.key.scancode==SDL_SCANCODE_2)mode=1;if(e.key.scancode==SDL_SCANCODE_3)mode=2;if(e.key.scancode==SDL_SCANCODE_F4)mode=3;if(e.key.scancode==SDL_SCANCODE_F5)sound.toggle();if(e.key.scancode==SDL_SCANCODE_4)launch(3);if(e.key.scancode==SDL_SCANCODE_5)launch(4);if(e.key.scancode==SDL_SCANCODE_F2)switch_mode();if(e.key.scancode==SDL_SCANCODE_E)sim.duel_tackle();if(e.key.scancode==SDL_SCANCODE_RETURN)sim.match_begin();if(e.key.scancode==SDL_SCANCODE_TAB)sim.team_switch();if(e.key.scancode==SDL_SCANCODE_F3)sim.team().formation=static_cast<futebol::gameplay::Formation>((static_cast<unsigned>(sim.team().formation)+1)%3);if(e.key.scancode==SDL_SCANCODE_SPACE||e.key.scancode==SDL_SCANCODE_K){if(sim.sandbox().enabled)action(Action::ShootBegin);else launch(1);}if(e.key.scancode==SDL_SCANCODE_J){if(sim.sandbox().enabled)action(Action::Pass);else launch(0);}if(e.key.scancode==SDL_SCANCODE_L){if(sim.sandbox().enabled)action(Action::Lob);else launch(2);}if(e.key.scancode==SDL_SCANCODE_B){if(sim.sandbox().enabled)sim.restart_drill();else sim.ball().reset();}if(e.key.scancode==SDL_SCANCODE_T)trail=!trail;if(e.key.scancode==SDL_SCANCODE_F1)debug=!debug; if(e.key.scancode==SDL_SCANCODE_P){paused=!paused;sim.pause(paused||!focused);}if(e.key.scancode==SDL_SCANCODE_R){sim.reset();paused=false;sim.pause(!focused);}}
        if(e.type==SDL_EVENT_KEY_UP&&(e.key.scancode==SDL_SCANCODE_K||e.key.scancode==SDL_SCANCODE_SPACE))action(Action::ShootRelease);
    }
    if(!running)break;
    auto now=SDL_GetTicksNS();double dt=double(now-prev)/1e9;prev=now;
    auto k=SDL_GetKeyboardState(nullptr); double x=double(k[SDL_SCANCODE_D]||k[SDL_SCANCODE_RIGHT])-double(k[SDL_SCANCODE_A]||k[SDL_SCANCODE_LEFT]);double z=double(k[SDL_SCANCODE_S]||k[SDL_SCANCODE_DOWN])-double(k[SDL_SCANCODE_W]||k[SDL_SCANCODE_UP]); bool sprint=k[SDL_SCANCODE_LSHIFT]||k[SDL_SCANCODE_RSHIFT];
    if(pad){double a=SDL_GetGamepadAxis(pad.get(),SDL_GAMEPAD_AXIS_LEFTX)/32768.0,b=SDL_GetGamepadAxis(pad.get(),SDL_GAMEPAD_AXIS_LEFTY)/32768.0;double m=std::hypot(a,b);if(m>0.15&&x==0&&z==0){double f=std::min(1.0,(m-0.15)/0.85)/m;x=a*f;z=b*f;}sprint=sprint||SDL_GetGamepadAxis(pad.get(),SDL_GAMEPAD_AXIS_RIGHT_TRIGGER)>12000;}
    bool kick=pad&&SDL_GetGamepadButton(pad.get(),SDL_GAMEPAD_BUTTON_EAST),pass=pad&&SDL_GetGamepadButton(pad.get(),SDL_GAMEPAD_BUTTON_SOUTH),lob=pad&&SDL_GetGamepadButton(pad.get(),SDL_GAMEPAD_BUTTON_WEST);
    if(focused){if(sim.sandbox().enabled){if(kick&&!padKick)action(Action::ShootBegin);if(!kick&&padKick){if(pad)action(Action::ShootRelease);else action(Action::Cancel);}if(pass&&!padPass)action(Action::Pass);if(lob&&!padLob)action(Action::Lob);}else if(kick&&!padKick)launch(1);}
    bool tackle=pad&&SDL_GetGamepadButton(pad.get(),SDL_GAMEPAD_BUTTON_NORTH);
    if(tackle&&!padTackle&&focused)sim.duel_tackle();padTackle=tackle;
    bool sw=pad&&SDL_GetGamepadButton(pad.get(),SDL_GAMEPAD_BUTTON_LEFT_SHOULDER);if(sw&&!padSwitch&&focused)sim.team_switch();padSwitch=sw;
    sim.duel_shield(focused&&(k[SDL_SCANCODE_Q]||(pad&&SDL_GetGamepadAxis(pad.get(),SDL_GAMEPAD_AXIS_LEFT_TRIGGER)>12000)));
    padKick=kick;padPass=pass;padLob=lob;
    sim.advance(dt,focused?futebol::Input{x,z,sprint}:futebol::Input{}); sound.update(sim); auto p=sim.interpolated();
    int width=0,height=0;SDL_GetWindowSizeInPixels(win.get(),&width,&height);renderer->draw(width,height,float(p.x),float(p.z),mode,zoom,sim.ball(),sim.alpha(),trail,sim.facing(),sim.state().velocity,debug,sim.sandbox().enabled&&sim.sandbox().controlled(),&sim.duel(),&sim.team(),sim.state(),std::clamp(float(dt),0.f,.1f));SDL_GL_SwapWindow(win.get());
    ++frames;if(now-last_title>=250000000ULL){char title[240];if(sim.match().enabled){auto& m=sim.match();const char* phases[]={"ENTER inicia","Reposicao","Jogo","Intervalo - ENTER","Fim - ENTER novo"};const char* restarts[]={"Saida","Gol","Lateral","Escanteio","Tiro de meta"};unsigned time=m.elapsed_seconds();std::snprintf(title,sizeof(title),"Futebol 2.0 | %u x %u | T%u %02u:%02u | %s | %s | ENTER / B continua | F2 modo",sim.team().blue_goals,sim.team().red_goals,m.half,time/60,time%60,phases[static_cast<unsigned>(m.phase)],m.phase==futebol::gameplay::MatchPhase::Restart?restarts[static_cast<unsigned>(m.restart.kind)]:"");}else std::snprintf(title,sizeof(title),"Futebol 2.0 | %.0f FPS | ticks %u | %.1f m/s | %s | %s | placar %u x %u | potencia %.0f%% | TAB troca F3 tatica | F2 modo",frames/(double(now-last_title)/1e9),sim.state().ticks,futebol::magnitude(sim.state().velocity),sim.paused()?"PAUSA":"ATIVO",!sim.sandbox().enabled?"LAB":sim.sandbox().terminal()?"FIM":sim.sandbox().controlled()?"POSSE":sim.duel().rival_has_ball?"RIVAL":"LIVRE",sim.team().enabled?sim.team().blue_goals:sim.sandbox().goals,sim.team().enabled?sim.team().red_goals:sim.duel().red_goals,100*sim.sandbox().power);SDL_SetWindowTitle(win.get(),title);frames=0;last_title=now;}
    }
    return 0;
}
