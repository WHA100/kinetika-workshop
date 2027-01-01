#pragma once
#include "physics.hpp"

// Slew limiting in simulation time. A short tap makes a small deflection,
// a held key still reaches full travel. Return to neutral is quicker.
struct Keyboard {
 Controls state{},out{};
 int style=1;
 static constexpr const char* labels[]={"Спортивный","Обычный","Плавный"};
 float duration()const{return style==0?.64f:style==2?1.52f:1.f;}
 void clear(){state=out={};}
 Controls sample(Controls raw,float dt,bool air,bool drift){
  auto axis=[&](float& x,float goal,float rise,float fall){
   bool release=abs(x)>abs(goal)||x*goal<0;
   float step=dt/(duration()*(release?fall:rise));
   x=approach(x,goal,step);
   // Smooth the start of the travel and ease into the end stops.
   return x*(.57f+.43f*abs(x)*(3.f-2.f*abs(x)));
  };
  out.gas=axis(state.gas,raw.gas,air?.37f:.22f,air?.21f:.14f);
  out.turn=axis(state.turn,raw.turn,air?.43f:drift?.223f:.31f,air?.26f:.155f);
  out.pitch=axis(state.pitch,raw.pitch,.48f,.245f);
  out.roll=axis(state.roll,raw.roll,.47f,.25f);
  out.fly=axis(state.fly,raw.fly,.47f,.30f);
  out.down=axis(state.down,raw.down,.43f,.27f);
  out.boost=axis(state.boost,raw.boost,.36f,.195f);
  out.lift=axis(state.lift,raw.lift,.34f,.19f);
  out.tilt=axis(state.tilt,raw.tilt,.32f,.16f);
  out.trim=axis(state.trim,raw.trim,.18f,.09f);
  out.slew=axis(state.slew,raw.slew,.35f,.17f);
  out.brake=axis(state.brake,raw.brake,.132f,.085f);
  out.hand=axis(state.hand,raw.hand,.096f,.074f);
  return out;
 }
};
