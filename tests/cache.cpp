#include "cache.hpp"
#include <cassert>
#include <iostream>
using namespace epic::cache;
int main(int argc,char** argv){
 if(argc==2||argc==3){
  auto lib=load(argv[1]);
  if(argc==3){
   assert(std::string(argv[2])=="original");
   assert(referenceInventory(lib));
  }else{
   assert(lib.clips.size()==1&&lib.tracks==1&&lib.keys==3);
   assert(lib.matrixKeys==2&&lib.trsKeys==1&&lib.nonMonotonicTracks==1);
   auto const& c=lib.clips.at(0);auto const& t=c.tracks.at(0);
   assert(c.name=="sword"&&t.name=="Hand_R"&&t.keys[1].seconds==.25);
   assert(!t.strictlyIncreasing&&t.keys[1].encoding==Encoding::trs);
   assert(t.keys[1].values[1]==1&&t.keys[1].values[6]==1&&t.keys[1].values[9]==1);
   assert(t.metadata=="{\"extra\":true}"&&c.metadata=="{\"meta\":\"source\"}");
  }
  std::cout<<lib.clips.size()<<" clips, "<<lib.tracks<<" tracks, "<<lib.keys<<" keys, "<<lib.nonMonotonicTracks<<" non-monotonic tracks\n";
  IndexedLibrary index(std::move(lib));
  if(argc==3){
   assert(index.clip("biped/combat/sword_auto1"));
   assert(index.clip("biped/combat/sword_auto2"));
   assert(index.clip("biped/combat/sword_auto3"));
  }else{
   assert(index.clip("sword"));assert(index.track("sword","Hand_R"));
   assert(!index.clip("missing"));assert(!index.track("sword","missing"));
   assert(!referenceInventory(index.inventory()));
  }
  return 0;
 }
 auto rejected=[](std::span<const std::byte> b){try{decode(b);return false;}catch(std::runtime_error const&){return true;}};
 std::array<std::byte,12> empty{};
 empty[0]=std::byte{'E'};empty[1]=std::byte{'F'};empty[2]=std::byte{'A'};empty[3]=std::byte{'C'};empty[4]=std::byte{1};
 assert(decode(empty).clips.empty());assert(rejected(std::span(empty).first(11)));
 empty[4]=std::byte{2};assert(rejected(empty));empty[4]=std::byte{1};
 empty[9]=std::byte{255};assert(rejected(empty));empty[9]=std::byte{};
 empty[8]=std::byte{1};assert(rejected(empty));
}
