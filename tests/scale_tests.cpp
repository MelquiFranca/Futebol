#include <initializer_list>
#include "renderer/scale_lab.hpp"
#include <cassert>
#include <cmath>
#include <cstdio>
using namespace futebol::render;
static ScaleLab lab;
static MatchActorMesh mesh;
int main(){
 for(unsigned h:{155u,180u,210u})for(unsigned a=0;a<=6;a++){
  lab.prepare(a,h);
  assert((lab.hit!=0)==(a>=5));
  float peak=0,gap=0;
  for(unsigned t=0;t<=240;t+=1){
   lab.draw(mesh,t);
   auto r=lab.report;
   assert(!mesh.overflow && r[20]==52.5f && r[21]==34 && r[22]==7.32f && r[23]==2.44f && r[24]==.11f);
   for(int i=0;i<28;i++)assert(std::isfinite(r[i]));
   for(int i:{0,4})if(r[i+1]<=.02f && r[i+3]>peak)peak=r[i+3];
   if(t==lab.hit)gap=r[9];
  }
  if(a==1)assert(peak<.05f);
  if(a==2||a==4)assert(peak<.09f);
  if(a==3)assert(peak<.16f);
  if(a>=5){
   assert(lab.hit==(a==5?115u:111u));
   assert(std::fabs(gap)<.02f);
   // Compare the boot to the ball before integration at the impulse.
   const auto& frame=lab.samples[lab.hit];
   assert(frame.ball.x>frame.measurementBall.x);
  }
  printf("%u %u peak %.1f mm hit %u gap %.1f cm\n",h,a,peak*1000,lab.hit,gap*100);
 }
}
