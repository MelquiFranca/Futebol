#pragma once
#include <algorithm>
#include <cmath>
#include <istream>
#include <ostream>
#include <string>
namespace futebol {
struct Preferences {
 int camera=3, duration=180, difficulty=1, formation=0;
 double zoom=1;
 bool sound=true, automatic=true, fullscreen=false;
 void sanitize(){
    camera=std::clamp(camera,0,3);duration=std::clamp(duration,30,600);
    difficulty=std::clamp(difficulty,0,2);formation=std::clamp(formation,0,2);
    zoom=std::isfinite(zoom)?std::clamp(zoom,.65,1.5):1;
 }
 static Preferences read(std::istream& in){
    Preferences p;std::string line;
    while(std::getline(in,line)){
        auto sep=line.find('=');if(sep==std::string::npos)continue;
        auto key=line.substr(0,sep),value=line.substr(sep+1);
        try{
            size_t end=0;double n=std::stod(value,&end);
            if(end!=value.size()||!std::isfinite(n))continue;
            auto integer=[&](int lo,int hi){return int(std::clamp(n,double(lo),double(hi)));};
            if(key=="camera")p.camera=integer(0,3);
            else if(key=="duration")p.duration=integer(30,600);
            else if(key=="difficulty")p.difficulty=integer(0,2);
            else if(key=="formation")p.formation=integer(0,2);
            else if(key=="zoom")p.zoom=n;
            else if(key=="sound")p.sound=n!=0;
            else if(key=="automatic")p.automatic=n!=0;
            else if(key=="fullscreen")p.fullscreen=n!=0;
        }catch(...){}
    }
    p.sanitize();return p;
 }
 void write(std::ostream& out)const{
    out<<"version=1\ncamera="<<camera<<"\nduration="<<duration<<"\ndifficulty="<<difficulty<<"\nformation="<<formation<<"\nzoom="<<zoom<<"\nsound="<<sound<<"\nautomatic="<<automatic<<"\nfullscreen="<<fullscreen<<'\n';
 }
};
}
