#pragma once
#include "base.hpp"
namespace WorldPhysics {
 inline bool deepPool(V p){return p.x()>=550.5f&&p.x()<=589.5f&&p.z()>=-364.5f&&p.z()<=-325.5f;}
 inline bool pool(V p){return deepPool(p)||(p.x()>=512&&p.x()<=548&&p.z()>=-324&&p.z()<=-296);}
 inline float waterHeight(V p,float t){
  return (deepPool(p)?7.1f:1.2f)+.075f*sinf(.72f*p.x()+.43f*p.z()+1.3f*t)+.042f*sinf(.34f*p.z()-.87f*t);
 }
 inline float submerged(float lo,float hi,float surface){
  return clamp((surface-lo)/max(.001f,hi-lo),0.f,1.f);
 }
 inline float soilRut(float old,float load,float speed,float dt){
  return min(.24f,old+max(0.f,dt)*max(0.f,load)*.000015f*(1+min(3.f,abs(speed)*.06f)));
 }
}
