#include "kpl_patch.hpp"
#include "kpl_rows.hpp"
#include "kpl_lessons.hpp"
#include <iostream>

static void check(bool valid,const Str& context){if(!valid)throw runtime_error(context);}
static auto parse(const Str& recipe){
 ForgeSpec s;Str why;int line=0;
 bool ok=Forge::decode(recipe,s,why,&line);
 check(ok,num(line)+" "+why);
 check(s.source==recipe&&Forge::encode(s)==recipe,"source text");
 return s;
}
int main(){
 try{
  const auto example=parse(KplLessons::examples[3]);
  auto pattern=example.pattern;
  check(example.width==120&&example.height==60&&example.length==240&&pattern.step==480&&pattern.count==2,"lesson");
  auto normalized=example;normalized.source.clear();
  check(parse(Forge::encode(normalized))==example&&parse(Forge::compact(normalized))==example,"fallbacks");
  auto part=Forge::make(example);
  Plan plan;
  check(Forge::installRow(plan,0,part)&&plan.parts.size()==2&&abs(plan.mass()-9.3312f)<.0001f,"pair");
  int next=plan.next;
  auto repeated=example;repeated.pattern.y=0;
  check(!Forge::installRow(plan,0,Forge::make(repeated))&&plan.next==next&&plan.parts.size()==2,"reject collision");
  Plan rotated;Part ref;ref.id=rotated.next++;ref.p=V(2,2,-3);
  ref.q=Q(Y,.64f)*Q(X,.33f);ref.k=Block;rotated.parts.push_back(ref);
  auto s=example;s.pattern.y=int(lround(ref.size().y()*500))+30;auto foot=Forge::make(s);
  check(Forge::installRow(rotated,ref.id,foot),"oriented face contact");
  V local=ref.local().inverse()*rotated.parts[1].p;
  check((local-V(-.24f,s.pattern.y*.001f,0)).length()<1.e-5f&&abs(rotated.parts[2].q.dot(ref.q)-1)<1.e-5f,"anchor axes");
  s.pattern.y-=1;rotated.parts.resize(1);
  check(!Forge::installRow(rotated,ref.id,Forge::make(s))&&rotated.parts.size()==1,"1 mm overlap");
  Plan limited;limited.parts.resize(249);for(auto& x:limited.parts)x.p=V(0,20,20);
  s=example;s.pattern.y=2000;
  check(!Forge::installRow(limited,0,Forge::make(s))&&limited.parts.size()==249&&limited.next==1,"250 limit");
  Plan empty;
  s.pattern.y=-100;
  check(!Forge::installRow(empty,0,Forge::make(s)),"below floor");
  auto advanced=parse(R"(part "Рычаг" {
 let w = 3*40mm
 let b = (w-20)/2
 material aluminum # остаётся
 geometry { block(width:w, height:b, length: 220mm)
            subtract cylinder(axis:X offset 0 -2 -5 width:12 length:140) }
 place(count: 4, axis: Z, step: 20+w*2, x:-w/2, y:120, z:0)
})");
  check(advanced.height==50&&advanced.pattern.x==-60&&advanced.pattern.step==260,"expressions");
  Str error;
  auto changed=advanced;changed.length=230;
  check(Forge::revise(advanced,changed,error)&&changed.source.find("230mm")!=Str::npos,"literal edit");
  auto expected=advanced.source;expected.replace(expected.find("220mm"),3,"230");
  check(changed.source==expected,"lossless");
  changed.width=200;
  check(!Forge::revise(advanced,changed,error)&&!error.empty(),"lock");
  auto motor=parse(KplLessons::examples[1]);auto boost=motor;boost.boost=195;error.clear();
  check(Forge::revise(motor,boost,error)&&boost.source.find("boost: 1.95")!=Str::npos&&parse(boost.source)==boost,"engine slider");
  for(auto term:{"1/0","0.1","1e45","1000*1000*10000","other","12+","(((((((((((((((((((((((((((((((((((10"}){
   auto invalid=example.source;invalid.replace(invalid.find("w / 2"),5,term);int line=0;ForgeSpec loaded=example;
   check(!Forge::decode(invalid,loaded,error,&line)&&line==6&&loaded.source==example.source,"invalid formula "+Str(term)+" "+num(line));
  }
  for(auto invalid:{"place(count:0)","place(count:17 step:100)","place(count:2)","place(x:31000)","let a=1 let a=2"}){
   auto text=Str("part \"Ошибки\" { geometry { block() } ")+invalid+" }";
   check(!Forge::decode(text,s,error),invalid);
  }
  std::cout<<"KPL let, expressions, literal preservation, pair 9.3312 kg, rotated anchor, collision and limit checks passed.\n";
 }catch(const std::exception& e){std::cerr<<e.what()<<"\n";return 1;}
}
