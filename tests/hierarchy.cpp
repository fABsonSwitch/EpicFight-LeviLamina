#include "hierarchy.hpp"
#include <cassert>
using namespace epic::hierarchy;
int main(){
 std::array<Bone,3> r{{{"arm",2},{"head",2},{"body",-1}}};
 std::array<Bone,3> t{{{"head",-2},{"body",-2},{"arm",-2}}};
 Parents p{};assert(resolve(r,t,p));assert(p[0]==1&&p[1]==-1&&p[2]==1);
 std::array<Bone,3> resolved{{{"head",1},{"body",-1},{"arm",1}}};
 std::array<Bone,3> profile{{{"body",-1},{"arm",0},{"head",0}}};
 assert(order(resolved,profile,p));assert(p[0]==1&&p[1]==2&&p[2]==0);
 auto before=p;
 t[0].parent=-1;assert(!resolve(r,t,p)&&p==before);t[0].parent=-2;
 r[2].parent=-2;assert(!resolve(r,t,p));r[2].parent=0;assert(!resolve(r,t,p));r[2].parent=-1;
 t[2].name="head";assert(!resolve(r,t,p));t[2].name="arm";
 assert(!resolve(std::span<const Bone>(r).first(2),t,p));
 profile[1].parent=-1;assert(!order(resolved,profile,p));
 resolved[0].parent=-2;profile[1].parent=0;assert(!order(resolved,profile,p));
}
