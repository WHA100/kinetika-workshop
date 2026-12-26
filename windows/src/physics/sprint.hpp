#pragma once
#include "assembly.hpp"

// Time a standing start along the runway. Interpolate both events within
// the fixed physics tick, using forward speed and distance along the strip.
struct Sprint {
 static constexpr float finish=402.336f, hundred=100.f/3.6f;
 float elapsed=0, split=0, trap=0, metres=0;
 bool moving=false, done=false, outside=false;
 void tick(V before,V after,float v0,float v1,float dt){
  if(done||outside)return;
  if(!moving&&v1<.05f)return;
  moving=true;
  if(abs(after.x()-130)>11.f||after.y()>4.5f||after.z()>161.f){outside=true;return;}
  float d0=160-before.z();
  metres=160-after.z();
  float fraction=1;
  if(metres>=finish&&metres>d0){
   fraction=sat((finish-d0)/(metres-d0));
   trap=3.6f*(v0+(v1-v0)*fraction);
   done=true;metres=finish;
  }
  if(!split&&v0<hundred&&v1>=hundred){
   float at=(hundred-v0)/(v1-v0);
   if(at<=fraction)split=elapsed+dt*at;
  }
  elapsed+=dt*fraction;
 }
};
