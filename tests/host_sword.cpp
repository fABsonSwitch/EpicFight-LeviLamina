#include "host_sword.hpp"
#include <cassert>
using namespace epic;
int main(){
 rig::Rig r;rig::Joint root;root.name="Root";root.sourceId=0;
 rig::Joint tool;tool.name="Tool_R";tool.sourceId=1;tool.parent=0;r.joints={root,tool};
 std::array<rig::BoundClip,3> clips;
 for(auto& c:clips){c.tracks.resize(2);c.tracks[1]={{0,{}},{.1,{{2,0,0},{},{1,1,1}}}};}
 host::SwordCombat host(42);
 Eligibility e{true,true,false,true,false};
 host.advance(0,e);assert(host.accept({1,42,1,Command::enter},0,e));assert(host.accept({1,42,2,Command::attack},0,e));
 auto world=[](float)->std::optional<pose::Matrix>{return pose::Matrix{};};
 unsigned calls=0,queries=0;
 auto query=[&](collision::Box box,std::span<collision::Target> out)->std::optional<std::size_t>{
  ++queries;assert(box.half.x>0&&box.half.y>0&&box.half.z>0);
  out[0]={99,{{1,0,-.35},{1,1,1}}}; // attacker
  out[1]={1,{{1,0,-.35},{1,1,1}}};
  out[2]=out[1]; // duplicate
  out[3]={2,{{1,0,-.35},{1,1,1}}};
  out[4]={3,{{100,0,0},{.1,.1,.1}}}; // out of sweep
  return 5;
 };
 auto damage=[&](std::uint64_t id){assert(id==1||id==2);++calls;return id==2;};
 host.advance(1,e);assert(host.tickDamage(1,e,99,r,clips,1,2,world,query,damage));assert(calls==2);
 assert(!host.tickDamage(1,e,99,r,clips,1,2,world,query,damage));
 host.advance(2,e);assert(host.tickDamage(2,e,99,r,clips,1,2,world,query,damage));assert(calls==2&&queries==2);
 host.advance(8,e);assert(host.accept({1,42,3,Command::attack},8,e));
 host.advance(10,e);assert(host.tickDamage(10,e,99,r,clips,1,1,world,query,damage));assert(calls==4);
 host.advance(11,e);assert(host.tickDamage(11,e,99,r,clips,1,1,world,query,damage));assert(calls==4&&queries==3);
 host.advance(16,e);assert(host.accept({1,42,4,Command::attack},16,e));
 host.advance(18,e);auto invalid=[](float)->std::optional<pose::Matrix>{return {};};
 assert(!host.tickDamage(18,e,99,r,clips,1,1,invalid,query,damage));
 assert(!host.tickDamage(18,e,99,r,clips,1,1,world,query,damage));
 e.sleeping=true;host.advance(19,e);assert(!host.tickDamage(19,e,99,r,clips,1,1,world,query,damage));
 assert(calls==4&&!host.battle());
}
