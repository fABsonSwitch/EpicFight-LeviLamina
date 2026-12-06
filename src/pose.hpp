#pragma once
#include "collision.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <optional>
#include <span>
namespace epic::pose {
using collision::Vec;
struct Quaternion {double x{},y{},z{},w{1};};
inline double dot(Quaternion a,Quaternion b){return a.x*b.x+a.y*b.y+a.z*b.z+a.w*b.w;}
inline std::optional<Quaternion> normalize(Quaternion q){
 double n=dot(q,q);if(!std::isfinite(n)||n<1e-20)return {};
 double s=1/std::sqrt(n);return Quaternion{q.x*s,q.y*s,q.z*s,q.w*s};
}
struct Transform{Vec translation{};Quaternion rotation{};Vec scale{1,1,1};};
// Epic Fight MathUtils.lerpQuaternion: shortest-sign normalized linear
// interpolation, not spherical interpolation. Translation and scale are linear.
// Inputs are decoded post-load joint transforms, NOT raw exporter matrices.
inline std::optional<Transform> interpolate(Transform a,Transform b,double t){
 if(!std::isfinite(t)||!collision::finite(a.translation)||!collision::finite(b.translation)||
 !collision::finite(a.scale)||!collision::finite(b.scale)||!normalize(a.rotation)||!normalize(b.rotation))return {};
 t=std::clamp(t,0.,1.);double s=1-t,k=dot(a.rotation,b.rotation)<0?-t:t;
 auto r=normalize({s*a.rotation.x+k*b.rotation.x,s*a.rotation.y+k*b.rotation.y,s*a.rotation.z+k*b.rotation.z,s*a.rotation.w+k*b.rotation.w});
 if(!r)return {};
 Transform out{a.translation+(b.translation-a.translation)*t,*r,a.scale+(b.scale-a.scale)*t};
 if(!collision::finite(out.translation)||!collision::finite(out.scale))return {};
 return out;
}
struct Key{double time{};Transform value;};
// Validate immutable tracks once at import; duplicates require explicit resolution
// during conversion, not arbitrary reordering during a frame.
inline bool validate(std::span<const Key> keys){
 if(keys.empty())return false;
 for(std::size_t i=0;i<keys.size();++i){
  auto const& k=keys[i];if(!std::isfinite(k.time)||k.time<0||(i&&keys[i-1].time>=k.time)||!interpolate(k.value,k.value,0))return false;
 }return true;
}
inline std::optional<Transform> sampleValidated(std::span<const Key> keys,double t){
 if(keys.empty()||!std::isfinite(t))return {};
 if(t<0)t+=keys.back().time; // source TransformSheet negative-time convention
 if(t<=keys.front().time)return interpolate(keys.front().value,keys.front().value,0);
 if(t>=keys.back().time)return interpolate(keys.back().value,keys.back().value,0);
 auto next=std::upper_bound(keys.begin(),keys.end(),t,[](double v,Key const& k){return v<k.time;});
 auto prev=next-1;return interpolate(prev->value,next->value,(t-prev->time)/(next->time-prev->time));
}
// Column-vector affine matrix, explicit row-major storage.
struct Matrix{std::array<double,16> m{1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1};};
inline Matrix multiply(Matrix const& a,Matrix const& b){
 Matrix r;
 for(unsigned i=0;i<4;++i)for(unsigned j=0;j<4;++j){double x=0;for(unsigned k=0;k<4;++k)x+=a.m[4*i+k]*b.m[4*k+j];r.m[4*i+j]=x;}
 return r;
}
inline std::optional<Matrix> matrix(Transform t){
 auto q=normalize(t.rotation);if(!q||!collision::finite(t.translation)||!collision::finite(t.scale))return {};
 double x=q->x,y=q->y,z=q->z,w=q->w;
 return Matrix{{(1-2*(y*y+z*z))*t.scale.x,2*(x*y-z*w)*t.scale.y,2*(x*z+y*w)*t.scale.z,t.translation.x,
 2*(x*y+z*w)*t.scale.x,(1-2*(x*x+z*z))*t.scale.y,2*(y*z-x*w)*t.scale.z,t.translation.y,
 2*(x*z-y*w)*t.scale.x,2*(y*z+x*w)*t.scale.y,(1-2*(x*x+y*y))*t.scale.z,t.translation.z,0,0,0,1}};
}
inline Vec transformPoint(Matrix const& m,Vec p){return {m.m[0]*p.x+m.m[1]*p.y+m.m[2]*p.z+m.m[3],m.m[4]*p.x+m.m[5]*p.y+m.m[6]*p.z+m.m[7],m.m[8]*p.x+m.m[9]*p.y+m.m[10]*p.z+m.m[11]};}
// Caller supplies validated parent-before-child hierarchy and effective local
// transforms (including bind pose and layer operations). No allocation per pose.
inline bool compose(std::span<const int> parents,std::span<const Matrix> locals,std::span<Matrix> globals){
 if(parents.size()!=locals.size()||globals.size()!=locals.size()||(!locals.empty()&&locals.data()==globals.data()))return false;
 for(std::size_t i=0;i<parents.size();++i){
  int p=parents[i];if(p< -1||(p>=0&&static_cast<std::size_t>(p)>=i))return false;
  for(double x:locals[i].m)if(!std::isfinite(x))return false;
  globals[i]=p<0?locals[i]:multiply(globals[static_cast<std::size_t>(p)],locals[i]);
  for(double x:globals[i].m)if(!std::isfinite(x))return false;
 }return true;
}
// Rigid joint socket only. Reject scale/shear until a verified collider
// retarget adapter defines how to preserve the source collider geometry.
inline std::optional<collision::Pose> rigidSocket(Matrix const& m){
 if(m.m[12]!=0||m.m[13]!=0||m.m[14]!=0||m.m[15]!=1)return {};
 collision::Pose p{{m.m[3],m.m[7],m.m[11]},{{{m.m[0],m.m[4],m.m[8]},{m.m[1],m.m[5],m.m[9]},{m.m[2],m.m[6],m.m[10]}}}};
 if(!collision::valid({p.position,{1,1,1},p.axis})||collision::dot(collision::cross(p.axis[0],p.axis[1]),p.axis[2])<.99999)return {};
 return p;
}
}
