#pragma once
#include <ostream>
namespace Lab {
// Stream one row per physical sample. Values are simulation state, in SI
// except explicitly named kW, kWh, litres and Celsius.
struct SystemsTelemetry {
 std::ostream& summary;
 std::ostream& parts;
 explicit SystemsTelemetry(std::ostream& s,std::ostream& p):summary(s),parts(p){
  summary<<"frame,sim_s,electrical_enabled,fluid_enabled,generated_kW,delivered_kW,charge_kW,discharge_kW,battery_kWh,fuel_L,leaked_L,consumed_L,ballast_L,flood_fraction,gas_loss_fraction,hydraulics_enabled,pressure_MPa,flow_Lmin,hydraulic_L,hydraulic_kW,pneumatics_enabled,air_pressure_MPa,free_air_L,compressor_kW,thermal_enabled,coolant_C,radiator_C,transferred_J,rejected_J\n";
  parts<<"frame,sim_s,kind,part_id,temperature_C,energy_kWh,volume_L,available_kW,remaining_stiffness\n";
 }
 void sample(const Simulation& s,int frame,float seconds){
  summary<<frame<<","<<seconds<<","<<int(s.electrical.enabled)<<","<<int(s.fluids.enabled)<<","
   <<s.electrical.generatedKW<<","<<s.electrical.deliveredKW<<","<<s.electrical.chargedKW<<","
   <<s.electrical.dischargedKW<<",";
  if(s.electrical.enabled)summary<<s.electrical.totalCharge();
  summary<<","<<s.litres<<",";
  if(s.fluids.enabled)summary<<s.fluids.leaked<<","<<s.fluids.consumed;
  else summary<<",";
  summary<<","<<s.ballastLitres<<","<<s.floodFraction<<","<<s.gasLoss<<","<<int(s.hydraulics.enabled)<<",";
  if(s.hydraulics.enabled)summary<<s.hydraulics.pressure<<","<<s.hydraulics.flow<<","<<s.hydraulics.fluidLitres<<","<<s.hydraulics.usedKW;
  else summary<<",,,";
  summary<<","<<int(s.pneumatics.enabled)<<",";
  if(s.pneumatics.enabled)summary<<s.pneumatics.pressure<<","<<s.pneumatics.airLitres<<","<<s.pneumatics.usedKW;
  else summary<<",,";
  summary<<","<<int(s.thermal.enabled)<<",";
  if(s.thermal.enabled)summary<<s.thermal.coolantC<<","<<s.thermal.radiatorC<<","<<s.thermal.transferredJ<<","<<s.thermal.rejectedJ;
  else summary<<",,,";
  summary<<"\n";
  for(auto& c:s.electrical.cells)if(s.electrical.enabled)
   parts<<frame<<","<<seconds<<",battery,"<<c.id<<",,"<<c.charge<<",,,\n";
  for(auto& t:s.fluids.tanks)if(s.fluids.enabled)
   parts<<frame<<","<<seconds<<","<<(t.kind?"coolant":"fuel")<<","<<t.id<<",,,"<<t.litres<<",,\n";
  for(auto& [id,temp]:s.motorTemperature)
   parts<<frame<<","<<seconds<<",motor,"<<id<<","<<temp<<",,,"<<s.electrical.available(id)<<",\n";
  for(auto& [id,node]:s.localHeat.nodes)if(node.initialized)
   parts<<frame<<","<<seconds<<",heated_part,"<<id<<","<<node.celsius<<",,,,"<<node.remaining<<"\n";
 }
};
}
