#include "rotation_adapter.hpp"
#include <sstream>
#include <cassert>
using namespace epic;
int main(){
 rig::Rig r;rig::Joint j;j.name="Arm";j.sourceId=0;r.joints.push_back(j);
 std::istringstream in("EFRP1 1 degrees 1 0 0 0 1 0 0 0 1 2 body -1 - arm 0 Arm");
 auto p=adapter::load(in,r);
 std::array<adapter::Bone,2> bones{{{"body",-1,{},{}},{"arm",0,{1,2,3,0,0,0,7,8,9},{}}}};
 auto m=adapter::euler({0,0,std::numbers::pi/2});std::array<pose::Matrix,1> skin{m};
 adapter::Result out;assert(adapter::evaluate(p,bones,skin,out));assert(!out.write[0]&&out.write[1]);assert(std::abs(out.rotation[1][2]-90)<1e-4);
 assert(adapter::evaluate(p,bones,skin,out,0)&&!out.write[1]);
 assert(adapter::evaluate(p,bones,skin,out,.5)&&out.write[1]&&std::abs(out.rotation[1][2]-45)<1e-4);
 assert(adapter::evaluate(p,bones,skin,out,1)&&out.write[1]);
 assert(!adapter::evaluate(p,bones,skin,out,1.1));
 bones[1].name="wrong";assert(!adapter::evaluate(p,bones,skin,out));assert(out.write[1]);
 for(double y:{-std::numbers::pi/2,0.,std::numbers::pi/2}){
  auto a=adapter::angles(adapter::euler({.3,y,.5}));assert(a);
 }
}
