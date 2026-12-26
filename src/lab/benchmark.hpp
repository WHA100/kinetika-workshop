#pragma once
#include "experiments.hpp"
#include <numeric>
namespace Lab {
struct Timings{
 vector<double> samples;
 void add(Clock::time_point start){samples.push_back(elapsed(start));}
 double mean()const{return accumulate(samples.begin(),samples.end(),0.)/max(size_t(1),samples.size());}
 double quantile(double q)const{
  auto s=samples;sort(s.begin(),s.end());
  return s.empty()?0:s[max(0,int(ceil(q*s.size()))-1)];
 }
};
template<class Render>
bool benchmark(const fs::path& dir,Render render){
 auto f=output(dir/"benchmark.csv");
 auto raw=output(dir/"timings.csv");
 f<<"scene,target,vehicles,nodes,initial_constraints,steps,mean_ms,p50_ms,p95_ms,max_ms,render_samples,render_mean_ms,render_p95_ms,rss_before_MiB,rss_max_sample_MiB,damaged_vehicles,fragments,finite,max_mass_error_kg,step_budget_met\n";
 raw<<"scene,target,step,physics_ms,render_ms,rss_MiB,fragments\n";
 bool pass=true;
 auto write=[&](Str scene,int target,int cars,int nodes,int beams,const Timings& cpu,const Timings& gpu,double before,double peak,int damaged,int pieces,bool stable,double error){
  f<<scene<<","<<target<<","<<cars<<","<<nodes<<","<<beams<<","<<cpu.samples.size()<<","<<cpu.mean()<<","<<cpu.quantile(.5)<<","<<cpu.quantile(.95)<<","<<cpu.quantile(1)<<","<<gpu.samples.size()<<","<<gpu.mean()<<","<<gpu.quantile(.95)<<","<<before<<","<<peak<<","<<damaged<<","<<pieces<<","<<stable<<","<<error<<","<<(cpu.quantile(.95)<dt*1000)<<"\n";f.flush();
  pass&=stable&&error<.1;
 };
 for(int target:{1000,10000,100000,1000000}){
  status(dir,"Узлы    /    "+num(target));
  double before=rss();
  int blocks=(target+SoftBody::N-1)/SoftBody::N;
  vector<SoftBody> cells;cells.reserve(blocks);
  Part p;p.k=Panel;
  for(int j=0;j<blocks;j++){
   cells.emplace_back(p);
   cells.back().nodes[j%SoftBody::N].v=Y*6;
  }
  Timings cpu;double peak=rss();bool finite=true;
  for(int i=-2;i<12;i++){
   auto t=Clock::now();
   for(auto& cell:cells)cell.solve(dt,O);
   if(i<0)continue;
   cpu.add(t);
   for(auto& cell:cells){
    finite&=isfinite(cell.strain)&&isfinite(cell.plastic);
    for(auto& node:cell.nodes)finite&=good(node.x)&&good(node.v);
   }
   double mem=rss();peak=max(peak,mem);
   raw<<"panels,"<<target<<","<<i<<","<<cpu.samples.back()<<",,"<<mem<<",0\n";
  }
  write("panels",target,0,blocks*SoftBody::N,blocks*cells[0].beams.size(),cpu,{},before,peak,0,0,finite,0);
 }
 for(int total:{1,10,50,100}){
  status(dir,"Встречные столкновения    /    "+num(total));
  double before=rss();
  Plan p;p.preset(33);p.zone=2;
  Simulation s(p);
  vector<unique_ptr<Simulation>> others;
  if(total==1)s.startTest(140);
  else{
   for(int i=0;i<total;i++){
    int j=i/2,side=i%2?-1:1;
    V at(980+8.f*(j%10),.02f,32.f*(j/10)+side*7.f);
    auto q=Q(Y,side<0?PI:0.f);
    if(i)others.push_back(make_unique<Simulation>(p,false,&s,pos(at,q)));
    else{
     auto* b=s.links.at(0).body;
     b->translate(at-s.start);b->setInterpolationWorldTransform(b->getWorldTransform());s.world.updateSingleAabb(b);s.start=at;
    }
    s.world.residents.back()->links.at(0).body->setLinearVelocity(-Z*(side*26.f));
   }
  }
  double peak=rss(),error=0;
  bool stable=true;
  Timings cpu,gpu;
  int beams=0,nodes=0,damaged=0,pieces=0;
  vector<double> baseline;
  for(auto* car:s.world.residents){
   baseline.push_back(Measurements(*car).weight);
   nodes+=car->nodesCount();beams+=car->beamCount();
  }
  // The scene is drawn only at sample ticks. Timing ends at a GPU
  // fence and excludes swap, telemetry and screen capture.
  render(s,total);
  for(int i=0;i<96;i++){
   auto begin=Clock::now();
   s.step({},dt);
   cpu.add(begin);
   int j=0;damaged=pieces=0;
   for(auto* car:s.world.residents){
    auto m=Measurements(*car);stable&=m.valid&&isfinite(car->maxDent);
    error=max(error,abs(baseline[j++]-m.weight));
    pieces+=car->pieceCount();
    damaged+=car->maxDent>.01f;
    for(auto& [key,skin]:car->soft)for(auto& n:skin.nodes)stable&=good(n.point())&&good(n.v);
    for(auto& [key,frame]:car->frames)if(frame.enabled)for(auto& n:frame.nodes)stable&=good(n.v)&&good(n.x);
   }
   bool draw=stable&&i%8==7;
   if(draw)gpu.samples.push_back(render(s,total));
   double mem=rss();peak=max(peak,mem);
   raw<<"vehicles,"<<total<<","<<i<<","<<cpu.samples.back()<<",";
   if(draw)raw<<gpu.samples.back();
   raw<<","<<mem<<","<<pieces<<"\n";
   if(!stable)break;
  }
  write("vehicles",total,total,nodes,beams,cpu,gpu,before,peak,damaged,pieces,stable,error);
  pass&=damaged==total&&pieces>0;
 }
 f.close();raw.close();return pass;
}
}
