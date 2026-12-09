#pragma once
#include "preview.hpp"
#include "retarget.hpp"
#include <chrono>
#include <mutex>
namespace epic::render {
using Time=std::chrono::steady_clock::time_point;
struct Frame {
 preview::Identity id{};
 unsigned generation{};
 preview::Frame clip{};
 Time published{};
 std::optional<Time> started;
 std::size_t count{};
 std::array<pose::Matrix,rig::maxJoints> skin{};
};
// One local player's diagnostic pose. Fixed storage; no renderer-owned
// pointers, allocation, or blocking wait in the consumer. A contended
// read falls back to vanilla for that frame. Actor/world identity and
// lifecycle generation must be checked against the actual render context.
inline std::optional<double> duration(preview::Frame const& f){
 if(f.duration!=0){if(f.clip>=cache::maxClips||!std::isfinite(f.duration)||f.duration<=0||f.duration>60)return {};return f.duration;}
 if(f.clip>=reference::sword.size())return {};
 return reference::sword[f.clip].duration;
}
class Mailbox{
 mutable std::mutex mutex_;
 Frame frame_;
 bool valid_{};
public:
 void clear(){std::lock_guard lock(mutex_);valid_=false;}
 bool publish(preview::Identity id,unsigned generation,preview::Frame clip,
              std::span<const pose::Matrix> skin,Time now){
  std::lock_guard lock(mutex_);
  bool continuation=valid_&&frame_.id==id&&frame_.generation==generation&&frame_.clip.clip==clip.clip&&clip.seconds>=frame_.clip.seconds&&now>=frame_.published;
  auto started=continuation?frame_.started:std::optional<Time>{now-std::chrono::duration_cast<Time::duration>(std::chrono::duration<double>(std::isfinite(clip.seconds)?std::clamp(static_cast<double>(clip.seconds),0.,60.):0.))};
  valid_=false;
  auto length=duration(clip);
  if(!id.actor||!generation||!length||
     !std::isfinite(clip.seconds)||clip.seconds<0||
     clip.seconds>*length+1e-6||
     skin.empty()||skin.size()>rig::maxJoints)return false;
  for(auto const& m:skin)if(!source::affine(m))return false;
  frame_.id=id;frame_.generation=generation;frame_.clip=clip;frame_.published=now;frame_.started=started;frame_.count=skin.size();
  std::copy(skin.begin(),skin.end(),frame_.skin.begin());valid_=true;return true;
 }
 bool read(preview::Identity id,unsigned generation,Time now,Frame& out)const{
  std::unique_lock lock(mutex_,std::try_to_lock);
  if(!lock.owns_lock()||!valid_||frame_.id!=id||frame_.generation!=generation||
     now<frame_.published||now-frame_.published>std::chrono::milliseconds(100))return false;
  out.id=frame_.id;out.generation=frame_.generation;out.clip=frame_.clip;out.published=frame_.published;out.started=frame_.started;out.count=frame_.count;
  std::copy_n(frame_.skin.begin(),frame_.count,out.skin.begin());return true;
 }
};
// Visual-only sub-tick time. Never advance more than one game tick beyond
// the latest authoritative preview sample. Stale frames fall back to stock.
// Collision uses its separate tick-time sweep, not this visual clock.
inline std::optional<float> renderTime(Frame const& f,Time now){
 auto length=duration(f.clip);
 if(!length||!std::isfinite(f.clip.seconds)||f.clip.seconds<0||
    f.clip.seconds>*length+1e-6||
    now<f.published||now-f.published>std::chrono::milliseconds(100))return {};
 // Anchor to the accepted swing, not each tick publication. The first
 // tick repeats sample zero; resetting interpolation there causes a visible
 // rewind. Nondecreasing tick times bound the visual clock to one tick ahead.
 auto base=static_cast<double>(f.clip.seconds);
 double elapsed=f.started?std::chrono::duration<double>(now-*f.started).count():
                         base+std::chrono::duration<double>(now-f.published).count();
 return static_cast<float>(std::min(*length,std::clamp(elapsed,base,base+.05)));
}
// Smooth visual transitions only; leave original attack/contact times
// and authoritative collider samples unchanged. The first frame is stock,
// then the source pose is blended in and back out with zero endpoint slope.
inline double blendWeight(double seconds,double duration){
 if(!std::isfinite(seconds)||!std::isfinite(duration)||duration<=0)return 0;
 auto in=std::min(.075,duration*.25),out=std::min(.12,duration*.25);
 auto t=std::clamp(std::min(seconds/in,(duration-seconds)/out),0.,1.);
 return t*t*(3-2*t);
}
inline bool sampleFrame(Frame const& f,Time now,rig::Rig const& r,rig::BoundClip const& clip,rig::Sample& scratch){
 auto t=renderTime(f,now);
 if(!t||!f.count||f.count!=r.joints.size())return false;
 return rig::evaluate(r,clip,*t,scratch);
}
// Render adapter entry point: actual owner/rig calibration remains the
// responsibility of the concrete SDK hook. Never infer identity from
// a reused model pointer or write to animation components outside rendering.
inline bool retargetFrame(Frame const& frame,std::span<const retarget::BoneMapping> mapping,
                          std::span<const pose::Matrix> stock,pose::Matrix const& basis,
                          Context context,retarget::Output& output){
 auto ownership=resolve(context);
 if(ownership.pose!=Owner::epic||!frame.count||frame.count>rig::maxJoints)return false;
 return retarget::evaluate(mapping,stock,{frame.skin.data(),frame.count},basis,ownership,output);
}
}
