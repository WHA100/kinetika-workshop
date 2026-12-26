#include "logic.hpp"
#include <iostream>
#include <cstdlib>
#include <unistd.h>
static void require(bool b,const char* why){if(!b){std::cerr<<why<<"\n";std::exit(1);}}
int main(){
 Plan p;p.preset(33);
 int owner=p.parts.front().id;
 Logic::LogicGraph g;
 require(Logic::buildSpeedLimiter(g,owner),"template");
 require(Logic::checkLogicFile(g),"structural integrity");
 std::vector<int> ids;for(auto& part:p.parts)ids.push_back(part.id);
 require(Logic::prepare(g,&ids).ok(),"valid graph");
 LogicInstance a,b;a.build(g,p);b.build(g,p);
 auto step=[&](float kmh){a.speedLong=kmh/3.6f;a.speedFull=a.speedLong;a.evaluate(1.f/120);};
 step(59);require(a.positiveGasScale()==1,"below threshold");
 step(61);for(int i=0;i<20;i++)step(58);
 require(a.positiveGasScale()<.01f,"limiter engages and hysteresis holds");
 require(b.positiveGasScale()==1,"instances isolated");
 step(54);for(int i=0;i<40;i++)step(56);
 require(a.positiveGasScale()>.99f,"limiter releases");
 step(70);for(int i=0;i<25;i++)step(70);
 a.partBroken=[](int){return true;};for(int i=0;i<40;i++)step(70);
 require(a.positiveGasScale()>.99f,"owner failure releases");
 auto disconnected=g;disconnected.wires.erase(disconnected.wires.begin());
 require(!Logic::prepare(disconnected,&ids).ok(),"missing input");
 auto invalid=g;invalid.blocks[1].a=0;
 require(!Logic::prepare(invalid,&ids).ok(),"invalid thresholds");
 auto duplicate=g;duplicate.blocks.push_back(duplicate.blocks.front());
 require(!Logic::checkLogicFile(duplicate),"duplicate id");
 char tmp[]="/private/tmp/kin-logic-test-XXXXXX";
 int fd=mkstemp(tmp);require(fd>=0,"temporary file");close(fd);
 p.logic=g;
 require(p.save(tmp),"save graph");
 Plan restored;require(restored.load(tmp),"load graph");
 require(restored.logic.blocks.size()==g.blocks.size() && restored.logic.wires.size()==g.wires.size(),"round trip graph");
 require(restored.logic.ownerId==g.ownerId && restored.logic.blocks[1].a==g.blocks[1].a,"round trip parameters");
 unlink(tmp);
 Part steel=p.parts.front(),aluminium=steel,rubber=steel,glass=steel;
 steel.material=1;aluminium.material=2;rubber.material=3;glass.material=4;
 require(steel.mass()>aluminium.mass() && aluminium.mass()>glass.mass() && glass.mass()>rubber.mass(),"density ordering");
 require(std::abs(aluminium.mass()/steel.mass()-2700.f/7850.f)<1e-5f,"density ratio");
 Part larger=aluminium;larger.scale*=2;
 require(std::abs(larger.mass()/aluminium.mass()-8.f)<1e-4f,"volume scaling");
 char materialTmp[]="/private/tmp/kin-material-test-XXXXXX";
 int mfd=mkstemp(materialTmp);require(mfd>=0,"material temporary file");close(mfd);
 p.parts[0].material=2;
 require(p.save(materialTmp),"material save");
 Plan materialRestored;require(materialRestored.load(materialTmp),"material load");
 require(materialRestored.parts[0].material==2 && std::abs(materialRestored.parts[0].mass()-p.parts[0].mass())<.001f,"material round trip");
 p.parts[0].material=5;p.parts[0].custom.density=3200;p.parts[0].custom.yield=.12f;
 require(validMaterial(p.parts[0].custom),"valid custom");
 require(p.save(materialTmp),"custom save");
 require(materialRestored.load(materialTmp),"custom load");
 require(materialRestored.parts[0].material==5 && std::abs(materialRestored.parts[0].custom.density-3200)<.01f &&
         std::abs(materialRestored.parts[0].custom.yield-.12f)<1e-5f,"custom roundtrip");
 MaterialProfile invalidProfile;invalidProfile.density=-1;require(!validMaterial(invalidProfile),"invalid material");
 unlink(materialTmp);
 std::cout<<"Logic graph and runtime checks passed\n";
}
