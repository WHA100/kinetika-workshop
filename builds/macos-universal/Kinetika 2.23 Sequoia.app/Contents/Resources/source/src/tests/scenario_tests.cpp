#include "../workshop/scenario.hpp"
#include <cstdlib>
#include <iostream>
#include <unistd.h>
#define check(expr) do { if(!(expr)){std::cerr<<"Failed: " #expr << "\n";std::exit(1);} } while(0)
#include <filesystem>
int main(){
 using namespace Scenarios;
 Scenario a,b;a.enabled=true;a.seed=19;a.targetX=12;a.targetZ=-40;a.radius=3;
 char temp[]="/private/tmp/kin-scenario-XXXXXX";int fd=mkstemp(temp);check(fd>=0);close(fd);std::filesystem::path p(temp);
 check(a.save(p.string()));check(b.load(p.string()));check(b.enabled&&b.seed==19&&b.targetX==12);
 using R=Scenario::Result;
 check(b.arrival(10,12,-40,100,false)==R::Success);
 check(b.arrival(10,12,-40,99,false)==R::Running);
 check(b.arrival(10,12,-44,100,false)==R::Running);
 check(b.arrival(121,12,-40,100,false)==R::Failed);
 check(b.arrival(10,12,-40,100,true)==R::Failed);
 std::filesystem::remove(p);
}
