#include "retarget.hpp"
#include <cassert>
using namespace epic;
bool near(double a,double b){return std::abs(a-b)<1e-7;}
int main(){
 using pose::Matrix;
 auto quarter=*pose::matrix({{}, {0,0,std::sqrt(.5),std::sqrt(.5)}, {1,1,1}});
 Matrix shoulder;shoulder.m[3]=2;
 Matrix accessory;accessory.m[7]=4;
 std::array<Matrix,3> stock{Matrix{},shoulder,accessory};
 std::array<retarget::BoneMapping,3> map{{{-1,0,torso,{}},{0,1,rightArm,{}},{1,-1,0,{}}}};
 std::array<Matrix,2> sourceSkin{quarter,quarter};
 Ownership owned{Owner::epic,Owner::stock,Owner::epic,static_cast<std::uint16_t>(torso|rightArm)};
 retarget::Output out;
 assert(retarget::evaluate(map,stock,sourceSkin,{},owned,out));
 assert(near(out.local[0].m[4],1));
 assert(near(out.local[1].m[0],1)&&near(out.local[1].m[3],2));
 assert(out.local[2].m==accessory.m);
 assert(near(out.global[1].m[7],2));
 // Outside combat, stock local pose is unchanged.
 assert(retarget::evaluate(map,stock,sourceSkin,{},Ownership{},out));
 for(unsigned i=0;i<3;++i)assert(out.local[i].m==stock[i].m);
 // Unowned arm retains its stock local pose even while torso is owned.
 owned.bones=torso;stock[1]=quarter;stock[1].m[3]=2;
 assert(retarget::evaluate(map,stock,sourceSkin,{},owned,out));assert(out.local[1].m==stock[1].m);
 // Explicit reflected basis changes rotation direction.
 Matrix reflected;reflected.m[0]=-1;
 assert(retarget::evaluate(map,stock,sourceSkin,reflected,owned,out));assert(near(out.local[0].m[4],-1));
 auto saved=out.local[0].m;
 // Unsupported source shear or non-orthogonal basis leaves previous output intact.
 sourceSkin[0].m[1]=.4;assert(!retarget::evaluate(map,stock,sourceSkin,{},owned,out));assert(out.local[0].m==saved);
 sourceSkin[0]=quarter;reflected.m[3]=2;assert(!retarget::evaluate(map,stock,sourceSkin,reflected,owned,out));
 map[1].parent=2;assert(!retarget::evaluate(map,stock,sourceSkin,{},owned,out));
}
