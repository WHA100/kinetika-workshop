void Editor::forgeShelf(UI& u,float x,float y){
 auto& f=forge;auto& lib=partLibrary;
 auto list=Forge::catalog();auto vehicles=Forge::vehicles();
 const char* groups[]={"Детали","Двигатели","Транспорт","Мои детали"};
 for(int i=0;i<4;i++)if(u.button(x+20+i*175,y+81,166,35,groups[i],f.section==i)){
  f.section=i;f.page=0;f.message.clear();if(i==3)lib.refresh(folder);
 }
 erase_if(list,[&](const auto& spec){return (spec.shape==8)!=(f.section==1);});
 int count=f.section==2?int(vehicles.size()):f.section==3?int(lib.records.size()):int(list.size());
 int pages=max(1,(count+9)/10);f.page=clamp(f.page,0,pages-1);
 u.label("Всего   "+num(count),x+1116,y+89,17,muted,1);
 if(!count)u.label("Задайте имя в строке part и нажмите «Сохранить .kpart».",x+568,y+324,18,muted,.5f);
 for(int i=0;i<10&&f.page*10+i<count;++i){
  int id=f.page*10+i;
  float left=x+20+(i%2)*554,top=y+135+91*(i/2);
  u.rect(left,top,542,80,tile,9);
  bool vehicle=f.section==2,mine=f.section==3;
  Str title=vehicle?vehicles[id]:mine?lib.records[id].name:list[id].name;
  Str sub;
  const auto* part=vehicle?nullptr:mine?(lib.records[id].forged?&lib.records[id].forge:nullptr):&list[id];
  if(vehicle)sub="Готовая сборка    /    Открыть в мастерской";
  else if(!part)sub="Составная деталь    /    "+num(lib.records[id].boxes.size())+" блоков";
  else if(part->shape==8){
   auto v=Forge::engine(*part);
   sub=num(part->cylinders)+" цил.    /    "+str(v.liters,2)+" л    /    "+str(v.kw,0)+" кВт";
  }else{
   const char* forms[]={"Цилиндр","Блок","Уголок","Фланец","Колено","Вырез","Рёбра","Переход","Двигатель","Поршень"};
   sub=Str(forms[part->shape])+"    /    "+num(part->width)+" × "+num(part->length)+" мм";
   if(!part->ops.empty())sub+="    /    Операций "+num(part->ops.size());
  }
  u.label(num(id+1),left+14,top+29,16,accent,0,29);
  u.label(title,left+52,top+14,19,ink,0,329);
  u.label(sub,left+52,top+46,14,muted,0,332);
  if(u.button(left+402,top+21,124,37,vehicle?"Открыть":"В редактор",true,15)){
   if(vehicle){
    Plan next;
    if(Forge::buildVehicle(id,next)){switchPlan(std::move(next));note(title);return;}
    f.message="Не удалось загрузить транспорт";return;
   }
   if(part){auto previous=f.spec;f.start(f.editId,part);f.commit(previous);lib.confirm=0;return;}
   auto& record=lib.records[id];compositeDraft=record.boxes;compositeSelection=0;
   compositeMaterial=record.material;editComposite=0;compositeHistory={};menu=13;return;
  }
 }
 if(u.button(x+841,y+608,73,39,"←",false,19))f.page=max(0,f.page-1);
 u.label(num(f.page+1)+" / "+num(pages),x+979,y+619,17,ink,.5);
 if(u.button(x+1043,y+608,73,39,"→",false,19))f.page=min(pages-1,f.page+1);
 if(f.message.empty())u.label(f.section==2?"Текущая сборка останется в истории. Нажмите «Отмена», чтобы вернуться.":"Измените имя перед сохранением, чтобы получить отдельную копию.",x+20,y+619,16,muted,0,788);
 else u.label(f.message,x+20,y+619,16,accent,0,788);
}
