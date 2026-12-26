#pragma once
#include "assembly.hpp"

// The starting line is at the beginning of the east straight.
// Distances here and in the road shader are in metres.
struct Circuit {
 static constexpr float straight=250, radius=85, arc=PI*radius, length=2*(straight+arc);
 static constexpr int sectors=24;
 float elapsed=0,previous=0,best=0;
 int next=1,laps=0;
 bool moving=false;V last=sample(0);
 static V sample(float distance){
  float s=fmodf(distance,length);
  if(s<straight)return {-327,0,-10-s};
  s-=straight;
  if(s<arc)return {-412+radius*cosf(s/radius),0,-260-radius*sinf(s/radius)};
  s-=arc;
  if(s<straight)return {-497,0,-260+s};
  float a=(s-straight)/radius;
  return {-412-radius*cosf(a),0,-10+radius*sinf(a)};
 }
 V goal()const{return sample(length*next/sectors);}
 static V right(float s){return (sample(s+1)-sample(s+length-1)).cross(Y).normalized();}
 void tick(V p,float dt){
  p.setY(0);
  V previousPosition=last;last=p;
  if(!moving&&(p-sample(0)).length2()>.04f)moving=true;
  if(!moving)return;
  elapsed+=dt;
  float s=length*next/sectors;
  V offset=p-goal(),side=right(s);
  // Only a forward passage between the markers counts.
  float forward=offset.dot(Y.cross(side));
  float prior=(previousPosition-goal()).dot(Y.cross(side));
  if(prior<0&&forward>=0){
   V crossing=previousPosition.lerp(p,-prior/(forward-prior));
   if(abs((crossing-goal()).dot(side))>=10.f)return;
   if(++next>sectors){
    ++laps;previous=elapsed;if(!best||best>previous)best=previous;
    next=1;elapsed=0;
   }
  }
 }
};
