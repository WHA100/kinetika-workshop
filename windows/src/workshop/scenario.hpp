#pragma once
#include <cmath>
#include <fstream>
#include <string>
#include <filesystem>
namespace Scenarios {
struct Scenario {
 bool enabled=false;
 unsigned seed=42;
 float startX=0,startY=0,startZ=0,cargoKg=100,timeLimit=120,distance=100;
 float targetX=0,targetZ=-100,radius=5;
 bool valid()const {
  auto bounded=[](float v,float lo,float hi){return std::isfinite(v)&&v>=lo&&v<=hi;};
  return bounded(startX,-10000,10000)&&bounded(startY,-1000,10000)&&bounded(startZ,-10000,10000)&&
   bounded(cargoKg,0,100000)&&bounded(timeLimit,1,86400)&&bounded(distance,1,20000)&&
   bounded(targetX,-10000,10000)&&bounded(targetZ,-10000,10000)&&bounded(radius,1,1000);
 }
 bool save(const std::string& path)const {
  if(!valid())return false;
  std::ofstream out(path+".tmp");out.precision(9);
  out<<"KINETIKA_SCENARIO2 "<<int(enabled)<<" "<<seed<<" "<<startX<<" "<<startY<<" "<<startZ<<" "<<cargoKg<<" "<<timeLimit<<" "<<distance<<" "<<targetX<<" "<<targetZ<<" "<<radius<<"\n";
  out.close();if(!out)return false;
  std::error_code ec;std::filesystem::rename(path+".tmp",path,ec);return !ec;
 }
 bool load(const std::string& path){
  std::ifstream in(path);std::string magic;Scenario s;int on;
  if(!(in>>magic>>on>>s.seed>>s.startX>>s.startY>>s.startZ>>s.cargoKg>>s.timeLimit>>s.distance)||(magic!="KINETIKA_SCENARIO1"&&magic!="KINETIKA_SCENARIO2")||(on!=0&&on!=1))return false;
  if(magic=="KINETIKA_SCENARIO2"){
   if(!(in>>s.targetX>>s.targetZ>>s.radius))return false;
  }else{s.targetX=s.startX;s.targetZ=s.startZ-s.distance;}
  if(!s.valid())return false;
  s.enabled=on!=0;
  in>>std::ws;if(!in.eof())return false;
  *this=s;return true;
 }
 enum class Result {Running,Success,Failed};
 Result arrival(float elapsed,float worldX,float worldZ,float deliveredKg,bool destroyed)const{
  if(!valid()||!std::isfinite(worldX)||!std::isfinite(worldZ)||!std::isfinite(elapsed)||!std::isfinite(deliveredKg)||destroyed||elapsed>timeLimit)return Result::Failed;
  if(std::hypot(worldX-targetX,worldZ-targetZ)<=radius&&deliveredKg>=cargoKg)return Result::Success;
  return elapsed>=timeLimit?Result::Failed:Result::Running;
 }
 Result evaluate(float elapsed,float travelled,float deliveredKg,bool destroyed)const{
  if(!valid()||!std::isfinite(elapsed)||!std::isfinite(travelled)||!std::isfinite(deliveredKg)||destroyed||elapsed>timeLimit)return Result::Failed;
  if(travelled>=distance&&deliveredKg>=cargoKg)return Result::Success;
  return elapsed>=timeLimit?Result::Failed:Result::Running;
 }
};
}
