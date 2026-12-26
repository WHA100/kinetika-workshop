#include "experiments.hpp"
int main(int argc,char** argv){
 try{return Lab::references(argc>1?argv[1]:"reference")?0:1;}
 catch(const std::exception& e){std::cerr<<e.what()<<"\n";return 2;}
}
