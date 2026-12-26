#pragma once
#include "heights.hpp"
struct Climate {
 bool towers=true;
 bool indoors(V p)const{return towers&&Heights::ceiling(p)<1000;}
 int weather=0,wind=0,gustLevel=1;
 bool cycle=true,variable=true;
 float hour=13,time=0;
 float pressurePa=101325.f,temperatureC=20.f;
 float airDensity(float altitude)const{
  return 1.225f*clamp(pressurePa/101325.f,.05f,2.f)*
   (293.15f/(273.15f+clamp(temperatureC,-80.f,60.f)))*expf(-max(0.f,altitude)/8500.f);
 }
 static constexpr const char* names[]={"Ясно","Дождь","Гроза","Туман","Снег"};
 static constexpr int presets[]={0,5,13,24};
 float wet()const{return weather==1?.72f:weather==2?1.f:weather==4?.5f:0.f;}
 float cloud()const{return weather==0?0.f:weather==2?.96f:weather==3?.83f:.72f;}
 float sun()const{return sat(.5f+2.13f*sinf((hour-6.f)*PI/12));}
 // Bearing points downwind, clockwise from -Z. One shared clock drives
 // the pressure field, indicators and material carried through the air.
 float bearing=PI*.5f,rate=0,targetRate=.045f,remaining=13,mean=-1;
 V advection=O;
 float turbine=0,spin=0;
 unsigned state=0x5cf352bd;
 float randomUnit(){
  state=state*1664525u+1013904223u;
  return float(state>>8)/16777216.f;
 }
 void point(float rad){
  bearing=remainderf(rad,2*PI);
  variable=false;rate=0;
 }
 int degrees()const{return (360+int(roundf(bearing*RAD2DEG)))%360;}
 V direction()const{return {sinf(bearing),0,-cosf(bearing)};}
 float requested()const{return float(wind)+(weather==2&&gustLevel?9.f:0.f);}
 float gust()const{
  float wave=.154f*sinf(time*1.59f)+.104f*sinf(time*.39f)+.046f*sinf(time*2.813f);
  return (mean<0?requested():mean)*(1+wave*gustLevel*(weather==2?1.26f:1.f));
 }
 float heightFactor(float y)const{
  return 1+.34f*(1-expf(-max(0.f,y-2)*.012f));
 }
 V flow()const{return direction()*gust();}
 V at(V p)const{
  if(indoors(p)||(!wind&&mean<=0&&weather!=2))return O;
  return flow()*heightFactor(p.y());
 }
 float grip(V p)const{
  if(indoors(p))return 1;
  if(temperatureC<=0&&wet()>.1f)return .26f;
  return weather==4?.52f:1-.32f*wet();
 }
 void step(float dt){
  time+=dt;if(cycle)hour=fmodf(hour+dt/20.f,24.f);
  // A changing prevailing direction with shorter gusts. Vary the rate
  // instead of choosing a new compass angle on each change of weather.
  if(variable){
   remaining-=dt;
   if(remaining<=0){
    remaining=7.f+randomUnit()*15.f;
    float sign=randomUnit()>.48f?1.f:-1.f;
    targetRate=sign*(.019f+.055f*randomUnit());
   }
   rate+=(targetRate-rate)*(-expm1f(-dt*.52f));
   float flutter=.023f*gustLevel*(sinf(time*.786f)+.57f*sinf(time*1.79f));
   bearing=remainderf(bearing+dt*(rate+flutter)*(weather==2?1.37f:1.f),2*PI);
  }
  float goal=requested();
  if(mean<0)mean=goal;
  mean+=(goal-mean)*(-expm1f(-dt*2.8f));
  if(abs(mean-goal)<.002f)mean=goal;
  advection+=flow()*dt;
  spin+=(min(2.16f,gust()*.128f)-spin)*(-expm1f(-dt*.72f));
  turbine=remainderf(turbine+dt*spin,2*PI);
 }
 Str stamp()const{
  int n=int(hour*60);
  return Str(n<600?"0":"")+num(n/60)+":"+(n%60<10?"0":"")+num(n%60);
 }
};
