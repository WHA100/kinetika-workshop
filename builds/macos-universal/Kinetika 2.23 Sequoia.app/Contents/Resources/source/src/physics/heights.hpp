#pragma once
#include "assembly.hpp"
namespace Heights {
 constexpr int decks=16;
 constexpr float step=5.f,top=decks*step;
 inline bool nearby(V p){return p.x()>502&&p.x()<746&&p.z()>-457&&p.z()<164;}
 inline bool garage(V p){return p.x()>=606&&p.x()<=676&&p.z()>=-22&&p.z()<=70;}
 inline bool east(V p){return p.x()>=704&&p.x()<=740&&p.z()>=-22&&p.z()<=70;}
 inline bool board(V p){return abs(p.x()-666.f)<7.95f&&abs(p.z()-81)<10.94f;}
 inline int floorIndex(V p){return clamp(int(floorf((p.y()+.12f)/step)),0,decks);}
 inline float ceiling(V p){
  if(p.y()>=top-.02f)return 1.e4f;
  float dh=garage(p)?5:east(p)?10:0;
  if(!dh)return 1.e4f;
  return dh*(1+floorf((p.y()+.02f)/dh));
 }
 inline V spawn(int site){
  if(site>=1&&site<=decks)return {632.75f,site*step,47};
  if(site==17)return {721,top,48};
  if(site==18)return {649.25f,top,48};
  if(site==19)return {616.25f,top,48};
  if(site==20)return {666,0,81};
  if(site==21)return {535,80,-82};
  return spawnPoint(8);
 }
 inline int colour(int i){
  constexpr int tones[]={0xff8536,0x1ac7b4,0x4389ee,0xac6bea};
  return tones[((max(1,i)-1)/4)%4];
 }
 constexpr float catchRun=30,catchDrop=7;
 inline float landing(float d){return catchDrop*sat(1-d/catchRun);}
 inline Str title(int site){
  if(site==0)return "Въезд на парковку";
  if(site==17)return "Восточная башня";
  if(site==18)return "Каскад";
  if(site==19)return "Свободный прыжок";
  if(site==20)return "Грузовой лифт";
  if(site==21)return "Сброс с высоты";
  return site==decks?"Крыша":Str("Этаж ")+num(site+1);
 }
 struct Elevator {
  Body* deck=nullptr;
  int target=0;
  float height=0,speed=0;
  bool aboard(V p)const{return deck&&board(p)&&p.y()-height>-.18f&&p.y()-height<4.4f;}
  int callFloor(V p)const{
   if(!deck||abs(p.x()-666.f)>9.7f||aboard(p))return -1;
   if(p.z()>92.f&&p.z()<104.f&&p.y()<4.f)return 0;
   if(p.z()<49||p.z()>70.06f||p.y()>top+4)return -1;
   return floorIndex(p);
  }
  bool ready(int floor)const{return speed==0&&target==floor&&height==step*floor;}
  void command(int i){target=clamp(i,0,decks);}
  void advance(float dt,btDiscreteDynamicsWorld& world){
   if(!deck)return;
   float gap=target*step-height;
   if(!speed&&!gap)return;
   float want=copysignf(min(6.f,sqrtf(5.8f*abs(gap))),gap);
   speed=approach(speed,want,dt*3.2f);
   float delta=speed*dt;
   if(delta*gap>=0&&abs(delta)>=abs(gap)){height=target*step;speed=0;}
   else height+=delta;
   T t=deck->getWorldTransform();t.getOrigin().setY(height-.208f);
   deck->setWorldTransform(t);world.updateSingleAabb(deck);
  }
 };
}
