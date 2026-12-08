#include "weapons.hpp"
#include <cassert>
using namespace epic::weapons;
int main(){
 static_assert(combos.size()==27&&motions.size()==108&&skills.size()==15);
 static_assert(classify("minecraft:diamond_sword")==Family::SWORD);
 static_assert(classify("minecraft:copper_axe")==Family::AXE);
 static_assert(classify("epicfight:diamond_dagger")==Family::DAGGER);
 static_assert(classify("tacz:diamond_sword")==Family::unknown);
 static_assert(classify("epicfight:uchigatana_sheath")==Family::unknown);
 static_assert(classify("minecraft:air")==Family::FIST);
 static_assert(style(Family::SPEAR,Family::SHIELD)==Style::ONE_HAND);
 static_assert(style(Family::SWORD,Family::SWORD)==Style::TWO_HAND);
 static_assert(combo(Family::DAGGER,Style::TWO_HAND)->count==4);
 static_assert(combo(Family::SWORD,Style::ONE_HAND)->count==3);
 static_assert(combo(Family::SPEAR,Style::MOUNT)->mount=="biped/combat/spear_mount_attack");
 static_assert(motion(Family::BOW,Style::ONE_HAND,"AIM")->count==4);
 static_assert(motion(Family::LONGSWORD,Style::TWO_HAND,"IDLE")->variants[0]=="biped/living/hold_longsword");
 for(auto const& c:combos){assert(c.count<=4);if(c.style==Style::MOUNT){assert(!c.mount.empty()&&!c.count);}else{assert(c.count&&!c.dash.empty()&&!c.air.empty());}}
 auto a=audit([](auto p){return !expectedMissing(p);});assert(a.missing==2&&a.knownMissing==2);
 auto b=audit([](auto){return false;});assert(b.missing==b.references&&b.knownMissing==2);
}
