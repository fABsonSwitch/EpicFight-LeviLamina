#pragma once
#include "retarget.hpp"
#include <numbers>
#include <istream>
namespace epic::adapter {
using pose::Matrix;
using pose::Vec;
// Explicit experimental convention: column vectors, Rz*Ry*Rx. The profile
// must establish whether the actual engine uses it and what angle unit.
inline Matrix euler(Vec a){
 double x=std::cos(a.x),X=std::sin(a.x),y=std::cos(a.y),Y=std::sin(a.y),z=std::cos(a.z),Z=std::sin(a.z);
 return Matrix{{z*y,z*Y*X-Z*x,z*Y*x+Z*X,0,Z*y,Z*Y*X+z*x,Z*Y*x-z*X,0,-Y,y*X,y*x,0,0,0,0,1}};
}
inline std::optional<Vec> angles(Matrix const& m){
 auto r=retarget::rotation(m);if(!r)return {};
 auto const& a=r->m;
 double y=std::asin(std::clamp(-a[8],-1.,1.)),x{},z{};
 if(std::abs(std::cos(y))>1e-7){x=std::atan2(a[9],a[10]);z=std::atan2(a[4],a[0]);}
 else{x=0;z=std::atan2(-a[1],a[5]);}
 Vec out{x,y,z};auto check=euler(out);
 for(unsigned i=0;i<16;++i)if(std::abs(check.m[i]-a[i])>1e-6)return {};
 return out;
}
struct Entry{std::string name;int parent{-1},source{-1};};
struct Profile{unsigned slot{};double radiansPerUnit{1};Matrix basis{};std::vector<Entry> bones;bool anchorStockRoot{};};
// EFRP1 slot (0..2), units (degrees/radians), 9 row-major basis values,
// bone count, then name parent source-joint (or -), in target array order.
inline Profile load(std::istream& in,rig::Rig const& rig){
 Profile p;std::string magic,unit;unsigned count{};
 if(!(in>>magic>>p.slot>>unit)||magic!="EFRP1"||p.slot>2||(unit!="degrees"&&unit!="radians"))throw std::runtime_error("invalid calibration header");
 p.radiansPerUnit=unit=="degrees"?std::numbers::pi/180.:1.;
 for(unsigned i=0;i<3;++i)for(unsigned j=0;j<3;++j)if(!(in>>p.basis.m[i*4+j]))throw std::runtime_error("invalid calibration basis");
 auto b=retarget::rotation(p.basis,true);if(!b)throw std::runtime_error("invalid calibration basis");
 for(unsigned i=0;i<16;++i)if(std::abs(b->m[i]-p.basis.m[i])>1e-6)throw std::runtime_error("non-unit calibration basis");
 if(!(in>>count)||!count||count>rig::maxJoints)throw std::runtime_error("invalid calibration bone count");
 unsigned mapped=0;
 for(unsigned i=0;i<count;++i){
  Entry e;std::string source;
  if(!(in>>e.name>>e.parent>>source)||e.name.size()>128||source.size()>128||e.parent< -1||(e.parent>=0&&static_cast<unsigned>(e.parent)>=i))throw std::runtime_error("invalid calibration bone");
  for(auto const& old:p.bones)if(old.name==e.name)throw std::runtime_error("duplicate target bone");
  if(source!="-"){
   auto j=std::find_if(rig.joints.begin(),rig.joints.end(),[&](auto const& joint){return joint.name==source;});
   if(j==rig.joints.end()||j->sourceId>=rig.joints.size())throw std::runtime_error("unknown source joint");
   e.source=static_cast<int>(j->sourceId);++mapped;
  }
  p.bones.push_back(std::move(e));
 }
 std::string extra;if(!mapped||in>>extra)throw std::runtime_error("invalid calibration trailing data or empty mapping");
 return p;
}
struct Bone{std::string_view name;int parent;std::array<float,9> current,rest;};
struct Result{std::array<std::array<float,3>,rig::maxJoints> rotation{};std::array<bool,rig::maxJoints> write{};};
// Transactional rotation-only output; do not alter other slots or unmapped
// bones. Profiles are opt-in and must match the entire target hierarchy.
inline bool evaluate(Profile const& p,std::span<const Bone> bones,std::span<const Matrix> skin,Result& result,double weight=1.){
 if(!std::isfinite(weight)||weight<0||weight>1)return false;
 auto n=bones.size();if(n!=p.bones.size()||!n||n>rig::maxJoints||p.slot>2||!std::isfinite(p.radiansPerUnit)||p.radiansPerUnit<=0)return false;
 std::array<retarget::BoneMapping,rig::maxJoints> map{};
 std::array<Matrix,rig::maxJoints> stock{},rest{},stockGlobal{},blendedGlobal{};
 auto k=3*p.slot;Result candidate;
 for(std::size_t i=0;i<n;++i){
  auto const& b=bones[i];auto const& e=p.bones[i];
  if(b.name!=e.name||b.parent!=e.parent||e.parent< -1||(e.parent>=0&&static_cast<std::size_t>(e.parent)>=i))return false;
  auto convert=[&](std::array<float,9> const& v)->std::optional<Matrix>{
   Vec a{v[k]*p.radiansPerUnit,v[k+1]*p.radiansPerUnit,v[k+2]*p.radiansPerUnit};
   if(!collision::finite(a)||std::abs(a.x)>1000||std::abs(a.y)>1000||std::abs(a.z)>1000)return {};
   return euler(a);
  };
  auto c=convert(b.current),r=convert(b.rest);if(!c||!r)return false;
  stock[i]=*c;rest[i]=e.parent<0?*r:pose::multiply(rest[static_cast<std::size_t>(e.parent)],*r);
  stockGlobal[i]=e.parent<0?*c:pose::multiply(stockGlobal[static_cast<std::size_t>(e.parent)],*c);
  map[i]={e.parent,e.source,static_cast<std::uint16_t>(e.source>=0?epic::rightArm:0),rest[i]};
 }
 // rightArm here is an internal gate for explicitly selected profile bones,
 // not an assertion that every selected target is an arm.
 retarget::Output output;
 Matrix anchor;
 if(p.anchorStockRoot){if(p.bones[0].name!="root"||p.bones[0].parent!=-1||p.bones[0].source>=0)return false;anchor=stockGlobal[0];}
 if(!retarget::evaluate({map.data(),n},{stock.data(),n},skin,p.basis,{Owner::stock,Owner::stock,Owner::epic,rightArm},output,anchor))return false;
 // Blend in model space, then solve the local rotation relative to the
 // ACTUAL blended parent. Independent local blending of opposing rotations
 // creates a visibly incorrect intermediate held-item orientation.
 for(std::size_t i=0;i<n;++i){
  auto const& e=p.bones[i];auto parent=e.parent;
  if(e.source<0||weight==0){
   blendedGlobal[i]=parent<0?stock[i]:pose::multiply(blendedGlobal[static_cast<std::size_t>(parent)],stock[i]);
   continue;
  }
  auto desired=output.global[i];
  if(weight<1){
   auto a=source::decompose(stockGlobal[i]),b=source::decompose(desired);
   if(!a||!b)return false;
   auto blended=pose::interpolate(*a,*b,weight);if(!blended)return false;
   auto m=source::sourceMatrix(*blended);if(!m)return false;desired=*m;
  }
  blendedGlobal[i]=desired;
  auto local=parent<0?desired:pose::multiply(retarget::transposeRotation(blendedGlobal[static_cast<std::size_t>(parent)]),desired);
  auto a=angles(local);if(!a)return false;
  candidate.rotation[i]={static_cast<float>(a->x/p.radiansPerUnit),static_cast<float>(a->y/p.radiansPerUnit),static_cast<float>(a->z/p.radiansPerUnit)};
  for(float v:candidate.rotation[i])if(!std::isfinite(v))return false;
  candidate.write[i]=true;
 }
 result=candidate;return true;
}
}
