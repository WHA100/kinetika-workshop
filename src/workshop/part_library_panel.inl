void Editor::openPartLibrary(){
 auto& lib=partLibrary;
 lib.open=true;lib.selected=!lib.name.empty();lib.success=false;lib.message.clear();
 lib.refresh(folder);
 if(lib.skipped)lib.message="Пропущено повреждённых записей: "+num(lib.skipped);
}

bool Editor::drawLibrary(UI& u){
 auto& lib=partLibrary;
 if(!lib.open)return false;
 constexpr float w=830,h=560;
 float x=(u.w-w)/2,y=(u.h-h)/2;
 u.rect(0,0,u.w,u.h,rgb(0x040608,197));
 u.card(x,y,w,h);
 u.label("Мои детали",x+24,y+20,24);
 if(u.button(x+w-184,y+15,160,36,"К редактору")||IsKeyPressed(KEY_ESCAPE)){
  lib.open=false;return true;
 }
 u.label("Имя текущей формы",x+24,y+66,15,muted);
 bool ctrl=IsKeyDown(KEY_LEFT_SUPER)||IsKeyDown(KEY_RIGHT_SUPER)||IsKeyDown(KEY_LEFT_CONTROL)||IsKeyDown(KEY_RIGHT_CONTROL);
 if(u.hit(x+24,y+90,548,42))lib.selected=false;
 if(ctrl&&IsKeyPressed(KEY_A))lib.selected=true;
 auto changed=[&](){lib.confirm=0;lib.message.clear();lib.success=false;lib.selected=false;};
 auto insert=[&](int cp){
  if(!PartLibrary::allowed(cp))return;
  if(lib.selected)lib.name.clear();
  if(GetCodepointCount(lib.name.c_str())>=PartLibrary::maxName)return;
  int bytes=0;
  auto code=CodepointToUTF8(cp,&bytes);
  lib.name.append(code,bytes);changed();
 };
 if(ctrl&&IsKeyPressed(KEY_V)){
  if(auto p=GetClipboardText())for(int i=0;i<128&&*p;++i){
   int bytes=0,cp=GetCodepointNext(p,&bytes);
   if(bytes<=0||cp=='\n'||cp=='\r')break;
   insert(cp);p+=bytes;
  }
 }
 for(int cp=GetCharPressed();cp;cp=GetCharPressed())if(!ctrl)insert(cp);
 if(IsKeyPressed(KEY_BACKSPACE)||IsKeyPressedRepeat(KEY_BACKSPACE)||u.button(x+578,y+90,42,42,"×",false,21)){
  if(lib.selected||u.click)lib.name.clear();
  else if(!lib.name.empty()){
   size_t start=lib.name.size()-1;
   while(start&&((unsigned char)lib.name[start]&0xC0)==0x80)--start;
   lib.name.resize(start);
  }
  changed();
 }
 u.rect(x+24,y+90,548,42,lib.selected?rgb(0x374b64):bg,7);
 u.stroke(x+24,y+90,548,42,accent,7);
 if(lib.name.empty())u.label("Например, Кронштейн передний",x+37,y+101,17,muted);
 else u.label(lib.name+(!lib.selected&&int(GetTime()*2)%2?"|":""),x+37,y+101,17,ink,0,524);
 int existing=lib.match(PartLibrary::trimmed(lib.name));
 Str action=lib.confirm?"Заменить?":existing?"Обновить":"Сохранить";
 if(u.button(x+630,y+90,176,42,action,true,16)||IsKeyPressed(KEY_ENTER))
  lib.save(folder,compositeDraft,compositeMaterial,lib.confirm!=0);
 if(!lib.message.empty())u.label(lib.message,x+24,y+144,15,lib.success?lime:accent,0,w-48);
 else u.label("Введите другое имя, чтобы сохранить копию. До 32 символов.",x+24,y+144,15,muted);
 u.ln(x+24,y+178,x+w-24,y+178,lineC);
 u.label("Деталь",x+36,y+191,15,muted);
 u.label("Блоков",x+399,y+191,15,muted);
 u.label("Масса",x+505,y+191,15,muted);
 if(lib.records.empty())u.label("Здесь появятся детали, доступные во всех ваших проектах.",x+w*.5f,y+337,17,muted,.5f);
 for(int i=0;i<PartLibrary::pageSize;++i){
  int index=lib.page*PartLibrary::pageSize+i;
  if(index>=int(lib.records.size()))break;
  const auto& row=lib.records[index];float yy=y+218+i*45;
  u.rect(x+24,yy,782,39,row.id==existing?rgb(0x303a45):tile,7);
  u.label(row.name,x+36,yy+10,16,ink,0,340);
  u.label(row.forged?Str("KPF"):num(int(row.boxes.size())),x+424,yy+10,16,ink,.5f);
  u.label(str(row.mass,2)+" кг",x+505,yy+10,16,lime,0,138);
  if(u.button(x+655,yy+3,145,33,"В редактор",false,15)){
   if(row.forged){
    forge.start(0,&row.forge);lib.open=false;menu=12;return true;
   }
   compositeDraft=row.boxes;compositeMaterial=row.material;compositeSelection=0;
   lib.name=row.name;lib.open=false;lib.confirm=0;return true;
  }
 }
 int pages=max(1,(int(lib.records.size())+PartLibrary::pageSize-1)/PartLibrary::pageSize);
 u.label("Сохранено   "+num(int(lib.records.size()))+" / "+num(PartLibrary::capacity),x+24,y+511,15,muted);
 if(pages>1){
  if(u.button(x+558,y+500,70,37,"←"))lib.page=max(0,lib.page-1);
  if(u.button(x+736,y+500,70,37,"→"))lib.page=min(pages-1,lib.page+1);
  u.label(num(lib.page+1)+" / "+num(pages),x+682,y+510,16,ink,.5);
 }
 return true;
}
