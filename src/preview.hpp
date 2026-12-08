#pragma once
#include "sword_reference.hpp"
#include <cstdint>
#include <optional>
#include <string_view>
namespace epic::preview {
// Only known vanilla swords are admitted. Unknown/custom items are not
// treated as swords merely because their identifier contains "sword".
constexpr bool sword(std::string_view item){
 return item=="minecraft:wooden_sword"||item=="minecraft:stone_sword"||
 item=="minecraft:iron_sword"||item=="minecraft:golden_sword"||
 item=="minecraft:diamond_sword"||item=="minecraft:netherite_sword"||
 item=="minecraft:copper_sword";
}
struct Identity{std::uint64_t actor{};int dimension{};friend bool operator==(Identity const&,Identity const&)=default;};
struct Frame{unsigned clip{};float seconds{};};
// Diagnostic clock, not a port of Java's input buffer or attack speed.
// Cycle clips on accepted vanilla sword swings; sample at 20 Hz.
// No attack suppression, damage, rendering, motion, or network side effects.
class Clock{
 Identity id_{};unsigned clip_{},ticks_{};bool playing_{};
public:
 bool active()const noexcept{return playing_;}
 void clear(){id_={};clip_=ticks_=0;playing_=false;}
 bool swing(Identity id,bool eligible){
  if(!eligible||!id.actor){clear();return false;}
  if(id!=id_)clear();
  if(playing_)clip_=(clip_+1)%static_cast<unsigned>(reference::sword.size());
  else clip_=0;
  id_=id;ticks_=0;playing_=true;return true;
 }
 std::optional<Frame> tick(Identity id,bool eligible){
  if(!eligible||!id.actor||id!=id_){clear();return {};}
  if(!playing_)return {};
  // Fixed diagnostic tick time, no wall-clock dependence.
  double seconds=static_cast<double>(ticks_)/20.;
  if(seconds>reference::sword[clip_].duration){clear();return {};}
  ++ticks_;
  return Frame{clip_,static_cast<float>(seconds)};
 }
};
}
