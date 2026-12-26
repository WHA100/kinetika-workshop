#pragma once
#include "base.hpp"
// Reversal counting with a dead band. Each completed half-cycle contributes
// to a simple S-N damage estimate. Strain and endurance are dimensionless.
struct FatigueCycle {
 float extreme=0,turn=0,damage=0;
 int direction=0,halfCycles=0;
 bool observe(float strain,float endurance){
  if(!isfinite(strain)||!isfinite(endurance)||endurance<=0)return damage>=1;
  float band=endurance*.05f;
  if(!direction){
   if(strain>turn+band){direction=1;extreme=strain;}
   else if(strain<turn-band){direction=-1;extreme=strain;}
   return damage>=1;
  }
  if(direction>0&&strain>extreme){extreme=strain;return damage>=1;}
  if(direction<0&&strain<extreme){extreme=strain;return damage>=1;}
  if((direction>0&&strain<extreme-band)||(direction<0&&strain>extreme+band)){
   float amplitude=abs(extreme-turn)*.5f;
   if(amplitude>endurance){
    float r=amplitude/endurance,r2=r*r;
    damage=min(1.f,damage+r2*r2/2000.f);
   }
   ++halfCycles;turn=extreme;extreme=strain;direction=-direction;
  }
  return damage>=1;
 }
};
