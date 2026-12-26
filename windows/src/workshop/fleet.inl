// Each axle belongs to its own chassis. Coordinates are in the editor frame.
// Loaded trailers use a common pivot, with no dependency on part order.
void fleet(int t){
 zone=7;
 if(t==18){
  preset(16);design=t;
  for(auto& a:parts){
   if(a.k==Outrigger){
    a.q=Q(Y,PI/4)*a.q;a.p=quatRotate(a.q,{1.224,1.061,0});
   }
   a.paint=3;
  }
  for(int s:{-1,1}){
   float x=s*1.392f;V size(.71,.74,.71);
   add(Bell,{x,.83,0},4,0,Q::getIdentity(),size);parts.back().mode=1;
   add(Stage,{x,2.46,0},4,0,Q::getIdentity(),size);
   add(Cap,{x,4.35,0},4,0,Q::getIdentity(),size);
   add(VaneFin,{s*2.444f,2.1,0},4,0,Q(Y,s*PI/2));
  }
  return;
 }
 if(t==21){
  preset(11);design=t;zone=1;
  erase_if(parts,[](auto& a){return a.k==Rack||a.k==Crate||a.k==Beacon;});
  for(auto& a:parts){
   a.paint=5;
   if(a.k==HeavyLift)a.p.setY(1.81f);
   if(a.k==Truss)a.p.setY(1.7f);
  }
  for(int s:{-1,1}){
   add(Wing,{s*2.35f,1.172,0},3);
   add(Duct,{s*.811f,1.176,2.063},3);
   add(Fin,{s*.70f,2.258,1.883},3);
  }
  add(Stabilizer,{0,2.195,2.26},3);
  return;
 }
 if(t==22){
  zone=4;
  add(DesertFrame,{0,.772,-.061},0);
  add(DesertCage,{0,1.296,.291},0);
  add(DesertPanels,{0,.847,-.575},0);
  add(DesertRear,{0,1.121,1.479},0);
  for(int z:{-1,1}){
   add(LongTravel,{0,.839f,z*1.297f+.012f},6);
   for(int s:{-1,1})add(DesertWheel,{s*1.344f,.562f,z*1.297f},0);
  }
  add(Seat,{0,1.059,.192},6);
  add(Dash,{0,.994,-.468},6,0,Q::getIdentity(),{.802,.95,.925});
  add(Turbo4,{0,.937,1.287},6);
  add(Tank,{0,.73,-1.172},6,0,Q::getIdentity(),{.715,.725,.95});
  return;
 }
 if(t==17){
  preset(0);design=t;zone=2;
  for(auto& a:parts)a.paint=2;
  add(Cushion,{0,.73,-2.564},0);
  add(Roof,{0,2.12,0},2);add(Beacon,{0,2.33,0},1);
  return;
 }
 if(t==16){
  zone=1;
  add(Bell,{0,.962,0},0);
  add(Stage,{0,3.15,0},0);
  add(Cap,{0,5.734,0},0);
  add(Gyro,{0,4.39,0},3);
  add(Seat,{0,3.57,0},6);
  for(int i=0;i<4;i++){
   Q q(Y,i*PI/2);add(Outrigger,quatRotate(q,{1.224,1.061,0}),0,0,q);
  }
  for(int s:{-1,1})add(VaneFin,{0,2.207f,s*1.312f},0,0,Q(Y,s>0?0:PI));
  return;
 }
 bool train=t==15||t==20,dump=t==14;
 int color=train?2:dump?1:t==12?0:3;
 auto axle=[&](float z,int id,int mode){
  for(int s:{-1,1}){
   add(train?RailWheel:TruckTire,{s*(train?.76f:1.132f),train?.48f:.626f,z},color,id);
   parts.back().mode=mode;
  }
 };
 if(train)zone=6;
 add(TruckFrame,{0,.966,0},6);
 add(TruckCab,{0,2.546,-2.178},color);
 add(Seat,{-.49,2.87,-2.03},6);
 add(Dash,{-.32,2.534,-2.837},6);
 add(Beacon,{0,4.103,-1.772},1);
 add(Diesel,{0,1.705,train?.36f:-2.23f},color);
 add(TankXL,{0,1.473,train?1.99f:-.498f},6);
 for(int s:{-1,1})add(Stack,{s*.999f,2.514,-.786},6);
 axle(-2.324,0,train?1:4);
 if(train||dump)axle(-.955,0,train?1:4);
 axle(1,0,1);axle(2.38,0,1);
 add(TailLamp,{0,.919,3.321},4);
 if(train){
  for(float z:{-1.64f,1.69f})add(Bogie,{0,.575f,z},6);
 }else{
  add(Mudguards,{0,1.085,1.69},color);
  if(dump)add(Mudguards,{0,1.085,-1.64},color);
 }
 if(t==19){
  zone=1;
  add(Cargo,{0,1.425f,1.801f},4,0,Q::getIdentity(),{1.42,1.12,1.97});
  add(BoostTank,{0,1.57,.663},3);
  for(int i=0;i<5;i++)add(Rocket,{(i-2)*.582f,1.796,2.915},i%2?6:4);
  add(Spoiler,{0,2.367,2.569},4,0,Q::getIdentity(),{1.5,1,1});
  return;
 }
 if(t==23){
  int base=add(Rotor,{0,1.431,1.625},1,0,Q::getIdentity(),{1.85,1.48,1.85});
  add(Block,{0,2.013,1.625},6,base,Q::getIdentity(),{1.28,1.55,1.65});
  int pivot=add(Hinge,{0,2.572,1.625},1,base,Q::getIdentity(),{1.72,1.24,1.24});
  add(Truss,{0,2.572,4.431},1,pivot,Q::getIdentity(),{1.18,1.18,1.5});
  add(Ballast,{0,2.572,.486},6,pivot,Q::getIdentity(),{1.67,1.52,1.71});
  add(Beam,{0,2.572,.996},1,pivot);
  add(Ram,{0,2.103,7.14},1,pivot,Q(X,PI));
  int hook=parts.back().id;
  add(Fork,{0,1.524,7.387},6,hook,Q(Y,PI));
  return;
 }
 if(dump){
  int hinge=add(Hinge,{0,1.367,3.071},6);
  add(Tipper,{0,2.091,1.374},1,hinge);
  // A loose load rests on the open bed. It can tumble out under gravity.
  add(Cushion,{0,2.289,.279},0,hinge);parts.back().mode=1;
  add(Cushion,{0,2.289,1.811},2,hinge);parts.back().mode=1;
  return;
 }
 if(train){
  add(Hood,{0,2.167,1.093},color,0,Q(Y,PI),{1.45,3.38,3.56});
  for(int s:{-1,1})add(Beam,{s*1.126f,1.287,1.056},1,0,Q::getIdentity(),{1,.85,2.23});
  add(Lights,{0,3.787,-3.365},5);
 }
 int parent=0;
 for(int i=0;i<(t==12||t==20?1:2);i++){
  bool semi=!train&&!i;
  float pivot=train?4.166f+i*9.02f:!i?2.16f:9.33f;
  float z=semi?4.843f:pivot+4.517f;
  float deck=semi?1.686f:train?1.175f:1.432f;
  parent=add(semi?Hitch:Drawbar,{0,semi?1.304f:1.158f,pivot},6,parent);
  add(Deck,{0,deck,z},color,parent);
  if(!semi)axle(z-2.612f,parent,3);
  if(train)axle(z-1.42f,parent,3);
  axle(z+1.391f,parent,3);axle(z+2.771f,parent,3);
  if(train){
   add(Bogie,{0,.575f,z-2.016f},6,parent,Q::getIdentity(),{1,1,.864});
   add(Bogie,{0,.575f,z+2.081f},6,parent);
  }else add(Mudguards,{0,1.085,z+2.081f},6,parent);
  add(SideRail,{0,deck-.547f,z-.896f},color,parent,Q::getIdentity(),{1,1,semi?1.14f:.64f});
  if(t==20){
   for(int j=-1;j<=1;j++){
    add(Cushion,{0,1.948f,z+j*1.815f},j==0?1:3,parent);
    parts.back().mode=1;
   }
   return;
  }
  bool tank=(t==13||(train&&i==1));
  add(tank?Cistern:Freight,{0,deck+(tank?1.405f:1.466f),z},tank?4:t==12?3:0,parent);
 }
}
