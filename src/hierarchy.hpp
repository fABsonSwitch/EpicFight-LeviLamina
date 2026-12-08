#pragma once
#include <array>
#include <cstddef>
#include <span>
#include <string_view>
namespace epic::hierarchy {
constexpr std::size_t maxBones=128;
struct Bone {std::string_view name;int parent;};
using Parents=std::array<int,maxBones>;
// Resolve registry parent indices by exact unique bone names, not vector order.
// The controller's -2 is unresolved, never interpreted as a root.
// Every registry node must be accounted for; cross-hierarchy bindings are
// rejected by the caller. No partial output on failure.
inline bool resolve(std::span<const Bone> registry,std::span<const Bone> target,Parents& out){
 const auto n=target.size();
 if(!n||n>maxBones||registry.size()!=n)return false;
 Parents mapping{},candidate{};
 for(std::size_t i=0;i<n;++i){
  if(registry[i].name.empty()||target[i].name.empty())return false;
  if(registry[i].parent< -1||registry[i].parent>=static_cast<int>(n)||registry[i].parent==static_cast<int>(i))return false;
  int match=-1;
  for(std::size_t j=0;j<n;++j)if(registry[i].name==target[j].name){
   if(match>=0)return false;
   match=static_cast<int>(j);
  }
  if(match<0)return false;
  for(std::size_t j=0;j<i;++j)if(mapping[j]==match)return false;
  mapping[i]=match;
 }
 for(std::size_t i=0;i<n;++i){
  int p=registry[i].parent;
  auto dest=static_cast<std::size_t>(mapping[i]);
  int mapped=p<0?-1:mapping[static_cast<std::size_t>(p)];
  if(target[dest].parent!=-2&&target[dest].parent!=mapped)return false;
  candidate[dest]=mapped;
 }
 for(std::size_t i=0;i<n;++i){
  int p=static_cast<int>(i);
  for(std::size_t steps=0;p>=0;++steps){
   if(steps>=n)return false;
   p=candidate[static_cast<std::size_t>(p)];
  }
 }
 out=candidate;return true;
}
// Profiles have parent-before-child order. Match any registry/target order
// without weakening the exact topology check. Output profile -> target index.
inline bool order(std::span<const Bone> target,std::span<const Bone> profile,Parents& out){
 const auto n=profile.size();
 if(!n||n>maxBones||target.size()!=n)return false;
 Parents candidate{};
 for(std::size_t i=0;i<n;++i){
  if(profile[i].name.empty()||profile[i].parent< -1||profile[i].parent>=static_cast<int>(i))return false;
  int found=-1;
  for(std::size_t j=0;j<n;++j)if(target[j].name==profile[i].name){
   if(found>=0)return false;
   found=static_cast<int>(j);
  }
  if(found<0)return false;
  for(std::size_t j=0;j<i;++j)if(candidate[j]==found)return false;
  const int p=profile[i].parent;
  if(target[static_cast<std::size_t>(found)].parent!=(p<0?-1:candidate[static_cast<std::size_t>(p)]))return false;
  candidate[i]=found;
 }
 out=candidate;return true;
}
}
