#pragma once
namespace Forge {
inline constexpr const char* shapes[]={"cylinder","block","extrude","revolve","sweep","boolean","array","loft","engine","piston"};
inline constexpr const char* materials[]={"","steel","aluminum","polymer","glass"};
}
#include "forge_parser.hpp"
namespace Forge {
inline void emitPattern(ostream& f,const ForgePattern& p){
 if(!p.count)return;
 f<<"  place(count: "<<p.count<<", axis: "<<"XYZ"[p.axis];
 if(p.step)f<<", step: "<<p.step;
 f<<", x: "<<p.x<<", y: "<<p.y<<", z: "<<p.z<<")\n";
}
inline Str fullRecipe(const ForgeSpec& value){
 auto s=value;normalize(s);
 ostringstream f;f.imbue(locale::classic());
 f<<"part "<<quoted(s.name)<<" {\n material "<<materials[s.material]
  <<"\n geometry {\n  "<<shapes[s.shape]<<" width "<<s.width<<" height "<<s.height<<" length "<<s.length
  <<" wall "<<s.wall<<" hollow "<<int(s.hollow)<<" count "<<s.count;
 if(s.pin)f<<" pin "<<s.pin;
 if(s.groove)f<<" groove "<<s.groove;
 if(s.cavity)f<<" cavity "<<s.cavity;
 f<<"\n";
 for(auto& op:s.ops)f<<"  "<<(op.subtract?"subtract":"union")<<" "<<shapes[op.shape]
  <<" axis "<<"XYZ"[op.axis]<<" offset "<<op.x<<" "<<op.y<<" "<<op.z
  <<" width "<<op.width<<" height "<<op.height<<" length "<<op.length<<"\n";
 f<<" }\n module "<<s.module<<" tune "<<s.tune;
 if(s.pump)f<<" pump "<<s.pump;
 f<<"\n motor cylinders "<<s.cylinders<<" layout "<<s.layout<<" bore "<<s.bore<<" stroke "<<s.stroke
  <<" compression10 "<<s.compression<<" rpm "<<s.rpm<<" boost100 "<<s.boost<<"\n";
 if(s.grid||s.strength!=100||!s.thermal){
  f<<" physics { strength "<<s.strength<<" thermal "<<int(s.thermal);
  if(s.grid)f<<" resolution "<<s.grid<<"mm";
  f<<" }\n";
 }
 for(auto& c:s.connectors)f<<" connector "<<quoted(c.name)<<" { type "<<c.type<<" axis "<<"XYZ"[c.axis]<<" x "<<c.x<<" y "<<c.y<<" z "<<c.z<<" }\n";
 emitPattern(f,s.pattern);
 f<<"}";
 return f.str();
}
inline Str compact(const ForgeSpec& value){
 auto s=value;normalize(s);
 if(!s.ops.empty()||!s.connectors.empty()||s.pin||s.groove||s.cavity||s.grid||s.strength!=100||!s.thermal)return fullRecipe(s);
 ostringstream f;f.imbue(locale::classic());
 f<<"part "<<quoted(s.name)<<" {\n  material "<<materials[s.material]<<"\n  geometry {\n    "<<shapes[s.shape]<<"(";
 if(s.shape==8){
  constexpr const char* layouts[]={"inline","V","boxer"};
  f<<"cylinders: "<<s.cylinders<<", layout: "<<layouts[s.layout]<<", bore: "<<s.bore
   <<", stroke: "<<s.stroke<<",\n           compression: "<<s.compression*.1<<", rpm: "<<s.rpm<<", boost: "<<s.boost*.01;
 }else{
  f<<"width: "<<s.width<<", height: "<<s.height<<", length: "<<s.length;
  if(s.hollow)f<<", hollow: true";
  if(s.hollow||s.wall!=5)f<<", wall: "<<s.wall;
  if(s.count!=6)f<<", count: "<<s.count;
 }
 f<<")\n  }\n";
 if(s.module>=2||s.tune!=100){
  f<<"  module "<<modules[s.module]<<" tune "<<s.tune;
  if(s.pump)f<<" pump "<<s.pump;
  f<<"\n";
 }
 emitPattern(f,s.pattern);
 f<<"}";
 return f.str();
}
inline Str encode(const ForgeSpec& s){
 if(!s.source.empty()){
  try{if(Parser{}.parse(s.source)==s)return s.source;}catch(const Parser::Error&){}
 }
 return fullRecipe(s);
}
inline bool decode(const Str& source,ForgeSpec& value,Str& error,int* line){
 if(line)*line=1;
 try{
  if(source.find('\0')!=Str::npos)throw Parser::Error{1,"Лишний нулевой байт в KPL."};
  Parser parser;
  ForgeSpec s=parser.parse(source);
  if(!make(s).forged())throw Parser::Error{parser.lines["geometry"],"Форма пуста, разделена или слишком сложна."};
  s.source=source;
  value=std::move(s);error.clear();if(line)*line=0;return true;
 }catch(const Parser::Error& e){
  error=e.message;if(line)*line=max(1,e.line);return false;
 }
}
inline bool read(const filesystem::path& path,ForgeSpec& spec,Str& error){
 error_code ec;error="Не удалось прочитать файл KPL.";
 if(!filesystem::is_regular_file(path,ec)||filesystem::file_size(path,ec)>16384||ec)return false;
 ifstream f(path,ios::binary);
 if(!f)return false;
 return decode(Str((istreambuf_iterator<char>(f)),istreambuf_iterator<char>()),spec,error);
}
inline bool write(const filesystem::path& path,const ForgeSpec& spec,Str& error){
 auto text=encode(spec);ForgeSpec check;
 if(!decode(text,check,error))return false;
 auto tmp=path;tmp+=".tmp";
 error_code ec;
 if(path.has_parent_path())filesystem::create_directories(path.parent_path(),ec);
 ofstream f(tmp,ios::binary|ios::trunc);f<<text;f.close();
 if(f&&read(tmp,check,error)){
  filesystem::rename(tmp,path,ec);
  if(!ec){error.clear();return true;}
 }
 filesystem::remove(tmp,ec);error="Не удалось записать файл .kpart.";return false;
}
}
