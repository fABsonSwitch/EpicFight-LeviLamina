#pragma once
#include "cache.hpp"
#include "pose.hpp"
#include <optional>
#include <span>
#include <vector>
namespace epic::source {
// Source JsonAssetLoader.getTransformSheet reads attributes in w,x,y,z
// exporter order and constructs (-x,-y,-z,w). Unlike the matrix branch,
// attributes are already joint-relative and receive no inverse bind correction.
inline std::optional<pose::Transform> attributes(cache::Key const& key){
 if(key.encoding!=cache::Encoding::trs)return {};
 auto const& v=key.values;
 pose::Transform out{{v[0],v[1],v[2]},{-v[4],-v[5],-v[6],v[3]},{v[7],v[8],v[9]}};
 if(!pose::interpolate(out,out,0))return {};
 return out;
}
struct Interval{std::size_t left,right;float alpha;};
// Port of TransformSheet.getInterpolationInfo from 20.15.2.
// Use original array order, including duplicate and out-of-order timestamps.
// Float arithmetic matches source time representation; NaN fraction becomes 1.
// This does not sort, clamp the timestamp itself or drop nonmonotonic tracks.
inline std::optional<Interval> interval(std::span<const pose::Key> keys,float t){
 if(keys.empty()||!std::isfinite(t))return {};
 auto time=[&](std::size_t i){return static_cast<float>(keys[i].time);};
 if(t<0)t+=time(keys.size()-1);
 std::size_t left=0,right=keys.size()-1;
 while(right-left>1){
  auto mid=left+(right-left)/2;
  if(time(mid)<=t&&time(mid+1)>t){left=mid;right=mid+1;break;}
  if(time(mid)>t)right=mid;
  else if(time(mid+1)<=t)left=mid;
  else return {}; // invalid source data, avoid a stalled search
 }
 float a=(t-time(left))/(time(right)-time(left));
 if(std::isnan(a))a=1;else a=std::clamp(a,0.f,1.f);
 return Interval{left,right,a};
}
inline std::optional<pose::Transform> sample(std::span<const pose::Key> keys,float t){
 auto i=interval(keys,t);if(!i)return {};
 return pose::interpolate(keys[i->left].value,keys[i->right].value,i->alpha);
}
// One-time track conversion. A matrix resolver is mandatory: it must implement
// the release's root correction, inverse local bind and decomposition for this
// exact joint. Reject unsupported tracks rather than substitute a fake pose.
template<class MatrixResolver> std::optional<std::vector<pose::Key>> decodeTrack(cache::Track const& track,MatrixResolver&& resolveMatrix){
 std::vector<pose::Key> result;result.reserve(track.keys.size());
 for(auto const& key:track.keys){
  auto t=static_cast<float>(key.seconds);
  if(!std::isfinite(t))return {};
  if(t<0)continue; // source loader skips negative timestamp entries
  auto value=key.encoding==cache::Encoding::trs?attributes(key):resolveMatrix(key);
  if(!value||!pose::interpolate(*value,*value,0))return {};
  result.push_back({t,*value});
 }
 if(result.empty())return {};
 return result;
}
}
