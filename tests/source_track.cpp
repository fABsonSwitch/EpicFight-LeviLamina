#include "source_track.hpp"
#include <cassert>
using namespace epic;
int main(){
 cache::Key k;k.encoding=cache::Encoding::trs;k.values={1,2,3,.5,.5,.5,.5,1,2,3};
 auto tr=source::attributes(k);assert(tr&&tr->rotation.x==-.5&&tr->rotation.w==.5&&tr->scale.y==2);
 k.values[3]=1;k.values[4]=k.values[5]=k.values[6]=0;
 cache::Track track;track.keys={k,k,k,k};track.keys[0].seconds=-1;track.keys[1].seconds=0;track.keys[2].seconds=1;track.keys[3].seconds=.5;
 track.keys[2].values[0]=11;track.keys[3].values[0]=6;
 auto noMatrix=[](cache::Key const&)->std::optional<pose::Transform>{return {};};
 auto decoded=source::decodeTrack(track,noMatrix);assert(decoded&&decoded->size()==3);
 assert((*decoded)[1].time==1&&(*decoded)[2].time==.5);
 auto i=source::interval(*decoded,.25f);assert(i&&i->left==0&&i->right==1&&i->alpha==.25f);
 auto p=source::sample(*decoded,.25f);assert(p&&p->translation.x==3.5);
 auto negative=source::sample(*decoded,-.25f);assert(negative&&negative->translation.x==3.5);
 std::array<pose::Key,2> duplicate{{{0,{}},{0,{{3,0,0},{},{1,1,1}}}}};
 auto d=source::sample(duplicate,0);assert(d&&d->translation.x==3);
 assert(!source::sample({},0));
 track.keys[2].encoding=cache::Encoding::matrix;assert(!source::decodeTrack(track,noMatrix));
 unsigned calls=0;auto yesMatrix=[&](cache::Key const&)->std::optional<pose::Transform>{++calls;return pose::Transform{};};
 assert(source::decodeTrack(track,yesMatrix)&&calls==1);
}
