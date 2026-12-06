#pragma once
#include "source_track.hpp"
namespace epic::source {
using pose::Matrix;
using pose::Transform;
using pose::Quaternion;
using pose::Vec;
inline bool affine(Matrix const& a){
 for(double x:a.m)if(!std::isfinite(x))return false;
 return std::abs(a.m[12])<1e-6&&std::abs(a.m[13])<1e-6&&std::abs(a.m[14])<1e-6&&std::abs(a.m[15]-1)<1e-6;
}
// JSON loader load(float[]) then transpose: the resulting mathematical
// matrix has the JSON's row-major order (translation at indices 3,7,11).
inline std::optional<Matrix> exporterMatrix(std::span<const double,16> v){
 Matrix m;
 for(unsigned i=0;i<16;++i)m.m[i]=static_cast<float>(v[i]);
 if(!affine(m))return {};
 return m;
}
// JsonAssetLoader.BLENDER_TO_MINECRAFT_COORD = rotation -90 degrees around X.
inline constexpr Matrix rootCorrection{{1,0,0,0,0,0,1,0,0,-1,0,0,0,0,0,1}};
inline std::optional<Matrix> localBind(std::span<const double,16> raw,bool root){
 auto m=exporterMatrix(raw);if(!m)return {};
 return root?pose::multiply(rootCorrection,*m):*m;
}
inline std::optional<Matrix> inverseAffine(Matrix const& a){
 if(!affine(a))return {};
 auto const& m=a.m;
 double d=m[0]*(m[5]*m[10]-m[6]*m[9])-m[1]*(m[4]*m[10]-m[6]*m[8])+m[2]*(m[4]*m[9]-m[5]*m[8]);
 if(!std::isfinite(d)||std::abs(d)<1e-12)return {};
 Matrix r{{(m[5]*m[10]-m[6]*m[9])/d,(m[2]*m[9]-m[1]*m[10])/d,(m[1]*m[6]-m[2]*m[5])/d,0,
 (m[6]*m[8]-m[4]*m[10])/d,(m[0]*m[10]-m[2]*m[8])/d,(m[2]*m[4]-m[0]*m[6])/d,0,
 (m[4]*m[9]-m[5]*m[8])/d,(m[1]*m[8]-m[0]*m[9])/d,(m[0]*m[5]-m[1]*m[4])/d,0,0,0,0,1}};
 auto t=pose::transformPoint(r,{-m[3],-m[7],-m[11]});
 r.m[3]=t.x;r.m[7]=t.y;r.m[11]=t.z;
 return affine(r)?std::optional<Matrix>{r}:std::nullopt;
}
// OpenMatrix4f.toQuaternion transposes into scratch, normalizes mathematical
// ROWS and uses reverse-sign off-diagonal differences. toScaleVector uses
// COLUMN lengths. Preserve this unusual behavior rather than generic TRS.
inline std::optional<Transform> decompose(Matrix const& a){
 if(!affine(a))return {};
 auto m=a.m;
 auto length=[](double x,double y,double z){return std::sqrt(x*x+y*y+z*z);};
 Vec scale{length(m[0],m[4],m[8]),length(m[1],m[5],m[9]),length(m[2],m[6],m[10])};
 Quaternion q;
 double row[3]{length(m[0],m[1],m[2]),length(m[4],m[5],m[6]),length(m[8],m[9],m[10])};
 if(row[0]>0&&row[1]>0&&row[2]>0){
  for(unsigned i=0;i<3;++i)for(unsigned j=0;j<3;++j)m[4*i+j]/=row[i];
  double tr=m[0]+m[5]+m[10],s;
  if(tr>=0){s=2*std::sqrt(tr+1);if(s==0)return {};q={(m[6]-m[9])/s,(m[8]-m[2])/s,(m[1]-m[4])/s,s/4};}
  else if(m[0]>=m[5]&&m[0]>=m[10]){s=2*std::sqrt(1+m[0]-m[5]-m[10]);if(s==0)return {};q={s/4,(m[4]+m[1])/s,(m[2]+m[8])/s,(m[6]-m[9])/s};}
  else if(m[5]>m[10]){s=2*std::sqrt(1+m[5]-m[10]-m[0]);if(s==0)return {};q={(m[4]+m[1])/s,s/4,(m[9]+m[6])/s,(m[8]-m[2])/s};}
  else{s=2*std::sqrt(1+m[10]-m[0]-m[5]);if(s==0)return {};q={(m[2]+m[8])/s,(m[9]+m[6])/s,s/4,(m[1]-m[4])/s};}
 }
 auto n=pose::normalize(q);if(!n||!collision::finite(scale))return {};
 return Transform{{a.m[3],a.m[7],a.m[11]},*n,scale};
}
// Source fromQuaternion stores transposed conventional rotation, then scales
// columns. Do not pass source quaternions to the generic pose matrix builder.
inline std::optional<Matrix> sourceMatrix(Transform t){
 t.rotation.x=-t.rotation.x;t.rotation.y=-t.rotation.y;t.rotation.z=-t.rotation.z;
 return pose::matrix(t);
}
struct MatrixResolver{
 Matrix inverseBind{};bool root{};
 std::optional<Transform> operator()(cache::Key const& k)const{
  if(k.encoding!=cache::Encoding::matrix)return {};
  auto raw=exporterMatrix(k.values);if(!raw)return {};
  auto corrected=root?pose::multiply(rootCorrection,*raw):*raw;
  return decompose(pose::multiply(inverseBind,corrected));
 }
};
inline std::optional<MatrixResolver> resolver(std::span<const double,16> rawBind,bool root){
 auto b=localBind(rawBind,root);if(!b)return {};
 auto i=inverseAffine(*b);if(!i)return {};
 return MatrixResolver{*i,root};
}
// Coord is root-corrected but has identity inverse bind in the Java loader.
inline constexpr MatrixResolver coordResolver{Matrix{},true};
}
