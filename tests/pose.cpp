#include "pose.hpp"
#include <cassert>
#include <limits>
using namespace epic::pose;
bool near(double a,double b){return std::abs(a-b)<1e-8;}
int main(){
 const double s=std::sqrt(.5);
 Transform a{},b{{2,4,6},{0,0,1,0},{3,3,3}};
 auto middle=interpolate(a,b,.5);assert(middle);assert(near(middle->translation.x,1));assert(near(middle->rotation.z,s));assert(near(middle->scale.x,2));
 auto shortSign=interpolate(a,Transform{{},{0,0,0,-1},{1,1,1}},.5);assert(shortSign&&near(shortSign->rotation.w,1));
 assert(!interpolate(a,Transform{{},{0,0,0,0},{1,1,1}},0));
 std::array<Key,2> keys{{{0,a},{1,b}}};
 assert(validate(keys));assert(near(sampleValidated(keys,.25)->translation.x,.5));
 assert(near(sampleValidated(keys,-.25)->translation.x,1.5));assert(near(sampleValidated(keys,4)->translation.x,2));
 assert(!sampleValidated(keys,std::numeric_limits<double>::quiet_NaN()));
 keys[1].time=0;assert(!validate(keys));
 const auto rot=matrix(Transform{{1,0,0},{0,0,s,s},{1,1,1}});
 const auto offset=matrix(Transform{{2,0,0},{},{1,1,1}});assert(rot&&offset);
 std::array<int,2> parents{-1,0};std::array<Matrix,2> locals{*rot,*offset},globals;
 assert(compose(parents,locals,globals));auto point=transformPoint(globals[1],{});assert(near(point.x,1)&&near(point.y,2));
 auto socket=rigidSocket(globals[1]);assert(socket);assert(near(socket->position.y,2));
 assert(epic::collision::intersects(epic::collision::swordBox(*socket),{{1,2,-.9},{.1,.1,.1}}));
 assert(!rigidSocket(*matrix(Transform{{},{},{2,1,1}})));
 parents[1]=1;assert(!compose(parents,locals,globals));parents[1]=0;assert(!compose(parents,locals,locals));
}
