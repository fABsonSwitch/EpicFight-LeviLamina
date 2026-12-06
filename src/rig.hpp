#pragma once
#include "source_matrix.hpp"
#include <algorithm>
#include <array>
#include <string>
#include <vector>
namespace epic::rig {
constexpr std::size_t maxJoints=128;
struct Joint{
 std::string name;unsigned sourceId{};int parent{-1};
 pose::Matrix bind,inverseGlobalBind;
 source::MatrixResolver resolver;
};
struct Rig{std::string name;std::vector<Joint> joints;};
inline std::vector<Rig> decode(std::span<const std::byte> bytes){
 if(bytes.size()>8*1024*1024)throw std::runtime_error("rig file too large");
 cache::Reader r(bytes);
 for(unsigned char c:std::array<unsigned char,8>{'E','F','R','G',1,0,0,0})if(r.u8()!=c)throw std::runtime_error("invalid EFRG header");
 auto n=r.u32();if(n>128)throw std::runtime_error("too many armatures");
 std::vector<Rig> rigs;rigs.reserve(n);
 for(unsigned i=0;i<n;++i){
  Rig rig;rig.name=r.string();if(rig.name.empty())throw std::runtime_error("empty rig name");
  for(auto const& existing:rigs)if(existing.name==rig.name)throw std::runtime_error("duplicate rig");
  auto count=r.u32();if(!count||count>maxJoints)throw std::runtime_error("invalid joint count");
  rig.joints.reserve(count);std::array<bool,maxJoints> ids{};std::array<pose::Matrix,maxJoints> global{};
  for(unsigned j=0;j<count;++j){
   Joint joint;joint.name=r.string();joint.sourceId=r.u32();auto parent=std::bit_cast<std::int32_t>(r.u32());
   if(joint.name.empty()||joint.sourceId>=count||ids[joint.sourceId]||(j==0?parent!=-1:parent<0||static_cast<unsigned>(parent)>=j))throw std::runtime_error("invalid joint identity/parent");
   for(auto const& existing:rig.joints)if(existing.name==joint.name)throw std::runtime_error("duplicate joint");
   ids[joint.sourceId]=true;joint.parent=parent;
   std::array<double,16> raw{};for(auto& x:raw)x=r.number();
   auto b=source::localBind(raw,j==0);auto rs=source::resolver(raw,j==0);
   if(!b||!rs)throw std::runtime_error("invalid bind transform");
   joint.bind=*b;joint.resolver=*rs;
   global[j]=parent<0?*b:pose::multiply(global[static_cast<unsigned>(parent)],*b);
   auto inv=source::inverseAffine(global[j]);if(!inv)throw std::runtime_error("invalid global bind");
   joint.inverseGlobalBind=*inv;rig.joints.push_back(std::move(joint));
  }
  rigs.push_back(std::move(rig));
 }
 if(!r.done())throw std::runtime_error("trailing rig data");
 return rigs;
}
inline std::vector<Rig> load(std::filesystem::path const& path){
 std::ifstream file(path,std::ios::binary|std::ios::ate);if(!file)throw std::runtime_error("cannot open EFRG");
 auto length=file.tellg();if(length<0||static_cast<std::uintmax_t>(length)>8*1024*1024)throw std::runtime_error("invalid EFRG size");
 std::vector<std::byte> bytes(static_cast<std::size_t>(length));file.seekg(0);
 if(!file.read(reinterpret_cast<char*>(bytes.data()),static_cast<std::streamsize>(bytes.size())))throw std::runtime_error("cannot read EFRG");
 return decode(bytes);
}
struct BoundClip{
 std::vector<std::vector<pose::Key>> tracks;std::vector<pose::Key> coord;
};
// Resolve against the selected source rig once. Never substitute a wrong
// joint or armature. Absent tracks use the source's empty JointTransform.
inline std::optional<BoundClip> bind(Rig const& rig,cache::Clip const& clip){
 BoundClip out;out.tracks.resize(rig.joints.size());
 for(auto const& track:clip.tracks){
  if(track.name=="Coord"){
   auto t=source::decodeTrack(track,source::coordResolver);if(!t||!out.coord.empty())return {};out.coord=std::move(*t);continue;
  }
  auto j=std::find_if(rig.joints.begin(),rig.joints.end(),[&](auto const& v){return v.name==track.name;});
  if(j==rig.joints.end())return {};
  auto i=static_cast<std::size_t>(j-rig.joints.begin());
  auto t=source::decodeTrack(track,j->resolver);if(!t||!out.tracks[i].empty())return {};out.tracks[i]=std::move(*t);
 }
 return out;
}
// Basic source pose: parent * local bind * animation transform. Output
// model-space joint matrices in hierarchy order and skin matrices by source ID.
// Caller owns fixed scratch buffers; no allocation or name lookup per sample.
// Java runtime layer overrides, IK and root movement are not implemented here.
struct Sample{std::array<pose::Matrix,maxJoints> model,skin;};
inline bool evaluate(Rig const& rig,BoundClip const& clip,float seconds,Sample& out){
 auto n=rig.joints.size();if(!n||n>maxJoints||clip.tracks.size()!=n||!std::isfinite(seconds))return false;
 for(std::size_t i=0;i<n;++i){
  auto const& j=rig.joints[i];if(j.sourceId>=n||(i==0?j.parent!=-1:j.parent<0||static_cast<std::size_t>(j.parent)>=i))return false;
  pose::Matrix local=j.bind;
  if(!clip.tracks[i].empty()){
   auto t=source::sample(clip.tracks[i],seconds);if(!t)return false;
   auto m=source::sourceMatrix(*t);if(!m)return false;local=pose::multiply(local,*m);
  }
  out.model[i]=j.parent<0?local:pose::multiply(out.model[static_cast<std::size_t>(j.parent)],local);
  out.skin[j.sourceId]=pose::multiply(out.model[i],j.inverseGlobalBind);
  if(!source::affine(out.model[i])||!source::affine(out.skin[j.sourceId]))return false;
 }
 return true;
}
}
