// Inline variable inspector shares the document's undo history.
auto& vars=f.variables;
auto codeHeight=[&](){
 if(vars.list.empty())return 410;
 if(vars.collapsed)return 370;
 return vars.list.size()>2?269:317;
};
auto variables=[&]{
 if(vars.list.empty())return;
 int top=125+codeHeight()+6;
 u.rect(x+20,y+top,702,535-top,rgb(0x15212b),8);
 if(button(28,top+2,166,29,vars.collapsed?"▸  Параметры let":"Параметры let   −",true,false,15)){
  vars.collapsed=!vars.collapsed;return;
 }
 if(vars.collapsed){
  u.label("Раскройте, чтобы изменить значения",x+213,y+top+8,15,muted);
  return;
 }
 u.label("Шаг",x+210,y+top+8,15,muted);
 for(int i=0;i<3;i++){
  int amount=i==0?1:i==1?10:100;
  if(button(250+52*i,top+2,47,29,"×"+num(amount),true,amount==vars.step,14))vars.step=amount;
 }
 if(vars.list.size()>4){
  int pages=(int(vars.list.size())+3)/4;
  if(button(530,top+2,38,29,"←",vars.page>0))--vars.page;
  u.label(num(vars.page+1)+" / "+num(pages),x+620,y+top+8,15,ink,.5f);
  if(button(675,top+2,38,29,"→",vars.page+1<pages))++vars.page;
 }else u.label("Нажмите имя для перехода к коду",x+706,y+top+8,14,muted,1,289);
 for(int i=0;i<4&&vars.page*4+i<int(vars.list.size());i++){
  auto& v=vars.list[vars.page*4+i];
  int a=29+(i%2)*345,b=top+37+(i/2)*47;
  u.rect(x+a,y+b,336,41,bg,7);
  u.label(v.key,x+a+12,y+b+11,16,rgb(0x8bcffe),0,124);
  auto value=v.expression?str(float(v.value),2):KplVariables::format(v.value,v.precision);
  u.label(value,x+a+237,y+b+10,17,lime,1,95);
  if(u.hit(x+a,y+b,240,41))vars.select(c,v);
  if(v.expression){
   if(button(a+248,b+4,82,33,"Формула",true,false,14))vars.select(c,v);
  }else for(int sign:{-1,1}){
   if(button(a+(sign<0?248:291),b+4,39,33,sign<0?"−":"+",true,false,18)){
    vars.adjust(c,v,sign);return;
   }
  }
 }
};
