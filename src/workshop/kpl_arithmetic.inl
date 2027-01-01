// Simple, bounded arithmetic over literal values and previously declared names.
// No evaluation outside this recipe. Spans used for edits reference original bytes.
struct Span{size_t begin,end;bool linked;int mult;};
map<Str,Span> fields;
map<Str,double> symbols;
struct Variable{Str key;double value;size_t begin,end;int precision;bool expression;};
vector<Variable> variables;
Str active;
size_t parametersEnd=0,partEnd=0;
double bounded(double v){
 if(!isfinite(v)||abs(v)>1.e9)fail("Слишком большое значение выражения.");
 return v;
}
double factor(int depth){
 if(depth>32)fail("Упростите выражение. Допустимо 32 уровня.");
 if(take("-"))return -factor(depth+1);
 if(take("+"))return factor(depth+1);
 if(take("(")){
  double v=sum(depth+1);need(")");return v;
 }
 Str word=get();
 if(auto it=symbols.find(word);it!=symbols.end())return it->second;
 if(word.ends_with("mm"))word.resize(word.size()-2);
 if(word.empty()||(!isdigit((unsigned char)word.front())&&word.front()!='.'))
  fail("Ожидается число или объявленное имя. Получено «"+word+"».");
 istringstream f(word);f.imbue(locale::classic());double v;
 if(!(f>>v)||!f.eof())fail("Проверьте число. Для дробей используйте точку.");
 return bounded(v);
}
double product(int depth){
 auto v=factor(depth);
 while(peek()=="*"||peek()=="/"){
  bool divide=get()=="/";int row=last;
  auto rhs=factor(depth);
  if(divide&&rhs==0)fail("Деление на ноль.",row);
  v=bounded(divide?v/rhs:v*rhs);
 }
 return v;
}
double sum(int depth){
 double v=product(depth);
 while(peek()=="+"||peek()=="-"){
  bool plus=get()=="+";
  auto rhs=product(depth);
  v=bounded(plus?v+rhs:v-rhs);
 }
 return v;
}
void define(){
 auto key=get();
 auto alpha=[](unsigned char c){return isalpha(c)||c=='_';};
 if(key.empty()||!alpha(key[0])||any_of(key.begin(),key.end(),[&](unsigned char c){return !alpha(c)&&!isdigit(c);}))
  fail("Имя переменной пишите латиницей. Например, let widthA = 120.");
 if(symbols.size()>=32)fail("В рецепте доступно 32 переменных.");
 if(symbols.count(key))fail("Это имя уже занято. Используйте другое.");
 if(key=="let"||key=="geometry"||key=="part"||key=="module"||key=="place")
  fail("Зарезервированное имя. Выберите другое.");
 const auto start=cursor;
 double v=sum(0);symbols.emplace(key,v);
 auto& final=tokens[cursor-1];
 bool sign=tokens[start].text=="-"||tokens[start].text=="+";
 bool expression=cursor!=start+1+size_t(sign)||symbols.count(final.text)||final.text.find_first_of("eE")!=Str::npos;
 size_t end=final.end-(!expression&&final.text.ends_with("mm")?2:0);
 auto dot=final.text.find('.');
 int decimals=expression||dot==Str::npos?0:int(end-final.begin-dot-1);
 variables.push_back({key,v,tokens[start].begin,end,decimals,expression||decimals>6});
}
int number(int lo,int hi,int mult=1,bool tuple=false){
 auto start=cursor;
 int row=last;
 if(tokens[cursor].line!=row&&peek()!="-"&&peek()!="("&&!symbols.count(peek())&&
    (peek().empty()||!isdigit((unsigned char)peek().front())))fail("Ожидается число.",row);
 auto v=(tuple?factor(0):sum(0))*mult;
 if(abs(v-round(v))>.00001)fail(mult==1?"Нужно целое число. Проверьте деление.":"Проверьте точность числа.");
 if(v<lo-.00001||v>hi+.00001)fail("Допустимые значения от "+num(lo/mult)+" до "+(mult==1?num(hi):str(float(hi)/mult,mult==10?1:2))+".");
 bool negative=tokens[start].text=="-";
 bool linked=cursor!=start+1+size_t(negative)||symbols.count(tokens[start+negative].text);
 auto endOffset=tokens[cursor-1].end;
 if(tokens[cursor-1].text.ends_with("mm")&&!linked)endOffset-=2;
 fields[active]={tokens[start].begin,endOffset,linked,mult};
 return int(lround(v));
}
void placement(){
 bool paren=take("(");if(!paren)need("{");
 auto& p=s.pattern;p.count=1;
 while(!take(paren?")":"}")){
  auto key=get();once("place."+key);
  if(key=="count")p.count=number(1,16);
  else if(key=="axis")p.axis=axis();
  else if(key=="step")p.step=number(1,30000);
  else if(key=="x"||key=="y"||key=="z")(key=="x"?p.x:key=="y"?p.y:p.z)=number(-30000,30000);
  else fail("В place доступны count, axis, step, x, y, z.");
 }
 if(p.count>1&&!p.step)fail("Для нескольких деталей укажите шаг step.",lines["place"]);
}
