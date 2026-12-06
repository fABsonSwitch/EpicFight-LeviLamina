#include "source_matrix.hpp"
#include <cassert>
using namespace epic;
bool near(double a,double b){return std::abs(a-b)<1e-6;}
void equal(pose::Matrix const& a,pose::Matrix const& b){for(unsigned i=0;i<16;++i)assert(near(a.m[i],b.m[i]));}
int main(){
 pose::Matrix bind{{1,0,0,1,0,0,-1,2,0,1,0,3,0,0,0,1}};
 auto b=source::localBind(bind.m,true);assert(b);assert(near(b->m[7],3)&&near(b->m[11],-2));
 auto inv=source::inverseAffine(*b);assert(inv);equal(pose::multiply(*inv,*b),pose::Matrix{});
 auto res=source::resolver(bind.m,true);assert(res);
 cache::Key k;k.encoding=cache::Encoding::matrix;k.values=bind.m;
 auto t=(*res)(k);assert(t);equal(*source::sourceMatrix(*t),pose::Matrix{});
 const double s=std::sqrt(.5);
 pose::Transform trs{{4,5,6},{0,0,s,s},{1,1,1}};
 auto m=source::sourceMatrix(trs);assert(m);
 auto p=pose::transformPoint(*m,{1,0,0});assert(near(p.x,4)&&near(p.y,4)&&near(p.z,6));
 auto decoded=source::decompose(*m);assert(decoded);equal(*source::sourceMatrix(*decoded),*m);
 // Non-uniform scaling has source-specific row normalization. Verify column
 // lengths independently rather than asserting conventional TRS inversion.
 auto scaled=source::sourceMatrix({{},{0,0,s,s},{2,3,4}});
 auto v=source::decompose(*scaled);assert(v&&near(v->scale.x,2)&&near(v->scale.y,3)&&near(v->scale.z,4));
 pose::Matrix singular;singular.m[0]=0;assert(!source::inverseAffine(singular));
 pose::Matrix projective;projective.m[12]=.1;assert(!source::exporterMatrix(projective.m));
 k.values=pose::Matrix{}.m;auto coord=source::coordResolver(k);assert(coord);equal(*source::sourceMatrix(*coord),source::rootCorrection);
 // A synthetic track exercises both original encodings with a concrete resolver.
 cache::Track track;track.keys.push_back(k);track.keys[0].seconds=0;
 cache::Key attr;attr.encoding=cache::Encoding::trs;attr.seconds=1;attr.values={0,0,0,1,0,0,0,1,1,1};track.keys.push_back(attr);
 auto keys=source::decodeTrack(track,source::MatrixResolver{});assert(keys&&keys->size()==2);
}
