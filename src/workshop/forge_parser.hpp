#pragma once
#include <charconv>
#include <set>
namespace Forge {
inline constexpr const char* modules[]={"passive","engine","gear","spring","wing","hull","ballast","propeller","plane"};
// Bounded token stream; never evaluate user input as code. Locations refer
// to the original source, including blank lines and comments.
struct Parser {
 struct Token{Str text;int line;bool quoted=false;size_t begin=0,end=0;};
 struct Error{int line;Str message;};
 vector<Token> tokens;
 size_t cursor=0;
 int last=1;
 ForgeSpec s;
 set<Str> named;
 map<Str,int> lines;
 [[noreturn]] void fail(Str reason,int where=0)const{throw Error{where?where:last,std::move(reason)};}
 void lex(const Str& source){
  if(source.size()>16384)fail("Допустимо не больше 16 384 байт KPL.");
  int line=1;size_t i=0;
  auto comment=[&]{return source[i]=='#'||source.compare(i,2,"//")==0;};
  auto space=[](char c){return c==' '||c=='\t'||c=='\r'||c=='\n';};
  auto punctuation=[](char c){return c=='{'||c=='}'||c=='('||c==')'||c=='+'||c=='-'||c=='*'||c=='/';};
  auto separator=[](char c){return c==','||c==':'||c=='='||c==';';};
  while(i<source.size()){
   char c=source[i];size_t begin=i;
   if(space(c)||separator(c)){line+=c=='\n';++i;continue;}
   if(comment()){while(i<source.size()&&source[i]!='\n')++i;continue;}
   if(c=='"'){
    ++i;Str value;
    while(i<source.size()&&source[i]!='"'){
     if(source[i]=='\\'&&++i>=source.size())fail("Незакрытые кавычки.",line);
     if((unsigned char)source[i]<32)fail("Закройте кавычки на этой строке.",line);
     value+=source[i++];
    }
    if(i==source.size())fail("Незакрытые кавычки.",line);
    ++i;tokens.push_back({value,line,true});
   }else if(punctuation(c)){tokens.push_back({Str(1,c),line});++i;}
   else{
    size_t start=i;
    while(i<source.size()&&!space(source[i])&&!separator(source[i])&&source[i]!='"'&&!comment()){
     bool exponent=i>start&&isdigit((unsigned char)source[start])&&(source[i-1]=='e'||source[i-1]=='E')&&(source[i]=='-'||source[i]=='+');
     if(punctuation(source[i])&&!exponent)break;
     ++i;
    }
    if(i-start>64)fail("Слишком длинное имя параметра.",line);
    tokens.push_back({source.substr(start,i-start),line});
   }
   tokens.back().begin=begin;tokens.back().end=i;
  }
  tokens.push_back({"",line});
 }
 const Str& peek()const{return tokens[cursor].text;}
 Str get(bool quotedName=false){
  auto& token=tokens[cursor];last=token.line;
  if(cursor+1==tokens.size())fail("Неожиданный конец рецепта. Проверьте скобки.");
  if(token.quoted!=quotedName)fail(quotedName?"Имя заключите в двойные кавычки.":"Неожиданные кавычки.");
  ++cursor;return token.text;
 }
 bool take(const Str& word){
  if(peek()!=word||tokens[cursor].quoted)return false;
  get();return true;
 }
 void need(const Str& word){if(!take(word))fail("Ожидается «"+word+"».",tokens[cursor].line);}
 void once(const Str& key){
  if(!named.insert(key).second)fail("Повтор параметра «"+key+"».");
  lines[key]=last;active=key;
 }
 static bool motorKey(const Str& key){
  return key=="layout"||key=="cylinders"||key=="bore"||key=="stroke"||key=="compression"||
         key=="compression10"||key=="boost"||key=="boost100"||key=="rpm";
 }
 #include "kpl_arithmetic.inl"
 bool boolean(){
  if(take("true")||take("1"))return true;
  if(take("false")||take("0"))return false;
  fail("Ожидается true или false.");
 }
 int axis(){Str v=get();if(v.size()!=1||v[0]<'X'||v[0]>'Z')fail("Укажите ось X, Y или Z.");return v[0]-'X';}
 void motor(Str key){
  once(key=="compression10"?"compression":key=="boost100"?"boost":key);
  if(key=="cylinders")s.cylinders=number(1,16);
  else if(key=="layout"){
   if(take("inline"))s.layout=0;else if(take("V"))s.layout=1;else if(take("boxer"))s.layout=2;else s.layout=number(0,2);
  }else if(key=="bore")s.bore=number(35,160);
  else if(key=="stroke")s.stroke=number(30,200);
  else if(key=="compression"||key=="compression10")s.compression=number(60,200,key=="compression"?10:1);
  else if(key=="rpm")s.rpm=number(2000,12000);
  else if(key=="boost"||key=="boost100")s.boost=number(0,250,key=="boost"?100:1);
  else fail("Неизвестный параметр двигателя «"+key+"».");
 }
 void physics(){
  need("{");
  while(!take("}")){
   auto key=get();once("physics."+key);
   if(key=="thermal")s.thermal=boolean();
   else if(key=="strength")s.strength=take("auto")?100:number(10,500);
   else if(key=="type")need("deformable");
   else if(key=="mass")need("auto");
   else if(key=="resolution")s.grid=take("auto")?0:number(1,500);
   else fail("Неизвестное поле physics «"+key+"».");
  }
 }
 void connector(){
  ForgeConnector c;c.name=get(true);
  if(!validName(c.name)||s.connectors.size()>=12)fail("Проверьте имя и число креплений. Максимум 12.");
  need("{");
  while(!take("}")){
   auto k=get();once("connector."+c.name+"."+k);
   if(k=="type"){
    c.type=get();if(c.type!="fixed"&&c.type!="revolute"&&c.type!="linear")fail("Тип крепления — fixed, revolute или linear.");
   }else if(k=="axis")c.axis=axis();
   else if(k=="x"||k=="y"||k=="z")(k=="x"?c.x:k=="y"?c.y:c.z)=number(-8000,8000);
   else fail("Неизвестное поле крепления «"+k+"».");
  }
  for(auto& prev:s.connectors)if(prev.name==c.name)fail("Имена креплений должны отличаться.");
  s.connectors.push_back(c);
 }
 void dimensions(int shape,ForgeOp* op=nullptr,bool ring=false){
  bool paren=take("(");
  Str prefix=op?"op"+num(int(s.ops.size()))+".":"";
  int& width=op?op->width:s.width;int& length=op?op->length:s.length;
  int height=-1,minimum=op?2:20;
  while(paren?peek()!=")":peek()!="}"&&peek()!="subtract"&&peek()!="union"){
   Str k=get();
   if(!op&&shape==8&&motorKey(k)){motor(k);continue;}
   once(prefix+(k=="radius"||k=="diameter"?Str("width"):k));
   if(k=="width"||k=="diameter")width=number(minimum,3000);
   else if(k=="radius"){width=2*number(minimum/2,1500);fields[active].mult=2;}
   else if(k=="height")height=number(minimum,3000);
   else if(k=="length")length=number(minimum,op?3000:8000);
   else if(op&&k=="axis")op->axis=axis();
   else if(op&&k=="offset"){
    once(prefix+"x");op->x=number(-3000,3000,1,true);
    once(prefix+"y");op->y=number(-3000,3000,1,true);
    once(prefix+"z");op->z=number(-3000,3000,1,true);
   }else if(op&&(k=="x"||k=="y"||k=="z"))(k=="x"?op->x:k=="y"?op->y:op->z)=number(-3000,3000);
   else if(ring&&k=="depth")s.groove=number(1,1499);
   else if(!op&&k=="hollow"){s.hollow=boolean();fields["hollow"]={tokens[cursor-1].begin,tokens[cursor-1].end,false,1};}
   else if(!op&&k=="wall")s.wall=number(1,1499);
   else if(!op&&k=="count")s.count=number(2,12);
   else if(!op&&k=="pin")s.pin=number(1,2998);
   else if(!op&&k=="groove")s.groove=number(1,1499);
   else if(!op&&k=="cavity")s.cavity=number(1,2999);
   else fail("Неизвестное поле геометрии «"+k+"».");
  }
  if(!op)parametersEnd=tokens[cursor].begin;
  if(paren)need(")");
  if(height>0){
   if(shape==0&&!named.count(prefix+"length")){length=height;fields[prefix+"length"]=fields.at(prefix+"height");}
   else (op?op->height:s.height)=height;
  }
 }
 void geometry(){
  need("{");auto name=get();
  s.shape=int(find(begin(shapes),end(shapes),name)-begin(shapes));
  if(s.shape>=int(size(shapes)))fail("Неизвестная форма «"+name+"».");
  dimensions(s.shape);
  bool piston=false;
  while(!take("}")){
   ForgeOp op;
   if(take("union"))op.subtract=false;else need("subtract");
   auto kind=get();
   if(kind=="ring"){
    if(!op.subtract||s.shape!=0||s.ops.size()!=1||s.ops[0].shape!=0||!s.ops[0].subtract)fail("Проточка ring требует цилиндр с осевой полостью.");
    dimensions(0,&op,true);
    auto& hole=s.ops[0];
    if(hole.axis!=2||hole.x||hole.y||hole.z||hole.width>=s.width||hole.length>=s.length||
       (s.width-hole.width)%2||op.width!=s.width||!s.groove)fail("Проверьте диаметр кольца и глубину полости поршня.");
    s.shape=9;s.wall=(s.width-hole.width)/2;s.cavity=hole.length;s.ops.clear();piston=true;
   }else if(kind=="hole"&&piston){
    if(!op.subtract||s.pin)fail("Допускается одно отверстие пальца.");
    named.erase("op0.width");named.erase("op0.axis");
    dimensions(0,&op);
    if(op.axis!=0||op.x||op.y||op.z)fail("Отверстие пальца проходит по X без смещения.");
    s.pin=op.width;
   }else{
    if(kind!="block"&&kind!="cylinder"&&kind!="hole")fail("Используйте block или cylinder.");
    if(s.ops.size()>=8||!supportsOps(s.shape))fail("Для этой формы операция недоступна или превышен лимит 8.");
    op.shape=kind=="block";if(kind=="hole")op.length=3000;
    dimensions(op.shape,&op);s.ops.push_back(op);
   }
  }
 }
 ForgeSpec parse(const Str& text){
  lex(text);need("part");s.name=get(true);fields["part"]={tokens[cursor-1].begin,tokens[cursor-1].end,false,1};
  if(!validName(s.name))fail("Проверьте имя детали.");
  need("{");
  while(!take("}")){
   auto k=get();
   if(k=="let"){define();continue;}
   once(k);
   if(k=="place")placement();
   else if(k=="material"){
    Str v=get();fields["material"]={tokens[cursor-1].begin,tokens[cursor-1].end,false,1};if(v=="aluminium")v="aluminum";
    s.material=int(find(begin(materials),end(materials),v)-begin(materials));
    if(s.material<1||s.material>4)fail("Материал — steel, aluminum, polymer или glass.");
   }else if(k=="geometry")geometry();
   else if(k=="module"){
    if(!peek().empty()&&isdigit((unsigned char)peek()[0]))s.module=number(0,8);
    else{
     auto mod=get();fields["module"]={tokens[cursor-1].begin,tokens[cursor-1].end,false,1};s.module=int(find(begin(modules),end(modules),mod)-begin(modules));
     if(s.module>=int(size(modules)))fail("Неизвестный модуль «"+mod+"».");
    }
   }else if(k=="tune"||k=="litres"){if(k=="litres")once("tune");s.tune=number(1,100000);}
   else if(k=="pump")s.pump=number(1,5000);
   else if(k=="physics")physics();
   else if(k=="connector"){named.erase(k);connector();}
   else if(k=="motor"){
    Str close=take("{")?"}":take("(")?")":"";
    if(!motorKey(peek()))fail("Добавьте параметры двигателя.");
    while(motorKey(peek()))motor(get());
    if(!close.empty())need(close);
   }else fail("Неизвестный раздел «"+k+"».");
  }
  partEnd=tokens[cursor-1].begin;
  if(cursor+1!=tokens.size())fail("После детали остался лишний текст.",tokens[cursor].line);
  if(!named.count("geometry"))fail("Добавьте раздел geometry.");
  if(s.shape==8&&!named.count("module"))s.module=1;
  if(s.length>maxLength(s))fail("Длина более 3000 мм доступна только корпусу hull.",lines["length"]);
  if(s.wall>maxWall(s))fail("Слишком толстая стенка. Максимум "+num(maxWall(s))+" мм.",lines["wall"]);
  if(s.tune>maxTune(s)||(s.module!=6&&s.tune<30))fail("Проверьте настройку модуля tune.",lines["tune"]);
  if(named.count("litres")&&s.module!=6)fail("Литры доступны только для ballast.",lines["litres"]);
  if(named.count("pump")&&s.module!=6)fail("Расход pump доступен только для ballast.",lines["pump"]);
  ForgeSpec checked=s;normalize(checked);
  if(checked!=s)fail("Параметры несовместимы с выбранной формой.",lines["geometry"]);
  return s;
 }
};
}
