#pragma once
#include "assembly.hpp"
#include <iomanip>

// Each record has an internal numeric filename. User text never becomes a path.
struct PartLibrary {
 static constexpr int capacity=120, pageSize=6, maxName=32;
 struct Record {int id=0; Str name; vector<PartBox> boxes; MaterialProfile material; float mass=0;ForgeSpec forge;bool forged=false;};
 vector<Record> records;
 int page=0, freeId=0, confirm=0, skipped=0;
 bool open=false, selected=false, success=false;
 Str name,message;
 void reset(){*this=PartLibrary{};}
 static bool allowed(int c){
  return (c>=32&&c<=126)||(c>=1040&&c<=1103)||c==1025||c==1105||c==8211||c==8212||c==8470;
 }
 static Str trimmed(const Str& s){
  auto i=s.find_first_not_of(' ');
  return i==Str::npos?Str{}:s.substr(i,s.find_last_not_of(' ')-i+1);
 }
 static bool validName(const Str& s){
  if(s.empty()||s.size()>maxName*3||trimmed(s)!=s)return false;
  int count=0;
  for(size_t i=0;i<s.size();){
   int bytes=0,cp=GetCodepointNext(s.c_str()+i,&bytes);
   if(bytes<=0||!allowed(cp)||(++count)>maxName||(cp=='?'&&s[i]!='?'))return false;
   i+=bytes;
  }
  return true;
 }
 static bool validate(Record& entry){
  Part p;p.k=GeneratedComposite;p.material=5;p.custom=entry.material;
  if(!validName(entry.name)||!validMaterial(entry.material)||!p.setBoxes(entry.boxes))return false;
  entry.mass=p.mass();
  return isfinite(entry.mass)&&entry.mass>0;
 }
 static filesystem::path location(const Str& folder,int id){
  return filesystem::path(folder)/"Parts"/("part-"+num(id)+".kin");
 }
 static filesystem::path forgeLocation(const Str& folder,int id){
  auto path=location(folder,id);path.replace_extension(".kpart");return path;
 }
 static bool read(const filesystem::path& path,Record& row){
  if(path.extension()==".kpart"){
   Str error;ForgeSpec s;
   if(!Forge::read(path,s,error)||!validName(s.name))return false;
   row.name=s.name;row.forge=s;row.forged=true;row.mass=Forge::make(s).mass();return true;
  }
  error_code ec;
  if(!filesystem::is_regular_file(path,ec)||filesystem::file_size(path,ec)>4096||ec)return false;
  ifstream f(path,ios::binary);f.imbue(locale::classic());
  Str header;
  if(!getline(f,header)||header!="KINETIKA-PART 1"||!getline(f,row.name))return false;
  int n=0;auto& m=row.material;
  if(!(f>>n>>m.density>>m.stiffness>>m.yield>>m.friction>>m.thermal>>m.electrical)
       ||n<1||n>Part::maxBoxes)return false;
  row.boxes.resize(n);
  for(auto& b:row.boxes)for(int i=0;i<3;i++)if(!(f>>b.center[i]>>b.size[i]))return false;
  f>>ws;return f.eof()&&validate(row);
 }
 void refresh(const Str& folder){
  records.clear();freeId=0;confirm=0;skipped=0;
  for(int id=1;id<=capacity;++id){
   auto path=location(folder,id);error_code ec;
   if(!filesystem::exists(path,ec)&&!ec)path=forgeLocation(folder,id);
   if(!filesystem::exists(path,ec)&&!ec){if(!freeId)freeId=id;continue;}
   Record row;row.id=id;
   if(read(path,row))records.push_back(std::move(row));else ++skipped;
  }
  page=clamp(page,0,max(0,(int(records.size())-1)/pageSize));
 }
 int match(const Str& label)const{
  for(const auto& row:records)if(row.name==label)return row.id;
  return 0;
 }
 bool saveForge(const Str& folder,ForgeSpec spec,bool replace){
  success=false;spec.name=trimmed(name);
  if(!validName(spec.name)){message="Введите имя детали, до 32 символов.";confirm=0;return false;}
  int confirmed=confirm;refresh(folder);int id=match(spec.name);
  if(id&&filesystem::exists(location(folder,id))){message="У старой детали такое имя. Выберите другое.";return false;}
  if(id&&(!replace||confirmed!=id)){confirm=id;message="Заменить деталь с этим именем?";return false;}
  if(!id)id=freeId;
  if(!id){message="В библиотеке нет свободных мест.";return false;}
  if(!Forge::write(forgeLocation(folder,id),spec,message))return false;
  refresh(folder);name=spec.name;selected=true;success=true;message="Сохранено в «Мои детали»";
  for(int i=0;i<int(records.size());++i)if(records[i].id==id)page=i/pageSize;
  return true;
 }
 bool save(const Str& folder,const vector<PartBox>& draft,const MaterialProfile& mat,bool replace){
  success=false;
  auto fail=[&](Str error){message=error;confirm=0;return false;};
  Str label=trimmed(name);
  if(!validName(label))return fail("Введите имя детали, до 32 символов.");
  const int confirmed=confirm;
  refresh(folder);
  int id=match(label);
  if(id&&filesystem::exists(forgeLocation(folder,id)))return fail("Такое имя уже есть в Part Forge.");
  if(id&&(!replace||confirmed!=id)){confirm=id;message="Заменить сохранённую деталь с этим именем?";return false;}
  if(!id)id=freeId;
  if(!id)return fail("Нет свободных мест. Обновите существующую деталь.");
  Record row{id,label,draft,mat};
  if(!validate(row))return fail("Проверьте стыки блоков и свойства материала.");
  auto dest=location(folder,id),tmp=dest;tmp+=".tmp";
  error_code ec;
  filesystem::create_directories(dest.parent_path(),ec);
  if(ec)return fail("Не удалось создать папку деталей.");
  ofstream f(tmp,ios::binary|ios::trunc);f.imbue(locale::classic());
  f<<"KINETIKA-PART 1\n"<<label<<"\n"<<draft.size()<<setprecision(9)
   <<" "<<mat.density<<" "<<mat.stiffness<<" "<<mat.yield<<" "<<mat.friction<<" "<<mat.thermal<<" "<<mat.electrical<<"\n";
  for(const auto& box:draft){
   for(int i=0;i<3;++i)f<<box.center[i]<<" "<<box.size[i]<<" ";
   f<<"\n";
  }
  f.close();
  Record check;
  if(f&&read(tmp,check)){
   filesystem::rename(tmp,dest,ec);
   if(!ec){
    refresh(folder);name=label;selected=true;
    for(int i=0;i<int(records.size());++i)if(records[i].id==id)page=i/pageSize;
    success=true;message="Сохранено в «Мои детали»";return true;
   }
  }
  filesystem::remove(tmp,ec);return fail("Не удалось записать деталь. Проверьте доступ к папке.");
 }
};
