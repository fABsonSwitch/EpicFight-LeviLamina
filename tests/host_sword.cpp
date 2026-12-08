#include "host_sword.hpp"
#include "world_sword.hpp"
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

 // Reference world conversion: at yaw zero the source forward -Z
 // becomes world +Z; yaw 90 faces -X, and origin is at the feet.
 auto m=worldsword::modelToWorld({{10,64,20},0});assert(m);
 auto p=pose::transformPoint(*m,{0,1,-1});assert(p.x==10&&p.y==65&&p.z==21);
 m=worldsword::modelToWorld({{10,64,20},90});assert(m);
 p=pose::transformPoint(*m,{0,1,-1});assert(std::abs(p.x-9)<1e-7&&std::abs(p.z-20)<1e-7);
 auto mid=worldsword::interpolate({{0,64,0},179},{{2,64,0},-179},.5);
 assert(mid&&mid->feet.x==1&&std::abs(mid->yawDegrees-180)<1e-7);
 assert(!worldsword::interpolate({{0,0,0},0},{{10,0,0},0},.5));
 assert(!worldsword::bounds({1,0,0},{0,1,1}));
 auto b=worldsword::bounds({0,0,0},{2,2,2});assert(b&&b->half.x==1&&b->center.y==1);
 collision::StrikeLedger ledger;unsigned contacts=0;
 std::array<collision::OBB,1> boxes{collision::swordBox({})};
 auto worldQuery=[](collision::Box,std::span<collision::Target> out)->std::optional<std::size_t>{
  out[0]={99,{{0,0,0},{1,1,1}}};
  out[1]={1,{{0,0,0},{.1,.1,.1}}};
  out[2]=out[1];out[3]={2,{{100,0,0},{.1,.1,.1}}};return 4;
 };
 auto contact=[&](auto id){assert(id==1);++contacts;return true;};
 assert(worldsword::querySweep(boxes,99,ledger,2,worldQuery,contact));
 assert(worldsword::querySweep(boxes,99,ledger,2,worldQuery,contact));
 assert(contacts==1);
}
