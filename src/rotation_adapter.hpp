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
// Rz*Ry*Rx has two equivalent Euler branches. Select the representation
// nearest the preceding rendered pose, instead of sending 360-degree
// discontinuities or flipping two axes at the pitch singularity.
// This changes representation only, never the target rotation matrix.
inline Vec continuousAngles(Vec canonical,Vec previous){
 constexpr double pi=std::numbers::pi;
 auto nearest=[](double value,double ref){return ref+std::remainder(value-ref,2*std::numbers::pi);};
 auto wrap=[&](Vec a){return Vec{nearest(a.x,previous.x),nearest(a.y,previous.y),nearest(a.z,previous.z)};};
 auto a=wrap(canonical),b=wrap({canonical.x+pi,pi-canonical.y,canonical.z+pi});
 auto score=[&](Vec v){auto d=v-previous;return collision::dot(d,d);};
 auto best=score(a)<=score(b)?a:b;
 // At the singularity, preserve the prior X twist and compensate Z.
 // Only accept a candidate which reconstructs the intended rotation.
 if(std::abs(std::cos(canonical.y))<1e-7){
  double x=previous.x;
  double z=canonical.z+(canonical.y>0?x:-x);
  auto c=wrap({x,canonical.y,z});
  auto target=euler(canonical),actual=euler(c);bool equivalent=true;
  for(unsigned i=0;i<16;++i)if(std::abs(target.m[i]-actual.m[i])>1e-6)equivalent=false;
  if(equivalent&&score(c)<score(best))best=c;
 }
 return best;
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
struct Result{std::array<std::array<float,3>,rig::maxJoints> rotation{};std::array<bool,rig::maxJoints> write{};float rootHeightOffset{};};
// Mojang stock humanoid geometry: feet are 12 pixels below hip pivots,
// and the 4x4 pixel sole extends two pixels either side of its centre.
// Compare the *actual blended* rigid-leg support against the stock pose.
// This is a render-only vertical adjustment, not world movement or IK.
inline double soleHeight(Matrix const& root,Matrix const& leg,Vec hip){
 double lowest=1e9;
 for(double x:{-2.,2.})for(double y:{-12.,0.})for(double z:{-2.,2.}){
  auto v=pose::transformPoint(root,hip)+pose::transformPoint(leg,{x,y,z});
  lowest=std::min(lowest,v.y);
 }
 return lowest;
}
inline float groundedHeight(Profile const& p,std::span<const Bone> bones,
 std::span<const Matrix> stock,std::span<const Matrix> blended){
 if(!p.anchorStockRoot||p.slot!=1||bones.empty()||stock.size()!=bones.size()||blended.size()!=bones.size())return 0;
 double a=1e9,b=1e9;unsigned legs=0;
 for(std::size_t i=1;i<bones.size();++i){
  auto const& e=p.bones[i];if(e.name!="rightleg"&&e.name!="leftleg")continue;
  if(e.parent!=0||e.source<0)return 0;
  auto const& t=bones[i].current;auto const& rest=bones[i].rest;
  for(unsigned j=0;j<3;++j)if(!std::isfinite(t[j])||std::abs(t[j]-rest[j])>.001)return 0;
  Vec hip{rest[0],rest[1],rest[2]};
  if(!collision::finite(hip)||std::abs(hip.y-12)>.001||std::abs(hip.z)>.001||std::abs(std::abs(hip.x)-1.9)>.001)return 0;
  a=std::min(a,soleHeight(stock[0],stock[i],hip));
  b=std::min(b,soleHeight(blended[0],blended[i],hip));++legs;
 }
 return legs==2&&std::isfinite(a)&&std::isfinite(b)?static_cast<float>(std::clamp(a-b,-3.,3.)):0.f;
}
// Called only within the same actor, clip instance, hierarchy and generation.
inline void maintainContinuity(Result& next,Result const& previous,std::size_t n,double unit){
 if(!std::isfinite(unit)||unit<=0||n>rig::maxJoints)return;
 for(std::size_t i=0;i<n;++i)if(next.write[i]&&previous.write[i]){
  auto const& a=next.rotation[i];auto const& b=previous.rotation[i];
  Vec x{a[0]*unit,a[1]*unit,a[2]*unit},y{b[0]*unit,b[1]*unit,b[2]*unit};
  if(!collision::finite(x)||!collision::finite(y))continue;
  auto out=continuousAngles(x,y);
  // Avoid extreme cumulative angles on abnormal imported clips.
  if(std::abs(out.x)>8*std::numbers::pi||std::abs(out.y)>8*std::numbers::pi||std::abs(out.z)>8*std::numbers::pi)continue;
  next.rotation[i]={static_cast<float>(out.x/unit),static_cast<float>(out.y/unit),static_cast<float>(out.z/unit)};
 }
}
// Transactional rotation-only output; do not alter other slots or unmapped
// bones. Profiles are opt-in and must match the entire target hierarchy.
inline bool evaluate(Profile const& p,std::span<const Bone> bones,std::span<const Matrix> skin,Result& result,double weight=1.,Result const* from=nullptr){
 if(!std::isfinite(weight)||weight<0||weight>1)return false;
 auto n=bones.size();if(n!=p.bones.size()||!n||n>rig::maxJoints||p.slot>2||!std::isfinite(p.radiansPerUnit)||p.radiansPerUnit<=0)return false;
 std::array<retarget::BoneMapping,rig::maxJoints> map{};
 std::array<Matrix,rig::maxJoints> stock{},rest{},stockGlobal{},blendedGlobal{},transitionGlobal{};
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
  auto start=*c;
  if(from&&e.source>=0&&from->write[i]){
   auto const& a=from->rotation[i];
   Vec v{a[0]*p.radiansPerUnit,a[1]*p.radiansPerUnit,a[2]*p.radiansPerUnit};
   if(!collision::finite(v))return false;
   start=euler(v);
  }
  transitionGlobal[i]=e.parent<0?start:pose::multiply(transitionGlobal[static_cast<std::size_t>(e.parent)],start);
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
  if(e.source<0||(weight==0&&!from)){
   blendedGlobal[i]=parent<0?stock[i]:pose::multiply(blendedGlobal[static_cast<std::size_t>(parent)],stock[i]);
   continue;
  }
  auto desired=output.global[i];
  if(weight<1){
   auto a=source::decompose(transitionGlobal[i]),b=source::decompose(desired);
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
 if(weight>0||from)candidate.rootHeightOffset=groundedHeight(p,bones,{stockGlobal.data(),n},{blendedGlobal.data(),n});
 result=candidate;return true;
}
}
