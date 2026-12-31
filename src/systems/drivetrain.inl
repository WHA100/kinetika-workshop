// One transmission per motor type. They share the driven wheels, but keep
// their own rev limit, response, gear spacing and interrupted torque on shifts.
struct Drive {Motor spec;int gear=1;float shift=0,boost=0;};
vector<Drive> drives;
int gear=1,cylinders=0,limit=7000,primary=-1;
float turbo=0;
// Average parallel springs/reducers. A broken or disconnected module
// contributes no change to the original calibration.
vector<int> forgeGears,forgeSprings;
float moduleScale(const vector<int>& ids)const{
 float delta=0;
 for(int id:ids)if(auto p=plan.find(id);p&&connected(p->group())&&!broken.count(id))
  delta+=(p->forge.tune*.01f-1)*condition(id);
 return ids.empty()?1.f:1.f+delta/ids.size();
}
float supplied(const Motor& m)const{
 if(m.forgeId){
  auto p=plan.find(m.forgeId);
  if(!p||!connected(p->group())||broken.count(p->id)||litres<=0)return 0;
  float supply=fluids.enabled?float(fluids.available(p->id,0)>0):sat(1.6f*(available(Tank)+available(TankXL)));
  auto t=motorTemperature.find(p->id);
  float heat=t==motorTemperature.end()?1.f:MotorHeat::derate(t->second);
  if(electrical.enabled)for(const auto& wire:electrical.wires)
   if(wire.closed&&(wire.from==p->id||wire.to==p->id)){supply*=.75f;break;}
  return m.kw*condition(p->id)*supply*heat;
 }
 if((fluids.enabled||plan.thermal.enabled)&&m.cylinders){
  float p=0;
  for(auto& part:plan.parts)if(part.k==m.kind&&
      (fluids.enabled?fluids.available(part.id,0)>0:available(Tank)+available(TankXL)>0)&&litres>0){
   auto t=motorTemperature.find(part.id);
   float thermal=t==motorTemperature.end()?1.f:MotorHeat::derate(t->second);
   bool linked=false;
   if(electrical.enabled)for(auto& w:electrical.wires)if(w.closed&&(w.from==part.id||w.to==part.id)){linked=true;break;}
   p+=m.kw*condition(part.id)*(linked?.75f:1.f)*thermal;
  }
  return p;
 }
 if(electrical.enabled){
  float p=0;
  for(auto& part:plan.parts)if(part.k==m.kind){
   auto t=motorTemperature.find(part.id);
   float thermal=t==motorTemperature.end()?1.f:clamp((155.f-t->second)/45.f,0.f,1.f);
   if(m.cylinders){
    if(litres<=0)continue;
    bool linked=false;
    for(auto& w:electrical.wires)if(w.closed&&(w.from==part.id||w.to==part.id)){linked=true;break;}
    p+=m.kw*condition(part.id)*(linked?.75f:1.f)*thermal;
   }else p+=electrical.available(part.id)*condition(part.id)*thermal;
  }
  return p;
 }
 if((m.cylinders?litres:energy)<=0)return 0;
 float source=m.cylinders?available(Tank)+available(TankXL):available(Battery)+available(PackXL);
 return available(m.kind)*m.kw*sat(source*1.6f);
}
float electricPower()const{
 float p=0;for(auto& d:drives)if(!d.spec.cylinders)p+=supplied(d.spec);return p;
}
float power()const{
 float p=0;for(auto& d:drives)p+=supplied(d.spec);return p;
}
float transmission(float v,float throttle,float dt){
 float finalDrive=plan.transmission.ratio*moduleScale(forgeGears);
 v*=finalDrive;
 float total=0,strongest=0,target=0;
 primary=-1;
 for(auto& d:drives){
  auto& m=d.spec;
  float kw=supplied(m);if(!kw)continue;
  float ratio=m.gears==1?1.f:powf(m.top/m.first,1.f/(m.gears-1));
  float vmax=m.first*powf(ratio,d.gear-1);
  d.shift=max(0.f,d.shift-dt);
  if(!d.shift&&m.gears>1){
   if(v>vmax*.952f&&d.gear<m.gears){d.gear++;vmax*=ratio;d.shift=m.kind==V12?.073f:m.kind==Diesel?.21f:.128f;}
   else if(v<vmax*.75f/ratio&&d.gear>1){d.gear--;vmax/=ratio;d.shift=.088f;}
  }
  float fraction=v/vmax;
  float speed=m.cylinders?max(fraction,.137f+.256f*throttle):fraction;
  float curve=1;
  if(m.cylinders){
   float peak=m.forgeId?m.peak:m.kind==Diesel?.49f:m.kind==V12?.84f:.71f;
   curve=clamp(1-1.11f*(speed-peak)*(speed-peak),.42f,1.f);
   if(m.boostBar>0||m.kind==Turbo4||m.kind==Diesel){
    float request=throttle*sat((speed-.21f)*3.2f);
    d.boost=approach(d.boost,request,dt*(request>d.boost?1.64f:3.3f));
    curve*=m.forgeId?(1+.81f*m.boostBar*d.boost)/(1+.81f*m.boostBar):.58f+.42f*d.boost;
   }
  }
  float force=min(kw*max(m.pull,965.f/m.first)*(m.first/vmax)*curve,kw*(m.cylinders?899.f:961.f)/max(v,1.f));
  total+=force*(d.shift>0?.27f:1.f)*sat((1.034f-fraction)*21.f);
  if(kw>strongest){
   strongest=kw;gear=d.gear;limit=m.limit;cylinders=m.cylinders;
   primary=m.kind;turbo=d.boost;target=m.limit*sat(speed);
  }
 }
 rpm=approach(rpm,target,dt*limit*3.4f);
 return total*finalDrive*plan.transmission.efficiency;
}
