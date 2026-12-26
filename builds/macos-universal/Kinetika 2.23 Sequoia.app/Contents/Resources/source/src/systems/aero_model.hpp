#pragma once
#include <cmath>
#include <algorithm>
namespace Aero {
struct Coeff {float cl,cd,alpha,stall;};
inline Coeff coefficients(float fwd,float vertical,float incidence,float flapDrag=0){
 auto sat=[](float x){return std::clamp(x,0.f,1.f);};
 float alpha=incidence-std::atan2(vertical,std::max(.1f,std::abs(fwd)));
 float stall=sat((std::abs(alpha)-.29f)/.46f);
 float cl=std::clamp(5.15f*alpha,-1.47f,1.47f)*(1-stall)+.58f*std::sin(alpha*2)*stall;
 if(fwd<0)cl*=.17f;
 float cd=.026f+.069f*cl*cl+1.12f*std::sin(alpha)*std::sin(alpha)+flapDrag;
 return {cl,cd,alpha,stall};
}
}
