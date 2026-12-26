void series(int t){
 zone=t<=35?9:8;
 auto I=Q::getIdentity();
 if(t<=35){
  bool coupe=t==34,ev=t==35;
  int color=ev?7:coupe?5:3;
  float dz=ev?1.09f:coupe?.946f:1.f;
  V stretch(1,1,dz);
  add(DriftFrame,{0,.264,0},6,0,I,stretch);
  add(Scoop,{0,.569,-1.657f*dz},color,0,I,stretch);
  add(DriftRear,{0,.569,1.657f*dz},color,0,I,stretch);
  add(DriftDoors,{0,.569,0},color,0,I,stretch);
  add(SedanGlass+t-33,{0,coupe?1.116f:1.168f,.217f*dz},color,0,I,{1,coupe?.815f:1.f,dz});
  if(!ev)add(Spoiler,{0,coupe?1.274f:1.423f,2.083f*dz},coupe?6:3);
  if(ev){
   for(int s:{-1,1})add(Flux,{0,.474f,s*1.46f},6);
   add(PackXL,{0,.393,.24},6,0,I,{1,.587,1});
  }else{
   add(coupe?V8:Turbo4,{0,.556,-1.44f*dz},6,0,I,{1,.795,.913});
   add(Tank,{0,.553,1.448},6);
  }
  for(int s:{-1,1}){
   add(Forged,{s*.851f,.357,-1.456f*dz},coupe?6:1,0,I,{.82,.98,.98});
   parts.back().mode=ev?4:2;
   add(Forged,{s*.867f,.357,1.456f*dz},coupe?6:1,0,I,{.86,.98,.98});
   parts.back().mode=1;
   add(Seat,{s*.358f,.76,.213},6,0,Q(X,.11f),{.88,.925,.89});
  }
  add(Dash,{-.108,.866,-.386},6);
  return;
 }
 bool giant=t==36,bus=t==38;
 int color=giant?4:bus?1:2;
 float h=giant?1.325f:.794f;
 add(TruckFrame,{0,h,bus?1.991f:0},6,0,I,{1,1,bus?1.61f:1.f});
 add(TruckCab,{0,h+1.293f,-2.073},color);
 add(Seat,{-.528f,h+1.664f,-2.44},6);
 add(Dash,{-.415f,h+1.679f,-2.933},6);
 add(giant?Blower:bus?Flux:Diesel,{0,h+.414f,-1.93},6);
 if(bus){
  add(Flux,{0,h+.34f,5.602},6);
  add(PackXL,{0,h+.233f,1.366},6);
  add(Transit,{0,h+1.299f,5.195},color);
 }else add(TankXL,{0,h+.294f,.337},6);
 if(!giant)add(bus?Transit:Parcel,{0,h+1.299f,1.12},color);
 else{
  add(Cargo,{0,h+.477f,1.236},4,0,I,{1.71,1.72,2.47});
  add(Beacon,{0,h+2.754f,-2.132},0);
 }
 for(int s:{-1,1}){
  if(giant){
   for(float z:{-2.38f,0.f,2.38f})add(DesertWheel,{s*1.548f,1.025,z},1,0,I,{1.61,1.83,1.83});
  }else for(float z:{-2.054f,bus?5.83f:2.097f})add(TruckTire,{s*1.091f,.569f,z},6);
 }
}
