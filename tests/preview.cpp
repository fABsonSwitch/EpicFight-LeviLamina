#include "preview.hpp"
#include <cassert>
using namespace epic::preview;
int main(){
 assert(sword("minecraft:iron_sword"));assert(!sword("tacz:sword_gun"));
 assert(!sword("minecraft:bow"));assert(!sword(""));
 Clock c;Identity id{42,0};assert(!c.tick(id,true));assert(c.swing(id,true));
 auto a=c.tick(id,true);assert(a&&a->clip==0&&a->seconds==0);
 auto b=c.tick(id,true);assert(b&&b->seconds==.05f);
 assert(c.swing(id,true));assert(c.tick(id,true)->clip==1);
 assert(c.swing(id,true));assert(c.tick(id,true)->clip==2);
 assert(c.swing(id,true));assert(c.tick(id,true)->clip==0);
 assert(!c.tick(id,false));assert(!c.tick(id,true));
 assert(c.swing(id,true));assert(!c.tick({42,1},true));
 assert(c.swing(id,true));assert(!c.tick({43,0},true));
 assert(c.swing(id,true));for(unsigned i=0;i<=12;++i)assert(c.tick(id,true));
 assert(!c.tick(id,true));assert(!c.swing({},true));assert(!c.swing(id,false));
}
