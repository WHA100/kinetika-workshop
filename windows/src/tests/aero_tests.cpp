#include "../systems/aero_model.hpp"
#include <cassert>
#include <cmath>
int main(){
 auto zero=Aero::coefficients(40,0,0);
 assert(std::abs(zero.cl)<1e-6&&zero.cd>0);
 auto up=Aero::coefficients(40,-4,0),down=Aero::coefficients(40,4,0);
 assert(up.cl>0&&down.cl<0&&std::abs(up.cl+down.cl)<1e-5);
 auto stalled=Aero::coefficients(20,-30,0);
 assert(stalled.stall>up.stall&&stalled.cd>up.cd);
 auto flap=Aero::coefficients(40,-4,0,.2f);
 assert(std::abs(flap.cd-up.cd-.2f)<1e-5);
}
