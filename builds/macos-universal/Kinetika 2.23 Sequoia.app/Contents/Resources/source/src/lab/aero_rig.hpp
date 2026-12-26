#pragma once
#include "experiments.hpp"
#include "aero_model.hpp"
namespace Lab {
// Sweep the same section coefficients used by flight.inl at fixed airspeed.
inline bool aeroRig(const fs::path& dir,float speed,float area,float pressure,float temp){
 if(!isfinite(speed)||speed<1||speed>200||!isfinite(area)||area<.1f||area>100||
    !isfinite(pressure)||pressure<10000||pressure>150000||!isfinite(temp)||temp< -80||temp>60)
  throw runtime_error("Недопустимые параметры аэротрубы");
 Climate c;c.pressurePa=pressure;c.temperatureC=temp;
 float rho=c.airDensity(0),q=.5f*rho*speed*speed*area;
 auto f=output(dir/"aero.csv");
 f<<"angle_deg,speed_mps,area_m2,density_kg_m3,cl,cd,stall,lift_N,drag_N\n";
 bool ok=true;
 for(int deg=-30;deg<=30;deg++){
  float a=deg*PI/180,forward=speed*cosf(a),vertical=-speed*sinf(a);
  auto k=Aero::coefficients(forward,vertical,0);
  // Project the section force onto axes perpendicular and parallel to flow.
  float lift=q*k.cl,drag=q*k.cd;
  ok&=isfinite(lift)&&isfinite(drag)&&drag>=0;
  f<<deg<<","<<speed<<","<<area<<","<<rho<<","<<k.cl<<","<<k.cd<<","<<k.stall<<","<<lift<<","<<drag<<"\n";
 }
 output(dir/"aero-result.csv")<<"speed_mps,area_m2,pressure_pa,temp_c,density_kg_m3,pass\n"<<speed<<","<<area<<","<<pressure<<","<<temp<<","<<rho<<","<<int(ok)<<"\n";
 return ok;
}
}
