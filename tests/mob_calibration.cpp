#include "mob_calibration.hpp"
#include <cassert>
using namespace epic::mobcal;
int main(){
 assert(index("minecraft:zombie")==index("zombie"));
 assert(!index("addon:zombie"));assert(!index("minecraft:player"));
 assert(index("minecraft:ender_dragon")==names.size());
 assert(index("minecraft:evoker")==index("minecraft:evocation_illager"));
 assert(index("minecraft:zombified_piglin")==index("minecraft:zombie_pigman"));
 Budget b;auto t=std::chrono::steady_clock::time_point{};auto i=*index("zombie"),j=*index("husk");
 assert(b.take(i,t)==1);assert(!b.take(i,t));assert(b.take(j,t)==1);
 assert(b.take(i,t+std::chrono::seconds(1))==2);
 assert(b.take(i,t+std::chrono::seconds(2))==3);
 assert(!b.take(i,t+std::chrono::seconds(100)));b.reset();assert(b.take(i,t)==1);
}
