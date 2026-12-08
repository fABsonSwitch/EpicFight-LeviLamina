#pragma once
#include "session.hpp"
#include "sword_sweep.hpp"
namespace epic::host {
// One instance per authenticated host-side player session. No transport or
// engine pointers retained. Call on the authoritative world thread only.
class SwordCombat {
 HostSession session_;
 std::uint64_t action_{};
 collision::StrikeLedger ledger_;
 rig::Sample poseScratch_;
 sweep::Samples samples_;
 bool processing_{};
public:
 explicit SwordCombat(std::uint64_t epoch):session_(epoch){}
 void advance(combat::Tick now,Eligibility e){if(!processing_)session_.advance(now,e);}
 bool accept(Input input,combat::Tick now,Eligibility e){return !processing_&&session_.accept(input,now,e);}
 bool battle()const{return session_.battle();}
 unsigned stamina()const{return session_.stamina();}
 // Exact union of sampled oriented boxes. Engine query should filter
 // dimension, entity type, attackability, team and line-of-sight policy.
 static std::optional<collision::Box> bounds(std::span<const collision::OBB> boxes){
  if(boxes.empty()||boxes.size()>128)return {};
  collision::Vec lo{},hi{};bool first=true;
  for(auto const& b:boxes){
   if(!collision::valid(b))return {};
   auto a=b.axis;
   collision::Vec e{
    std::abs(a[0].x)*b.half.x+std::abs(a[1].x)*b.half.y+std::abs(a[2].x)*b.half.z,
    std::abs(a[0].y)*b.half.x+std::abs(a[1].y)*b.half.y+std::abs(a[2].y)*b.half.z,
    std::abs(a[0].z)*b.half.x+std::abs(a[1].z)*b.half.y+std::abs(a[2].z)*b.half.z};
   auto l=b.center-e,r=b.center+e;
   if(!collision::finite(l)||!collision::finite(r))return {};
   if(first){lo=l;hi=r;first=false;}
   else{lo={std::min(lo.x,l.x),std::min(lo.y,l.y),std::min(lo.z,l.z)};
        hi={std::max(hi.x,r.x),std::max(hi.y,r.y),std::max(hi.z,r.z)};}
  }
  auto half=(hi-lo)*.5,center=lo+half;
  if(!collision::finite(center)||!collision::validHalf(half))return {};
  return collision::Box{center,half};
 }
 // Query returns count of filled entries or nullopt on overflow/failure.
 // Damage callback must resolve ID anew and validate attacker/target at
 // invocation. Its true return means damage accepted, not merely attempted.
 // The caller provides trusted host values; never deserialize these from
 // player packets. Contact intervals are consumed even on adapter failure.
 template<class WorldAt,class Query,class Damage>
 bool tickDamage(combat::Tick now,Eligibility eligibility,std::uint64_t attacker,
                 rig::Rig const& rig,std::span<const rig::BoundClip> clips,std::size_t tool,
                 unsigned maxStrikes,WorldAt&& worldAt,Query&& query,Damage&& damage){
  if(processing_)return false;
  auto w=session_.sweepContact(now,eligibility);if(!w)return false;
  if(w->action!=action_){action_=w->action;ledger_.reset();}
  if(!attacker||w->clip>=clips.size()||w->clip>=reference::sword.size()||
     !maxStrikes||maxStrikes>collision::StrikeLedger::capacity)return false;
  if(ledger_.hits>=maxStrikes||ledger_.count>=collision::StrikeLedger::capacity)return true;
  struct Guard{bool& b;explicit Guard(bool& v):b(v){b=true;}~Guard(){b=false;}} guard(processing_);
  if(!sweep::collect(rig,clips[w->clip],tool,reference::sword[w->clip],w->from,w->to,1,0,worldAt,poseScratch_,samples_))return false;
  if(!samples_.count)return true;
  auto box=bounds(samples_.view());if(!box)return false;
  std::array<collision::Target,256> targets{};
  auto count=query(*box,std::span<collision::Target>(targets));
  if(!count||*count>targets.size())return false;
  auto end=targets.begin()+*count;
  auto filtered=std::remove_if(targets.begin(),end,[&](auto const& t){
   return !t.id||t.id==attacker||!collision::finite(t.bounds.center)||!collision::validHalf(t.bounds.half);
  });
  collision::strike(samples_.view(),{targets.data(),static_cast<std::size_t>(filtered-targets.begin())},
                    maxStrikes,ledger_,damage);
  return true;
 }
};
}
