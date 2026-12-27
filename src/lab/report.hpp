#pragma once
#include "experiments.hpp"
namespace Lab {
// No web server or remote assets. Embed only generated scalars and internal
// identifiers, never part names from user files. MP4 is a sibling of the page.
void report(const fs::path& dir, bool ok){
 auto h=output(dir/"report.html");
 h<<R"HTML(<!doctype html><html lang="ru"><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>KINETIKA 2.26 · Лаборатория</title>
<style>
*{box-sizing:border-box}body{background:#0d1218;color:#f2f6fb;font:16px -apple-system,BlinkMacSystemFont,Arial,sans-serif;margin:0}main{max-width:1180px;margin:auto;padding:28px}
header,nav,.line{display:flex;align-items:center;gap:12px;flex-wrap:wrap}header{justify-content:space-between;border-bottom:1px solid #39424b;padding-bottom:18px}
b{color:#ff824c}strong{font-size:20px;letter-spacing:.04em}a{color:#9fe0c8}p,small,th{color:#a5b1be;line-height:1.55}
section,aside{background:#171f28;border:1px solid #293540;border-radius:14px;padding:18px;margin:12px 0}
.grid{display:grid;grid-template-columns:2.5fr 1fr;gap:18px}video{width:100%;display:block;border-radius:10px;background:#0d1218}
button,select{background:#293643;color:white;font:inherit;border:none;border-radius:7px;padding:9px 13px;cursor:pointer}button:hover{background:#445364}
canvas{display:block;width:100%;height:130px;cursor:crosshair;margin-top:12px}input{width:100%;accent-color:#ff824c}
table{width:100%;border-collapse:collapse;white-space:nowrap}td,th{text-align:right;font-size:14px;font-variant-numeric:tabular-nums;padding:11px 9px;border-bottom:1px solid #35404b}
td:first-child,th:first-child{text-align:left}section{overflow:auto}.ok{color:#91e7bd}.warn{color:#ff9968}aside .line{justify-content:space-between;margin:16px 0}
h1{font-size:28px;margin-top:26px}h2{font-size:20px}footer{margin-top:24px;color:#90a2b3}
@media(max-width:820px){.grid{grid-template-columns:1fr}main{padding:14px}aside .line{margin:8px 0}}
</style>
<main><header><strong><b>///</b> KINETIKA <small>2.26</small></strong><div>Лаборатория физики</div></header>
<div id="crash" hidden><h1>Краш-тест</h1>
<div class="grid"><section><video id="film" controls muted playsinline></video></section>
<aside><h2 id="frame"></h2><div id="metrics"></div></aside></div>
<section><nav><button id="prev">←</button><button id="next">→</button><button id="contact">Первый контакт</button><button id="peak">Пик перегрузки</button><button id="deep">Перекрытие</button><select id="field"></select></nav>
<canvas id="chart" width="1800" height="230"></canvas><input id="seek" type="range" min="0" step="1" value="0">
<small>Один видеокадр соответствует шагу 1/120 с. На записи время замедлено в четыре раза. Нажмите на график, чтобы перейти к кадру.</small>
<div id="notes"></div></section>
<section><h2>Сравнение испытаний</h2><p>Выберите timeline.csv другого испытания. Оба опыта отображаются по времени физической симуляции.</p>
<input id="otherFile" type="file" accept=".csv,text/csv"><label><input id="alignContact" type="checkbox" style="width:auto"> Совместить первый контакт</label><p id="compareStatus"></p>
<canvas id="compareChart" width="1800" height="250"></canvas>
<small>Оранжевый — текущий опыт. Зелёный — выбранный опыт. Показатель выбирается на основном графике.</small></section><nav><a href="timeline.csv">Шаги</a><a href="loads.csv">Нагрузки</a><a href="wheels.csv">Подвеска</a><a href="contacts.csv">Контакты</a><a href="nodes.csv.gz">Узлы</a><a href="bonds.csv.gz">Связи</a><a href="solver.json">Решатель</a></nav></div>
<div id="stress" hidden><h1>Нагрузочный тест</h1><p>Зелёный цвет означает, что 95-й процентиль длительности шага физики укладывается в 8,33 мс. Рендеринг замерен отдельно до завершения команд графического процессора.</p>
<section><table id="speed"></table></section>
<p>Для панелей указано фактическое число узлов в полных решётках. Строки машин учитывают столкновения и отрыв деталей. RSS показывает максимум среди замеров памяти процесса.</p>
<nav><a href="benchmark.csv">Все показатели</a><a href="timings.csv">Отдельные шаги</a></nav></div>
<section id="structure" hidden><h2>Манекен и мост</h2><table id="structureResult"></table><p><a id="structureCsv">Траектория</a></p></section>
<section id="comparison" hidden><h2>Сравнительные стенды</h2><table id="materialResult"></table><table id="suspensionResult"></table><p><a href="materials.csv">Материалы</a>　<a href="suspension.csv">Подвеска</a></p></section>
<section id="aero" hidden><h2>Аэродинамическая труба</h2><table id="aeroResult"></table><canvas id="aeroChart" width="1800" height="250"></canvas><p>Оранжевый — коэффициент подъёмной силы, зелёный — коэффициент сопротивления.</p><a href="aero.csv">Все измерения</a></section>
<section id="rig" hidden><h2>Стенд падения</h2><table id="rigResult"></table><p><a href="rig.csv">Траектория</a>　<a href="rig-result.csv">Результат</a></p></section>
<h2>Эталонные эксперименты</h2><section><table id="check"></table></section>
<footer><a href="reference.csv">Измерения</a>　<a href="LAB.md">Справочник</a>　<a href="result.json">Результат для агента</a></footer>
</main><script>
const by=id=>document.getElementById(id);
function rows(csv){return csv.trim().split('\n').slice(1).map(s=>s.split(','))}
)HTML";
 auto embed=[&](Str key,Str file){
  ifstream f(dir/file);Str line;h<<"const "<<key<<"=rows('";
  while(getline(f,line)){
   for(char c:line)if(isalnum((unsigned char)c)||Str("_,.-+").find(c)!=Str::npos)h<<c;
   h<<"\\n";
  }
  h<<"');\n";
 };
 embed("dummyRows","dummy-result.csv");embed("bridgeRows","bridge-result.csv");
 embed("materialRows","materials.csv");embed("suspensionRows","suspension.csv");
 embed("aeroRows","aero.csv");embed("rigRows","rig-result.csv");
 embed("trace","timeline.csv");embed("tests","reference.csv");embed("bench","benchmark.csv");embed("flags","flags.csv");
 h<<"const passed="<<int(ok)<<";\n";
 h<<R"HTML(
const fmt=(n,d=2)=>Number(n).toLocaleString('ru-RU',{maximumFractionDigits:d});
function table(id,fields,rows){
 const t=by(id);t.innerHTML='<tr>'+fields.map(n=>'<th>'+n+'</th>').join('')+'</tr>';
 for(let line of rows)t.innerHTML+='<tr>'+line.map(n=>'<td>'+n+'</td>').join('')+'</tr>';
}
const result=ok=>ok?'<span class="ok">Пройдено</span>':'<span class="warn">Проверить</span>';
table('check',['Опыт','Замер','Эталон','Допуск','Статус'],tests.map(r=>[r[0],fmt(r[1],8),r[2],r[3],result(+r[4])]));
if(!passed)document.querySelector('header').insertAdjacentHTML('beforeend','<b>Найдены отклонения</b>');
if(dummyRows.length||bridgeRows.length){
 by('structure').hidden=false;
 if(dummyRows.length){
  table('structureResult',['Высота, м','Пиковое ускорение головы, м/с²','Статус'],dummyRows.map(r=>[fmt(r[0]),fmt(r[1]),result(+r[2])]));
  by('structureCsv').href='dummy.csv';
 }else{
  table('structureResult',['Сила, Н','Пиковый прогиб, м','Статус'],bridgeRows.map(r=>[fmt(r[0]),fmt(r[1],4),result(+r[2])]));
  by('structureCsv').href='bridge.csv';
 }
}
if(materialRows.length||suspensionRows.length){
 by('comparison').hidden=false;
 const names=['Штатный','Сталь','Алюминий','Резина','Стекло'];
 table('materialResult',['Материал','Пиковая сила, Н','Деформация, м','Остаток, м'],materialRows.map(r=>[names[+r[0]]||r[0],fmt(r[1]),fmt(r[2],4),fmt(r[3],4)]));
 table('suspensionResult',['Жёсткость','Колесо','Пиковая нагрузка, Н','Ход, м','Нагрузка, Н'],suspensionRows.map(r=>[fmt(r[0]),r[1],fmt(r[2]),fmt(r[3],4),fmt(r[4])]));
}
if(aeroRows.length){
 by('aero').hidden=false;
 table('aeroResult',['Угол, °','Скорость, м/с','Площадь, м²','Плотность, кг/м³','Подъём, Н','Сопротивление, Н'],
  [aeroRows[0],aeroRows[Math.floor(aeroRows.length/2)],aeroRows[aeroRows.length-1]].map(r=>[fmt(r[0]),fmt(r[1]),fmt(r[2]),fmt(r[3]),fmt(r[7]),fmt(r[8])]));
 const ctx=by('aeroChart').getContext('2d');
 for(let [column,color] of [[4,'#ff824c'],[5,'#91e7bd']]){
  ctx.beginPath();aeroRows.forEach((r,i)=>ctx.lineTo(1+1798*i/Math.max(1,aeroRows.length-1),125-72*Number(r[column])));
  ctx.strokeStyle=color;ctx.lineWidth=4;ctx.stroke();
 }
}
if(rigRows.length){
 by('rig').hidden=false;
 table('rigResult',['Высота, м','Масса, кг','Удар, с','Расчёт, с','Ошибка, с','Статус'],rigRows.map(r=>[fmt(r[0]),fmt(r[1]),fmt(r[2],4),fmt(r[3],4),fmt(r[4],4),result(+r[5])]));
}
if(bench.length){
 by('stress').hidden=false;
 table('speed',['Сцена','Узлы','Физика, мс','p95, мс','Рендер, мс','RSS, МиБ','Обломки','Шаг'],bench.map(r=>[+r[2]?r[2]+' авто':'Панели',fmt(r[3]),fmt(r[6]),fmt(r[8]),+r[10]?fmt(r[11]):'—',fmt(r[14],1),r[16],result(+r[19])]));
}
if(trace.length){
 by('crash').hidden=false;
 const video=by('film'),slider=by('seek'),field=by('field'),canvas=by('chart'),ctx=canvas.getContext('2d'),n=trace.length;
 const series=[[13,'Перегрузка','g'],[14,'Смятие','м'],[18,'Глубина контакта','м'],[20,'Скорость узла','м/с'],[11,'Кинетическая энергия','Дж'],[21,'Шаг физики','мс'],[22,'Рендер','мс']];
 for(let [i,name] of series)field.add(new Option(name,i));
 slider.max=n-1;let current=0;video.src="crash.mp4";
 function draw(k){
  current=Math.max(0,Math.min(n-1,k));const r=trace[current];slider.value=current;
  by('frame').textContent='Кадр '+current+'  /  '+fmt(r[1]*1000,1)+' мс';
  by('metrics').innerHTML=series.map(([i,s,u])=>'<div class="line"><small>'+s+'</small><strong>'+fmt(r[i],i===18?4:2)+' '+u+'</strong></div>').join('');
  let values=trace.map(row=>+row[field.value]),max=Math.max(.0001,...values);ctx.clearRect(0,0,1800,230);
  let x=i=>1798*i/Math.max(1,n-1)+1;ctx.beginPath();
  values.forEach((v,i)=>ctx.lineTo(x(i),220-206*v/max));ctx.strokeStyle='#ff824c';ctx.lineWidth=4;ctx.stroke();
  ctx.fillStyle='#91e7bd';ctx.fillRect(x(current)-2,0,4,230);
 }
 function seek(k){video.pause();draw(k);video.currentTime=(current+.12)/30}
 const peak=i=>trace.reduce((p,row,k)=>+row[i]>+trace[p][i]?k:p,0);
 by('prev').onclick=()=>seek(current-1);by('next').onclick=()=>seek(current+1);
 by('peak').onclick=()=>{field.value=13;seek(peak(13))};by('deep').onclick=()=>{field.value=18;seek(peak(18))};
 by('contact').onclick=()=>seek(trace.findIndex(r=>+r[3]));slider.oninput=()=>seek(+slider.value);
 let other=[];
 function compare(){
  const c=by('compareChart'),cx=c.getContext('2d'),i=+field.value;
  cx.clearRect(0,0,c.width,c.height);
  const align=by('alignContact').checked;
  const contact=rows=>{const r=rows.find(v=>+v[3]);return r?+r[1]:0};
  const series=rows=>{let zero=align?contact(rows):0;return rows.map(r=>[+r[1]-zero,+r[i]])};
  const a=series(trace),b=series(other);
  let high=.0001,low=0,t0=0,t1=.0001;
  for(let [t,v] of a.concat(b))if(Number.isFinite(t)&&Number.isFinite(v)){
   high=Math.max(high,v);low=Math.min(low,v);t0=Math.min(t0,t);t1=Math.max(t1,t);
  }
  function line(rows,color){
   cx.beginPath();rows.forEach(([t,v],k)=>{if(!Number.isFinite(v)||!Number.isFinite(t))return;
    let x=1+1798*(t-t0)/(t1-t0),y=240-225*(v-low)/(high-low);
    if(k===0)cx.moveTo(x,y);else cx.lineTo(x,y)});
   cx.strokeStyle=color;cx.lineWidth=4;cx.stroke();
  }
  line(a,'#ff824c');if(b.length)line(b,'#91e7bd');
  if(align){cx.fillStyle='#b9c9dd';let x=1+1798*(-t0)/(t1-t0);cx.fillRect(x-1,0,2,250)}
 }
 by('alignContact').onchange=compare;
 by('otherFile').onchange=async e=>{
  const file=e.target.files[0];if(!file)return;
  try{
   if(file.size>50000000)throw Error('Файл слишком большой');
   const lines=(await file.text()).trim().split(/\r?\n/);
   const header=lines.shift().split(',');
   if(header.join(',')!==["frame","sim_s","video_s","contact","dynamic_mass_kg","com_x_m","com_y_m","com_z_m","px_Ns","py_Ns","pz_Ns","kinetic_J","rotational_J","speed_mps","smoothed_g","max_dent_m","beam_failures","pieces","max_depth_m","normal_impulse_sum_Ns","max_node_speed_mps","physics_ms","render_ms","rss_MiB"].join(','))throw Error('Несовместимый формат timeline.csv');
   const parsed=lines.map(r=>r.split(','));
   if(!parsed.length||parsed.some(r=>r.length!==header.length||!r.every(v=>v.trim()!==''&&Number.isFinite(+v))))throw Error('Некорректные данные');
   other=parsed;by('compareStatus').textContent='Загружено кадров: '+other.length;
  }catch(err){other=[];by('compareStatus').textContent=err.message}
  compare();
 };
 field.onchange=()=>{draw(current);compare()};compare();canvas.onclick=e=>seek(Math.round((n-1)*e.offsetX/canvas.clientWidth));
 for(let f of flags){
  let b=document.createElement('button');b.textContent='Кадр '+f[0]+' · '+(f[1]==='manifold_depth_m'?'Перекрытие '+fmt(f[2]*100,1)+' см':f[1]);
  b.onclick=()=>seek(+f[0]);by('notes').append(b);
 }
 if(flags.length)by('notes').insertAdjacentHTML('afterbegin','<p class="warn">Проверьте отмеченные кадры. Контакт расчётных оболочек может отличаться от видимой геометрии.</p>');
 function update(){if(!video.paused)draw(Math.floor(video.currentTime*30));requestAnimationFrame(update)}
 video.onseeked=()=>draw(Math.floor(video.currentTime*30));draw(0);update();
}
</script></html>)HTML";h.close();
}
}
