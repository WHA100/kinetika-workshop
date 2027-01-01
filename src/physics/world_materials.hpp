#pragma once
#include "base.hpp"
namespace WorldPhysics {
 inline bool deepPool(V p){return p.x()>=550.5f&&p.x()<=589.5f&&p.z()>=-364.5f&&p.z()<=-325.5f;}
 inline bool pool(V p){return deepPool(p)||(p.x()>=512&&p.x()<=548&&p.z()>=-324&&p.z()<=-296);}
 inline float waterHeight(V p,float t){
  return (deepPool(p)?7.1f:1.2f)+.075f*sinf(.72f*p.x()+.43f*p.z()+1.3f*t)+.042f*sinf(.34f*p.z()-.87f*t);
 }
 // The orbital velocity at the surface matches the time derivative of
 // the two wave terms. Both decay with depth. A slow current remains.
 inline V waterCurrent(V p,float t){
  float depth=max(0.f,(deepPool(p)?7.1f:1.2f)-p.y());
  float a=.72f*p.x()+.43f*p.z()+1.3f*t,b=.34f*p.z()-.87f*t;
  float u=.075f*1.3f*expf(-.839f*depth),w=.042f*.87f*expf(-.34f*depth);
  return V(.38f*sinf(t*.43f)-.858f*u*sinf(a),u*cosf(a)-w*cosf(b),
           .22f*cosf(.31f*t)-.513f*u*sinf(a)+w*sinf(b));
 }
 inline float submerged(float lo,float hi,float surface){
  return clamp((surface-lo)/max(.001f,hi-lo),0.f,1.f);
 }
 inline float soilRut(float old,float load,float speed,float dt){
  return min(.24f,old+max(0.f,dt)*max(0.f,load)*.000015f*(1+min(3.f,abs(speed)*.06f)));
 }
}
