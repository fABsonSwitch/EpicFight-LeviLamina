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
 // A source arm and item with different global axes: the blended held
 // item global rotation must equal the independently interpolated source
 // orientation, regardless of its parent's changing local rotation.
 rig::Rig two;rig::Joint arm;arm.name="Arm";arm.sourceId=0;two.joints.push_back(arm);
 rig::Joint tool;tool.name="Tool";tool.sourceId=1;two.joints.push_back(tool);
 std::istringstream chain("EFRP1 1 degrees 1 0 0 0 1 0 0 0 1 2 arm -1 Arm item 0 Tool");
 auto profile=adapter::load(chain,two);
 std::array<adapter::Bone,2> input{{{"arm",-1,{},{}},{"item",0,{},{}}}};
 auto target=adapter::euler({0,std::numbers::pi/2,0});
 std::array<pose::Matrix,2> sourcePose{adapter::euler({std::numbers::pi/2,0,0}),target};
 assert(adapter::evaluate(profile,input,sourcePose,out,.5));
 auto rot=[&](unsigned i){auto v=out.rotation[i];return adapter::euler({v[0]*profile.radiansPerUnit,v[1]*profile.radiansPerUnit,v[2]*profile.radiansPerUnit});};
 auto actual=pose::multiply(rot(0),rot(1));auto expected=adapter::euler({0,std::numbers::pi/4,0});
 for(unsigned i=0;i<16;++i)assert(std::abs(actual.m[i]-expected.m[i])<1e-6);
 // Incoming combo pose starts exactly at the prior rendered pose,
 // including its tool's compensated global orientation.
 adapter::Result prior=out,chainPose;
 assert(adapter::evaluate(profile,input,sourcePose,chainPose,0,&prior));
 for(unsigned i=0;i<2;++i){
  assert(chainPose.write[i]);
  auto a=chainPose.rotation[i],b=prior.rotation[i];
  auto ma=adapter::euler({a[0]*profile.radiansPerUnit,a[1]*profile.radiansPerUnit,a[2]*profile.radiansPerUnit});
  auto mb=adapter::euler({b[0]*profile.radiansPerUnit,b[1]*profile.radiansPerUnit,b[2]*profile.radiansPerUnit});
  for(unsigned j=0;j<16;++j)assert(std::abs(ma.m[j]-mb.m[j])<1e-6);
 }
 assert(adapter::evaluate(profile,input,sourcePose,chainPose,1,&prior));
 assert(adapter::evaluate(profile,input,sourcePose,out,1));
 for(unsigned i=0;i<2;++i)for(unsigned j=0;j<3;++j)assert(std::abs(chainPose.rotation[i][j]-out.rotation[i][j])<1e-4);
 // Stock root yaw remains untouched and is not subtracted from the
 // intended combat pose.
 std::istringstream anchorProfile("EFRP1 1 degrees 1 0 0 0 1 0 0 0 1 2 root -1 - waist 0 Arm");
 auto anchored=adapter::load(anchorProfile,two);anchored.anchorStockRoot=true;
 std::array<adapter::Bone,2> baseBones{{{"root",-1,{0,0,0,0,40,0,1,1,1},{}},{"waist",0,{},{}}}};
 std::array<pose::Matrix,2> basePose{adapter::euler({.4,0,0}),{}};
 assert(adapter::evaluate(anchored,baseBones,basePose,out));
 assert(!out.write[0]&&out.write[1]);
 assert(std::abs(out.rotation[1][0]-.4/anchored.radiansPerUnit)<1e-4);
 assert(std::abs(out.rotation[1][1])<1e-4);
 // The same physical orientation must survive branch selection across
 // +/-180 and across the +/-90 degree pitch singularity.
 auto rad=[](double d){return d*std::numbers::pi/180.;};
 auto near=adapter::continuousAngles({0,0,rad(-179)},{0,0,rad(179)});
 assert(std::abs(near.z-rad(181))<1e-8);
 auto target2=adapter::euler({.2,rad(91),.3});
 auto canonical=adapter::angles(target2);assert(canonical);
 auto selected=adapter::continuousAngles(*canonical,{.2,rad(89),.3});
 assert(std::abs(selected.y-rad(91))<1e-7);
 auto check2=adapter::euler(selected);
 for(unsigned i=0;i<16;++i)assert(std::abs(check2.m[i]-target2.m[i])<1e-7);
 // A 30-degree rigid leg lifts its sole compared with the neutral
 // stance. Keep the lowest sole at the original support height.
 adapter::Profile feet;feet.slot=1;feet.anchorStockRoot=true;
 feet.bones={{"root",-1,-1},{"rightleg",0,0},{"leftleg",0,1}};
 std::array<adapter::Bone,3> footBones{};
 for(unsigned i=0;i<3;++i){footBones[i].name=feet.bones[i].name;footBones[i].parent=feet.bones[i].parent;}
 footBones[1].rest=footBones[1].current={-1.9f,12,0,0,0,0,1,1,1};
 footBones[2].rest=footBones[2].current={1.9f,12,0,0,0,0,1,1,1};
 std::array<pose::Matrix,3> neutral{},lift{};
 lift[1]=lift[2]=adapter::euler({rad(30),0,0});
 assert(std::abs(adapter::groundedHeight(feet,footBones,neutral,neutral))<1e-6);
 auto correction=adapter::groundedHeight(feet,footBones,neutral,lift);
 assert(std::abs(correction-(-12+12*std::cos(rad(30))+2*std::sin(rad(30))))<1e-6);
 lift[2]={};assert(std::abs(adapter::groundedHeight(feet,footBones,neutral,lift))<1e-6);
 footBones[1].current[1]=11;assert(adapter::groundedHeight(feet,footBones,neutral,lift)==0);
 for(double y:{-std::numbers::pi/2,0.,std::numbers::pi/2}){
  auto a=adapter::angles(adapter::euler({.3,y,.5}));assert(a);
 }
}
