#pragma once
#include "rig.hpp"
#include "ownership.hpp"
#include <array>
#include <span>
namespace epic::retarget {
using pose::Matrix;
using pose::Vec;
// Mathematical matrices in model space. A concrete renderer adapter must
// supply a verified source-to-target basis and actual target bind pose.
// This transfers rotations only; translation, root motion and scale parity
// are separate work. No guess based on bone names or resource pack geometry.
inline std::optional<Matrix> rotation(Matrix const& input,bool allowReflection=false,bool repairSource=false){
 if(!source::affine(input))return {};
 Matrix r;std::array<Vec,3> columns{};
 for(unsigned i=0;i<3;++i){
  Vec v{input.m[i],input.m[4+i],input.m[8+i]};
  auto len=std::sqrt(collision::dot(v,v));if(!std::isfinite(len)||len<1e-8)return {};
  v=v*(1/len);columns[i]=v;r.m[i]=v.x;r.m[4+i]=v.y;r.m[8+i]=v.z;
 }
 if(repairSource){
  auto fixed=collision::repairSourceAxes(columns);if(!fixed)return {};
  columns=*fixed;
  for(unsigned i=0;i<3;++i){auto v=columns[i];r.m[i]=v.x;r.m[4+i]=v.y;r.m[8+i]=v.z;}
 }
 for(unsigned i=0;i<3;++i)for(unsigned j=i+1;j<3;++j)
  if(std::abs(collision::dot(columns[i],columns[j]))>1e-5)return {};
 auto det=collision::dot(collision::cross(columns[0],columns[1]),columns[2]);
 if(std::abs(std::abs(det)-1)>1e-5||(!allowReflection&&det<0))return {};
 return r;
}
inline Matrix transposeRotation(Matrix const& m){
 Matrix out;
 for(unsigned i=0;i<3;++i)for(unsigned j=0;j<3;++j)out.m[4*i+j]=m.m[4*j+i];
 return out;
}
struct BoneMapping{
 int parent{-1};int sourceId{-1};std::uint16_t channel{};
 Matrix targetRestGlobal{};
};
struct Output{
 std::array<Matrix,rig::maxJoints> local{},global{};
};
// Fail closed, and publish output only after validating every mapped bone.
// Unmapped/unowned local transforms remain bit-identical to the stock pose.
// The parent may still move a child naturally through normal hierarchy rules.
inline bool evaluate(std::span<const BoneMapping> map,std::span<const Matrix> stock,
                     std::span<const Matrix> sourceSkin,Matrix const& sourceToTarget,
                     Ownership ownership,Output& output,Matrix const& modelAnchor={}){
 const auto n=map.size();
 if(!n||n>rig::maxJoints||stock.size()!=n)return false;
 constexpr std::uint16_t allowed=torso|head|rightArm|leftArm|rightLeg|leftLeg|root;
 auto basis=rotation(sourceToTarget,true);auto anchor=rotation(modelAnchor);if(!basis||!anchor)return false;
 // The basis is pure orthogonal, including optional handedness conversion.
 for(unsigned i=0;i<16;++i)if(std::abs(sourceToTarget.m[i]-basis->m[i])>1e-5)return false;
 if(ownership.bones&~allowed)return false;
 auto inverseBasis=transposeRotation(*basis);
 Output candidate;
 for(std::size_t i=0;i<n;++i){
  auto const& m=map[i];
  if(m.parent< -1||(m.parent>=0&&static_cast<std::size_t>(m.parent)>=i)||
     m.sourceId< -1||!source::affine(stock[i])||(m.channel&~allowed))return false;
  candidate.local[i]=stock[i];
  if(ownership.pose==Owner::epic&&(ownership.bones&m.channel)&&m.sourceId>=0){
   if(static_cast<std::size_t>(m.sourceId)>=sourceSkin.size())return false;
   auto src=rotation(sourceSkin[static_cast<std::size_t>(m.sourceId)],false,true);
   auto rest=rotation(m.targetRestGlobal);
   auto original=rotation(stock[i]);
   if(!src||!rest||!original)return false;
   auto desired=pose::multiply(*anchor,pose::multiply(pose::multiply(pose::multiply(*basis,*src),inverseBasis),*rest));
   if(m.parent>=0){
    auto parent=rotation(candidate.global[static_cast<std::size_t>(m.parent)]);
    if(!parent)return false;
    desired=pose::multiply(transposeRotation(*parent),desired);
   }
   // Preserve target local pivots/translation and positive column scales.
   for(unsigned c=0;c<3;++c){
    Vec col{stock[i].m[c],stock[i].m[4+c],stock[i].m[8+c]};
    auto scale=std::sqrt(collision::dot(col,col));
    for(unsigned r=0;r<3;++r)candidate.local[i].m[4*r+c]=desired.m[4*r+c]*scale;
   }
  }
  candidate.global[i]=m.parent<0?candidate.local[i]:pose::multiply(candidate.global[static_cast<std::size_t>(m.parent)],candidate.local[i]);
  if(!source::affine(candidate.global[i]))return false;
 }
 output=std::move(candidate);return true;
}
}
