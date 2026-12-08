#pragma once
#include <array>
#include <chrono>
#include <optional>
#include <string_view>
namespace epic::mobcal {
// Bedrock identifiers; Java-only variants are not fabricated. Vanilla
// skeleton uses the shared humanoid data; variants are measured separately.
inline constexpr std::array<std::string_view,24> names{
 "zombie","husk","drowned","skeleton","stray","bogged","wither_skeleton",
 "enderman","creeper","spider","cave_spider","iron_golem","pillager",
 "vindicator","evocation_illager","ravager","vex","witch","piglin",
 "piglin_brute","zombie_pigman","hoglin","zoglin","wither"
};
inline constexpr std::size_t count=names.size()+1;
inline constexpr std::optional<std::size_t> index(std::string_view type){
 if(type.starts_with("minecraft:"))type.remove_prefix(10);
 if(type=="evoker")type="evocation_illager";
 if(type=="zombified_piglin")type="zombie_pigman";
 if(type=="ender_dragon")return names.size();
 for(std::size_t i=0;i<names.size();++i)if(type==names[i])return i;
 return {};
}
inline constexpr std::string_view name(std::size_t i){return i==names.size()?"ender_dragon":names[i];}
class Budget{
 using Time=std::chrono::steady_clock::time_point;
 struct Entry{unsigned samples{};Time last{};};
 std::array<Entry,count> state_{};
public:
 void reset(){state_={};}
 // Called under the native capture mutex. Bound log cost even in a horde.
 std::optional<unsigned> take(std::size_t i,Time now){
  if(i>=count)return {};
  auto& e=state_[i];
  if(e.samples>=3||(e.samples&&(now<e.last||now-e.last<std::chrono::seconds(1))))return {};
  e.last=now;return ++e.samples;
 }
};
}
