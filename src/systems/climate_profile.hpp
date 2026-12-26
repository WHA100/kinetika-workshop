#pragma once
#include "climate.hpp"
#include <fstream>
#include <filesystem>
namespace Profiles {
inline bool save(const std::filesystem::path& path,const Climate& c){
 std::error_code ec;std::filesystem::create_directories(path.parent_path(),ec);if(ec)return false;
 std::ofstream f(path.string()+".tmp");
 f<<"KINETIKA_CLIMATE1 "<<c.weather<<" "<<c.wind<<" "<<c.gustLevel<<" "<<int(c.variable)<<" "<<int(c.cycle)<<" "<<c.bearing<<" "<<c.hour<<" "<<c.pressurePa<<" "<<c.temperatureC<<"\n";
 f.close();if(!f)return false;std::filesystem::rename(path.string()+".tmp",path,ec);return !ec;
}
inline bool load(const std::filesystem::path& path,Climate& c){
 std::ifstream f(path);std::string magic;Climate v=c;int variable,cycle;
 if(!(f>>magic>>v.weather>>v.wind>>v.gustLevel>>variable>>cycle>>v.bearing>>v.hour>>v.pressurePa>>v.temperatureC)||magic!="KINETIKA_CLIMATE1")return false;
 if(v.weather<0||v.weather>4||v.wind<0||v.wind>40||v.gustLevel<0||v.gustLevel>2||variable<0||variable>1||cycle<0||cycle>1||
 !std::isfinite(v.bearing)||std::abs(v.bearing)>6.29f||!std::isfinite(v.hour)||v.hour<0||v.hour>=24||
 !std::isfinite(v.pressurePa)||v.pressurePa<10000||v.pressurePa>150000||!std::isfinite(v.temperatureC)||v.temperatureC< -80||v.temperatureC>60)return false;
 f>>std::ws;if(!f.eof())return false;
 v.variable=variable;v.cycle=cycle;v.mean=-1;v.time=0;v.advection=O;v.state=0x5cf352bd;c=v;return true;
}
}
