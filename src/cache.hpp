#pragma once
#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <limits>
#include <span>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <unordered_set>
#include <vector>
namespace epic::cache {
enum class Encoding : std::uint8_t { matrix=0, trs=1 };
struct Key { double seconds{}; Encoding encoding{}; std::array<double,16> values{}; };
struct Track { std::string name,metadata; std::vector<Key> keys; bool strictlyIncreasing=true; };
struct Clip { std::string name,metadata; std::vector<Track> tracks; };
struct Library { std::vector<Clip> clips; std::size_t tracks{},keys{},matrixKeys{},trsKeys{},nonMonotonicTracks{}; };
inline constexpr std::size_t maxBytes=64u*1024u*1024u,maxClips=4096,maxTracks=100000,maxKeys=300000,maxText=1024u*1024u;
class Reader {
 std::span<const std::byte> bytes_;std::size_t offset_{};
public:
 explicit Reader(std::span<const std::byte> bytes):bytes_(bytes){}
 std::span<const std::byte> take(std::size_t n){
  if(n>bytes_.size()-offset_)throw std::runtime_error("truncated EFAC");
  auto result=bytes_.subspan(offset_,n);offset_+=n;return result;
 }
 std::uint8_t u8(){return std::to_integer<std::uint8_t>(take(1)[0]);}
 std::uint32_t u32(){auto a=take(4);std::uint32_t n=0;for(unsigned i=0;i<4;++i)n|=std::uint32_t(std::to_integer<unsigned char>(a[i]))<<(8*i);return n;}
 double number(){
  static_assert(sizeof(double)==8&&std::numeric_limits<double>::is_iec559);
  auto a=take(8);std::uint64_t n=0;for(unsigned i=0;i<8;++i)n|=std::uint64_t(std::to_integer<unsigned char>(a[i]))<<(8*i);
  auto v=std::bit_cast<double>(n);if(!std::isfinite(v))throw std::runtime_error("non-finite EFAC number");return v;
 }
 std::string string(){
  auto n=u32();if(n>maxText)throw std::runtime_error("EFAC text exceeds limit");
  auto a=take(n);return std::string(reinterpret_cast<char const*>(a.data()),a.size());
 }
 bool done()const{return offset_==bytes_.size();}
};
inline Library decode(std::span<const std::byte> bytes){
 if(bytes.size()>maxBytes)throw std::runtime_error("EFAC file exceeds limit");
 Reader r(bytes);
 constexpr std::array<unsigned char,8> header{'E','F','A','C',1,0,0,0};
 for(auto v:header)if(r.u8()!=v)throw std::runtime_error("unsupported EFAC signature/version");
 auto count=r.u32();if(count>maxClips)throw std::runtime_error("too many clips");
 Library out;out.clips.reserve(count);std::unordered_set<std::string> clipNames;clipNames.reserve(count);
 for(std::uint32_t i=0;i<count;++i){
  Clip clip;clip.name=r.string();if(clip.name.empty()||!clipNames.insert(clip.name).second)throw std::runtime_error("duplicate/empty clip");
  auto tracks=r.u32();if(tracks>maxTracks-out.tracks)throw std::runtime_error("too many tracks");
  out.tracks+=tracks;clip.tracks.reserve(tracks);std::unordered_set<std::string> trackNames;trackNames.reserve(tracks);
  for(std::uint32_t j=0;j<tracks;++j){
   Track track;track.name=r.string();if(track.name.empty()||!trackNames.insert(track.name).second)throw std::runtime_error("duplicate/empty track");
   auto keys=r.u32();if(!keys||keys>maxKeys-out.keys)throw std::runtime_error("invalid key count");
   out.keys+=keys;track.keys.reserve(keys);
   for(std::uint32_t k=0;k<keys;++k){
    Key key;auto kind=r.u8();if(kind>1)throw std::runtime_error("unknown key encoding");
    key.encoding=static_cast<Encoding>(kind);key.seconds=r.number();
    if(!track.keys.empty()&&key.seconds<=track.keys.back().seconds)track.strictlyIncreasing=false;
    const unsigned width=kind==0?16:10;
    for(unsigned v=0;v<width;++v)key.values[v]=r.number();
    if(kind==0)++out.matrixKeys;else ++out.trsKeys;
    track.keys.push_back(key);
   }
   if(!track.strictlyIncreasing)++out.nonMonotonicTracks;
   track.metadata=r.string();clip.tracks.push_back(std::move(track));
  }
  clip.metadata=r.string();out.clips.push_back(std::move(clip));
 }
 if(!r.done())throw std::runtime_error("trailing EFAC bytes");return out;
}
// Import once on setup, never in a rendering callback. File identity and
// permission-covered asset digest are checked by the packaging pipeline.
inline Library load(std::filesystem::path const& path){
 std::ifstream file(path,std::ios::binary|std::ios::ate);
 if(!file)throw std::runtime_error("cannot open EFAC");
 auto size=file.tellg();if(size<0||static_cast<std::uintmax_t>(size)>maxBytes)throw std::runtime_error("invalid EFAC size");
 std::vector<std::byte> bytes(static_cast<std::size_t>(size));
 file.seekg(0);if(!file.read(reinterpret_cast<char*>(bytes.data()),static_cast<std::streamsize>(bytes.size())))throw std::runtime_error("cannot read EFAC");
 return decode(bytes);
}
}

namespace epic::cache {
// Owns an immutable decoded library. Indices are built once at import;
// lookups are allocation-free and never depend on source ordering.
class IndexedLibrary {
 Library library_;
 struct NameIndex { std::string_view name; std::size_t index; };
 std::vector<NameIndex> clips_;
 std::vector<std::vector<NameIndex>> tracks_;
 static void order(std::vector<NameIndex>& a){
  std::sort(a.begin(),a.end(),[](auto const& x,auto const& y){return x.name<y.name;});
  for(std::size_t i=1;i<a.size();++i)if(a[i-1].name==a[i].name)throw std::runtime_error("duplicate animation index");
 }
 static NameIndex const* find(std::vector<NameIndex> const& a,std::string_view name){
  auto i=std::lower_bound(a.begin(),a.end(),name,[](auto const& x,auto y){return x.name<y;});
  return i!=a.end()&&i->name==name?&*i:nullptr;
 }
public:
 explicit IndexedLibrary(Library data):library_(std::move(data)){
  clips_.reserve(library_.clips.size());tracks_.resize(library_.clips.size());
  for(std::size_t i=0;i<library_.clips.size();++i){
   auto const& c=library_.clips[i];clips_.push_back({c.name,i});
   auto& ix=tracks_[i];ix.reserve(c.tracks.size());
   for(std::size_t j=0;j<c.tracks.size();++j)ix.push_back({c.tracks[j].name,j});
   order(ix);
  }
  order(clips_);
 }
 // Views point into owned storage; copying/moving is intentionally disallowed.
 IndexedLibrary(IndexedLibrary const&)=delete;
 IndexedLibrary& operator=(IndexedLibrary const&)=delete;
 IndexedLibrary(IndexedLibrary&&)=delete;
 IndexedLibrary& operator=(IndexedLibrary&&)=delete;
 Library const& inventory()const noexcept{return library_;}
 Clip const* clip(std::string_view name)const{
  auto i=find(clips_,name);return i?&library_.clips[i->index]:nullptr;
 }
 Track const* track(std::string_view clipName,std::string_view trackName)const{
  auto i=find(clips_,clipName);if(!i)return nullptr;
  auto j=find(tracks_[i->index],trackName);return j?&library_.clips[i->index].tracks[j->index]:nullptr;
 }
};
inline bool referenceInventory(Library const& l){
 return l.clips.size()==376&&l.tracks==7408&&l.keys==35181&&l.matrixKeys==34213&&l.trsKeys==968&&l.nonMonotonicTracks==7;
}
}
