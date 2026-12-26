void hangar(int t){
 const Q I=Q::getIdentity();
 zone=t<31?1:7;
 auto gear=[&](float x,float z,bool steer,float height){
  add(Kart,{x,.292,z},6,0,I,{.62,.864,.864});parts.back().mode=steer?2:3;
  float u=x*.32f,h=height-.29f;
  add(Strut,{x-u*.5f,.29f+h*.5f,z},6,0,Q(Z,atan2f(u,h))*Q(X,-PI/2),{.6,.6,hypotf(h,u)/1.81f});
 };
 if(t<31)add(Gyro,{0,1.21,.1},5);
 if(t==27||t==28){
  bool jet=t==28;int c=jet?4:1;
  add(jet?Skylance:Swift,{0,1.42,0},c);
  add(Seat,{0,1.61,jet?-1.03f:-.5f},6);
  if(jet){
   add(Turbo4,{0,1.41,.2},6);
   add(TankXL,{0,1.43,1.5},6);
  }else{
   add(Flux,{0,1.48,-1.62},6);
   add(Battery,{0,1.35,.49},6,0,I,{.74,1,1});
   add(Pusher,{0,1.41,-3.11},6,0,I,{1.44,1.44,1});parts.back().mode=2;
   add(Fin,{0,2.045,2.74},1);
  }
  for(int s:{-1,1}){
   if(jet){
    add(s<0?SweepL:SweepR,{2.41f*s,1.445,.676},4);
    add(Jet,{s*.67f,1.42,2.615},6);parts.back().mode=2;
    add(Fin,{s*.851f,2.109,2.49},4,0,Q(Z,-s*.31f),{1,1.42,1.36});
   }else{
    add(LongWing,{2.694f*s,1.44,-.487},1,0,s<0?Q(Y,PI):I);
    add(Flaps,{s*1.35f,1.417,.582},5);
   }
   gear(s*(jet?1.19f:1.027f),.86f,false,1.38);
  }
  add(Stabilizer,{0,1.642,jet?2.989f:2.646f},c,0,I,{jet?1.58f:1.06f,1,1.25});
  gear(0,jet?-2.13f:-1.858f,true,1.17);
  add(Airbrake,{0,1.76,1.38},6,0,I,{.53,1,1});
 }else if(t==29){
  add(Kite,{0,1.51,-.42},2);add(Seat,{0,1.51,-1.24},6);
  add(TailBoom,{0,1.747,3.421},2);
  add(MainRotor,{0,2.709,-.09},2);
  add(TailRotor,{.216,2.426,5.25},2,0,Q(Z,-PI/2));
  add(Flux,{0,1.665,-.162},2);add(Battery,{0,1.24,-.528},6);
  for(int s:{-1,1}){
   add(Skid,{s*.91f,.16,-.37},6,0,I,{.88,1,1.255});
   for(float z:{-1.11f,.43f})add(Strut,{s*.727f,.61,z},6,0,Q(Z,s*.396f)*Q(X,-PI/2),{.63,.63,.528});
  }
 }else if(t==30){
  add(Condor,{0,1.618,0},0);add(Seat,{0,1.642,-3.6},6);
  add(V8,{0,1.55,-.26},6);add(TankXL,{0,1.41,1.061},6);
  for(int s:{-1,1}){
   add(MainRotor,{0,3.27,s*3.054f},0,0,I,{.687,1,.687});
   for(int a:{-1,1})gear(a*1.109f,s*2.589f,s<0,1.45);
  }
 }else{
  bool heavy=t==32;float f=heavy?1.f:.804f;int c=heavy?6:1;
  auto part=[&](int k,V p,int color,V scale=ONE,int parent=0){
   return add(k,p*f,color,parent,I,scale*f);
  };
  part(Bastion,{0,1.018,0},c);
  part(Seat,{0,1.10,-1.315},6);
  part(heavy?Diesel:Turbo4,{0,1.071,1.372},6);
  part(Tank,{0,1.026,.041},6);
  for(int s:{-1,1}){
   part(Treads,{s*1.345f,.536,0},c);
   for(int n=-3;n<=3;n++){
    part(Kart,{s*1.345f,.433f,n*.712f},c,{1.362,1.281,1.281});
    parts.back().mode=1;
   }
  }
  int tower=part(Rotor,{0,1.582,-.215},6);
  part(Citadel,{0,2.108,-.199},c,heavy?ONE:V(.832,.903,.823),tower);
  int pivot=part(Hinge,{0,2.156,heavy?-1.607f:-1.311f},6,ONE,tower);
  float q=heavy?1:.724;
  part(Bore,{0,2.156,(heavy?-1.607f:-1.311f)-1.81f*q},c,ONE*q,pivot);
  if(heavy){
   for(int s:{-1,1})for(int n=-2;n<=2;n++)
    add(Armor,V(s*1.704f,1.051,n*1.003f),6,0,Q(Z,s*1.38f),{.51,1,1.18});
  }else part(Beacon,{.468,2.678,.337},0,{.855,.855,.855},tower);
 }
}
