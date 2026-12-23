#include <cmath>
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include "core/simulation.hpp"
#include "renderer/desktop_gl.hpp"
#include "platform/desktop_sound.hpp"
#include "platform/preferences.hpp"
#include <filesystem>
#include <algorithm>
#include <memory>
#include <cstdio>
#include <fstream>
#include <string>
int main(int, char**){
    if(!SDL_Init(SDL_INIT_VIDEO|SDL_INIT_GAMEPAD|SDL_INIT_AUDIO)){SDL_LogError(SDL_LOG_CATEGORY_APPLICATION,"%s",SDL_GetError());return 1;}
    struct Quit{~Quit(){SDL_Quit();}} quit;
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION,3);SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION,3);SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK,SDL_GL_CONTEXT_PROFILE_CORE);SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE,24);SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER,1);
    std::unique_ptr<SDL_Window,decltype(&SDL_DestroyWindow)> win(SDL_CreateWindow("Futebol 2.0 | MVP",960,600,SDL_WINDOW_RESIZABLE|SDL_WINDOW_OPENGL|SDL_WINDOW_HIGH_PIXEL_DENSITY),SDL_DestroyWindow);
    if(!win){SDL_LogError(SDL_LOG_CATEGORY_APPLICATION,"%s",SDL_GetError());return 1;}
    struct Context{SDL_GLContext value;~Context(){if(value)SDL_GL_DestroyContext(value);}} context{SDL_GL_CreateContext(win.get())};
    if(!context.value){SDL_LogError(SDL_LOG_CATEGORY_APPLICATION,"%s",SDL_GetError());return 1;}
    SDL_GL_SetSwapInterval(1);
    auto renderer=std::make_unique<futebol::render::DesktopRenderer>();
    try{renderer->init();}catch(const std::exception& e){SDL_LogError(SDL_LOG_CATEGORY_APPLICATION,"OpenGL: %s",e.what());return 1;}
    int mode=3;float zoom=1;bool trail=false,padKick=false,padPass=false,padLob=false,padTackle=false,padSwitch=false,debug=false;
    futebol::Simulation sim;
    futebol::DesktopSound sound;
    futebol::Preferences prefs;
    std::filesystem::path prefFile;
    if(char* path=SDL_GetPrefPath("Futebol2","Futebol")){prefFile=std::filesystem::u8path(path)/"preferences.cfg";SDL_free(path);std::ifstream saved(prefFile);if(saved)prefs=futebol::Preferences::read(saved);}
    mode=prefs.camera;zoom=float(prefs.zoom);sound.set_enabled(prefs.sound);SDL_SetWindowFullscreen(win.get(),prefs.fullscreen);
    futebol::Config config; std::filesystem::path cfgPath="config/foundation.cfg";
    if(const char* base=SDL_GetBasePath())cfgPath=std::filesystem::u8path(base)/"config/foundation.cfg";
    std::ifstream settings(cfgPath); std::string key; double value;
    while(settings>>key>>value){if(key=="speed")config.speed=value;else if(key=="sprint_multiplier")config.sprint_multiplier=value;else if(key=="acceleration")config.acceleration=value;else if(key=="braking")config.braking=value;else if(key=="agility")config.agility=value;else if(key=="turn_rate")config.turn_rate=value;else if(key=="sprint_turn_factor")config.sprint_turn_factor=value;else if(key=="response_curve")config.response_curve=value;else if(key=="collisions")config.collisions=value!=0;}
    sim.configure(config);sim.set_match(true);sim.match().configure(unsigned(prefs.duration));sim.duel().configure(prefs.difficulty);sim.team().formation=static_cast<futebol::gameplay::Formation>(prefs.formation);sim.team().auto_select=prefs.automatic;
    std::unique_ptr<SDL_Gamepad,decltype(&SDL_CloseGamepad)> pad(nullptr,SDL_CloseGamepad);
    auto open_pad=[&](){int count=0; auto ids=SDL_GetGamepads(&count); if(ids&&count>0)pad.reset(SDL_OpenGamepad(ids[0]));SDL_free(ids);}; open_pad();
    auto launch=[&](int preset){if(sim.paused())return;sim.set_sandbox(false);auto& b=sim.ball();if(preset==0){b.reset();b.launch({12,0,0},{});}else if(preset==1){b.reset();b.launch({20,10,0},{});}else if(preset==2){b.reset();b.launch({20,8,0},{0,35,0});}else if(preset==3){b.reset({12,.11,3});b.launch({32,0,0},{});}else{b.reset({12,2,0});b.launch({32,1.25,0},{});}};
    using futebol::gameplay::Action;
    auto action=[&](Action a){sim.football_action(a);};
    auto switch_mode=[&](){bool was=sim.paused();if(sim.match().enabled)sim.set_team(true);else if(sim.team().enabled)sim.set_duel(true);else if(sim.duel().enabled)sim.set_sandbox(true);else if(sim.sandbox().enabled)sim.set_sandbox(false);else sim.set_match(true);sim.match().configure(unsigned(prefs.duration));sim.pause(was);};
    bool running=true,paused=false,focused=true; Uint64 prev=SDL_GetTicksNS(), last_title=prev; unsigned frames=0;

    auto save_prefs=[&](){
        prefs.camera=mode;prefs.zoom=zoom;prefs.sound=sound.enabled();
        prefs.difficulty=int(sim.duel().config.difficulty);prefs.formation=int(sim.team().formation);prefs.automatic=sim.team().auto_select;
        prefs.fullscreen=(SDL_GetWindowFlags(win.get())&SDL_WINDOW_FULLSCREEN)!=0;
        if(!prefFile.empty()){std::ofstream out(prefFile);if(out)prefs.write(out);}
    };
    auto show_menu=[&](){
        using namespace futebol::gameplay;
        const SDL_MessageBoxButtonData buttons[]={
            {SDL_MESSAGEBOX_BUTTON_RETURNKEY_DEFAULT,0,"Continuar"},
            {0,1,"Nova partida"},{0,2,"Treino 5x5"},{0,3,"Duelo"},{0,4,"Treino solo"},{0,5,"Laboratorio"},
            {0,6,"Duracao do tempo"},{0,7,"Som"},{0,8,"Tela cheia"},{0,9,"Troca automatica"},
            {SDL_MESSAGEBOX_BUTTON_ESCAPEKEY_DEFAULT,10,"Voltar"},{0,11,"Sair"}};
        const SDL_MessageBoxData dialog{SDL_MESSAGEBOX_INFORMATION,win.get(),"Futebol 2.0 - MVP","Escolha um modo ou configure o jogo.\nWASD: mover | J: passe | K: chute | L: lancamento | E: desarme\nF4: camera | F5: som | F6: cenario | F7: materiais | F9: Character Lab | F10: menu | P: pausa",int(sizeof(buttons)/sizeof(buttons[0])),buttons,nullptr};
        sim.pause(true);int id=-1;
        if(SDL_ShowMessageBox(&dialog,&id)){
            switch(id){
                case 1:sim.set_match(true);sim.reset();sim.match().configure(unsigned(prefs.duration));sim.match_begin();paused=false;break;
                case 2:sim.set_team(true);sim.reset();paused=false;break;
                case 3:sim.set_duel(true);sim.reset();paused=false;break;
                case 4:sim.set_sandbox(true);sim.reset();paused=false;break;
                case 5:sim.set_sandbox(false);sim.reset();paused=false;break;
                case 6:{
                    const SDL_MessageBoxButtonData times[]={{0,30,"30 s"},{0,60,"1 min"},{0,180,"3 min"},{0,300,"5 min"},{0,600,"10 min"},{SDL_MESSAGEBOX_BUTTON_ESCAPEKEY_DEFAULT,-1,"Voltar"}};
                    SDL_MessageBoxData box{SDL_MESSAGEBOX_INFORMATION,win.get(),"Duracao","Duracao de cada tempo (aplicada a nova partida).",6,times,nullptr};int seconds=-1;
                    if(SDL_ShowMessageBox(&box,&seconds)&&seconds>0){prefs.duration=seconds;sim.match().configure(unsigned(seconds));}
                    break;
                }
                case 7:sound.toggle();break;
                case 8:SDL_SetWindowFullscreen(win.get(),(SDL_GetWindowFlags(win.get())&SDL_WINDOW_FULLSCREEN)==0);break;
                case 9:sim.team().auto_select=!sim.team().auto_select;break;
                case 11:running=false;break;
                default:break;
            }
        }
        sim.pause(paused||!focused);prev=SDL_GetTicksNS();save_prefs();
    };
    show_menu();
    futebol::render::characters::Identity labIdentity;unsigned labHair=0;bool characterLab=false,animationLab=false,skeletonOnly=true;futebol::render::characters::AnimationPlayer labPlayer;float labOrbit=0,labElevation=.15f,labZoom=1;
    while(running){SDL_Event e; while(SDL_PollEvent(&e)){
        if(e.type==SDL_EVENT_QUIT)running=false;
        if(e.type==SDL_EVENT_KEY_DOWN&&!e.key.repeat&&e.key.scancode==SDL_SCANCODE_F9){characterLab=animationLab||!characterLab;animationLab=false;prev=SDL_GetTicksNS();continue;}
        if(e.type==SDL_EVENT_KEY_DOWN&&!e.key.repeat&&e.key.scancode==SDL_SCANCODE_F10){characterLab=!animationLab;animationLab=characterLab;prev=SDL_GetTicksNS();continue;}
        if(characterLab){if(e.type==SDL_EVENT_MOUSE_MOTION&&(e.motion.state&SDL_BUTTON_LMASK)){labOrbit+=e.motion.xrel*.003f;labOrbit-=std::floor(labOrbit);labElevation=std::clamp(labElevation+e.motion.yrel*.006f,-.35f,.85f);}if(e.type==SDL_EVENT_MOUSE_WHEEL)labZoom=std::clamp(labZoom+e.wheel.y*.1f,.65f,2.2f);if(e.type==SDL_EVENT_KEY_DOWN&&!e.key.repeat){if(e.key.scancode==SDL_SCANCODE_ESCAPE){characterLab=false;animationLab=false;prev=SDL_GetTicksNS();}if(animationLab){using futebol::render::characters::PlaybackState;auto key=e.key.scancode;if(key==SDL_SCANCODE_RIGHT)labPlayer.step(1);if(key==SDL_SCANCODE_LEFT)labPlayer.step(-1);if(key==SDL_SCANCODE_SPACE){if(labPlayer.state==PlaybackState::Playing)labPlayer.pause();else labPlayer.play();}if(key==SDL_SCANCODE_R)labPlayer.stop();if(key==SDL_SCANCODE_X)labPlayer.transition(labPlayer.clip==&futebol::render::characters::diagnostic_clip()?futebol::render::characters::rest_clip():labPlayer.clip==&futebol::render::characters::rest_clip()?futebol::render::characters::idle_clip():labPlayer.clip==&futebol::render::characters::idle_clip()?futebol::render::characters::walk_clip():labPlayer.clip==&futebol::render::characters::walk_clip()?futebol::render::characters::run_clip():labPlayer.clip==&futebol::render::characters::run_clip()?futebol::render::characters::sprint_clip():labPlayer.clip==&futebol::render::characters::sprint_clip()?futebol::render::characters::brake_clip():futebol::render::characters::diagnostic_clip(),.3f);if(key==SDL_SCANCODE_L)labPlayer.loop=!labPlayer.loop;if(key==SDL_SCANCODE_UP)labPlayer.set_speed(labPlayer.speed+.25f);if(key==SDL_SCANCODE_DOWN)labPlayer.set_speed(labPlayer.speed-.25f);}if(animationLab&&e.key.scancode==SDL_SCANCODE_S)skeletonOnly=!skeletonOnly;if(e.key.scancode==SDL_SCANCODE_1)labOrbit=0;if(e.key.scancode==SDL_SCANCODE_2)labOrbit=.25f;if(e.key.scancode==SDL_SCANCODE_3)labOrbit=.5f;if(e.key.scancode==SDL_SCANCODE_H)labHair=(labHair+1)%6;if(e.key.scancode==SDL_SCANCODE_B)labIdentity.beard=(labIdentity.beard+1)%5;if(e.key.scancode==SDL_SCANCODE_T)labIdentity.skin=(labIdentity.skin+1)%5;if(e.key.scancode==SDL_SCANCODE_C)labIdentity.hair=(labIdentity.hair+1)%5;if(e.key.scancode==SDL_SCANCODE_I)labIdentity.eyes=(labIdentity.eyes+1)%4;if(e.key.scancode==SDL_SCANCODE_G)labIdentity.keeper=1-labIdentity.keeper;if(e.key.scancode==SDL_SCANCODE_N)labIdentity.body=(labIdentity.body+1)%3;if(e.key.scancode==SDL_SCANCODE_M)labIdentity.height=(labIdentity.height+1)%3;if(e.key.scancode==SDL_SCANCODE_V)labIdentity.face=(labIdentity.face+1)%3;}continue;}
        if(e.type==SDL_EVENT_MOUSE_WHEEL)zoom=std::clamp(zoom+e.wheel.y*.05f,.65f,1.5f);
        if(e.type==SDL_EVENT_GAMEPAD_ADDED&&!pad)open_pad();
        if(e.type==SDL_EVENT_GAMEPAD_REMOVED&&pad&&SDL_GetGamepadID(pad.get())==e.gdevice.which){pad.reset();open_pad();}
        if(e.type==SDL_EVENT_WINDOW_FOCUS_LOST){focused=false;sim.pause(true);}
        if(e.type==SDL_EVENT_WINDOW_FOCUS_GAINED){focused=true;sim.pause(paused);prev=SDL_GetTicksNS();}
        if(e.type==SDL_EVENT_KEY_DOWN&&!e.key.repeat){if(e.key.scancode==SDL_SCANCODE_ESCAPE||e.key.scancode==SDL_SCANCODE_F10)show_menu();if(e.key.scancode==SDL_SCANCODE_1)mode=0;if(e.key.scancode==SDL_SCANCODE_2)mode=1;if(e.key.scancode==SDL_SCANCODE_3)mode=2;if(e.key.scancode==SDL_SCANCODE_F4)mode=3;if(e.key.scancode==SDL_SCANCODE_F6)mode=mode==4?3:4;if(e.key.scancode==SDL_SCANCODE_F7)renderer->toggleMaterials();if(e.key.scancode==SDL_SCANCODE_F8)sim.set_surface(static_cast<futebol::surface::Kind>((unsigned(sim.surface_kind())+1)%unsigned(futebol::surface::Kind::Count)));if(e.key.scancode==SDL_SCANCODE_F5)sound.toggle();if(e.key.scancode==SDL_SCANCODE_4)launch(3);if(e.key.scancode==SDL_SCANCODE_5)launch(4);if(e.key.scancode==SDL_SCANCODE_F2)switch_mode();if(e.key.scancode==SDL_SCANCODE_E)sim.duel_tackle();if(e.key.scancode==SDL_SCANCODE_RETURN){sim.match().configure(unsigned(prefs.duration));sim.match_begin();}if(e.key.scancode==SDL_SCANCODE_TAB)sim.team_switch();if(e.key.scancode==SDL_SCANCODE_F3)sim.team().formation=static_cast<futebol::gameplay::Formation>((static_cast<unsigned>(sim.team().formation)+1)%3);if(e.key.scancode==SDL_SCANCODE_SPACE||e.key.scancode==SDL_SCANCODE_K){if(sim.sandbox().enabled)action(Action::ShootBegin);else launch(1);}if(e.key.scancode==SDL_SCANCODE_J){if(sim.sandbox().enabled)action(Action::Pass);else launch(0);}if(e.key.scancode==SDL_SCANCODE_L){if(sim.sandbox().enabled)action(Action::Lob);else launch(2);}if(e.key.scancode==SDL_SCANCODE_B){if(sim.match().enabled)sim.match().configure(unsigned(prefs.duration));if(sim.sandbox().enabled)sim.restart_drill();else sim.ball().reset();}if(e.key.scancode==SDL_SCANCODE_T)trail=!trail;if(e.key.scancode==SDL_SCANCODE_F1)debug=!debug; if(e.key.scancode==SDL_SCANCODE_P){paused=!paused;sim.pause(paused||!focused);}if(e.key.scancode==SDL_SCANCODE_R){sim.reset();paused=false;sim.pause(!focused);}}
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
    if(characterLab){if(animationLab&&focused)labPlayer.advance(float(dt));int w=0,h=0;SDL_GetWindowSizeInPixels(win.get(),&w,&h);auto labPose=labPlayer.pose();renderer->drawCharacterLab(w,h,labOrbit,labElevation,labZoom,static_cast<futebol::render::characters::HairStyle>(labHair),labIdentity,animationLab,skeletonOnly,labPlayer.time,&labPose);SDL_GL_SwapWindow(win.get());SDL_SetWindowTitle(win.get(),animationLab?"Animation Lab | Espaco: play/pause | R: stop | X: trocar clipe | L: loop | setas: quadro/velocidade | S: modelo | mouse: orbita | F10/Esc: sair":"Character Lab | mouse: orbita | roda: zoom | 1/2/3: vistas | H: cabelo B: barba T: pele C: cor I: olhos V: rosto G: goleiro N: biotipo M: altura | F9/Esc: sair");continue;}
    sim.advance(dt,focused?futebol::Input{x,z,sprint}:futebol::Input{}); sound.update(sim); auto p=sim.interpolated();
    int width=0,height=0;SDL_GetWindowSizeInPixels(win.get(),&width,&height);renderer->draw(width,height,float(p.x),float(p.z),mode,zoom,sim.ball(),sim.alpha(),trail,sim.facing(),sim.state().velocity,debug,sim.sandbox().enabled&&sim.sandbox().controlled(),&sim.duel(),&sim.team(),sim.state(),std::clamp(float(dt),0.f,.1f),sim.particles(),sim.surface_kind());SDL_GL_SwapWindow(win.get());
    ++frames;if(now-last_title>=250000000ULL){char title[240];if(sim.match().enabled){auto& m=sim.match();const char* phases[]={"ENTER inicia","Reposicao","Jogo","Intervalo - ENTER","Fim - ENTER novo"};const char* restarts[]={"Saida","Gol","Lateral","Escanteio","Tiro de meta"};unsigned time=m.elapsed_seconds();std::snprintf(title,sizeof(title),"Futebol 2.0 | %u x %u | T%u %02u:%02u | %s | %s | ENTER / B continua | F2 modo",sim.team().blue_goals,sim.team().red_goals,m.half,time/60,time%60,phases[static_cast<unsigned>(m.phase)],m.phase==futebol::gameplay::MatchPhase::Restart?restarts[static_cast<unsigned>(m.restart.kind)]:"");}else std::snprintf(title,sizeof(title),"Futebol 2.0 | %.0f FPS | ticks %u | %.1f m/s | %s | %s | placar %u x %u | potencia %.0f%% | TAB troca F3 tatica | F2 modo",frames/(double(now-last_title)/1e9),sim.state().ticks,futebol::magnitude(sim.state().velocity),sim.paused()?"PAUSA":"ATIVO",!sim.sandbox().enabled?"LAB":sim.sandbox().terminal()?"FIM":sim.sandbox().controlled()?"POSSE":sim.duel().rival_has_ball?"RIVAL":"LIVRE",sim.team().enabled?sim.team().blue_goals:sim.sandbox().goals,sim.team().enabled?sim.team().red_goals:sim.duel().red_goals,100*sim.sandbox().power);SDL_SetWindowTitle(win.get(),title);frames=0;last_title=now;}
    }
    save_prefs();return 0;
}
