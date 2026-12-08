#include "render_snapshot.hpp"
#include <cassert>
using namespace epic;
int main(){
 render::Mailbox mail;render::Frame frame;preview::Identity id{7,0};
 auto now=render::Time{}+std::chrono::seconds(1);
 auto rot=*pose::matrix({{}, {0,0,std::sqrt(.5),std::sqrt(.5)}, {1,1,1}});
 std::array<pose::Matrix,1> skin{rot};
 assert(!mail.read(id,1,now,frame));
 assert(mail.publish(id,1,{0,.05f},skin,now));
 assert(mail.read(id,1,now+std::chrono::milliseconds(50),frame));
 assert(frame.count==1&&frame.clip.clip==0&&frame.skin[0].m==rot.m);
 assert(!mail.read({8,0},1,now,frame));assert(!mail.read({7,1},1,now,frame));
 assert(!mail.read(id,2,now,frame));assert(!mail.read(id,1,now-std::chrono::milliseconds(1),frame));
 assert(!mail.read(id,1,now+std::chrono::milliseconds(101),frame));
 std::array<retarget::BoneMapping,1> map{{{-1,0,rightArm,{}}}};
 std::array<pose::Matrix,1> stock{};retarget::Output output;
 Context c{};c.runtimeReady=c.living=c.worldReady=c.melee=c.battle=true;c.action=Action::attack;c.verifiedMask=rightArm;
 assert(render::retargetFrame(frame,map,stock,{},c,output));
 assert(std::abs(output.local[0].m[4]-1)<1e-7);
 c.sleeping=true;assert(!render::retargetFrame(frame,map,stock,{},c,output));
 c.sleeping=false;c.firearm=true;assert(!render::retargetFrame(frame,map,stock,{},c,output));
 c.firearm=false;c.menu=true;assert(!render::retargetFrame(frame,map,stock,{},c,output));
 mail.clear();assert(!mail.read(id,1,now,frame));
 assert(mail.publish(id,1,{0,0},skin,now));
 assert(!mail.publish(id,1,{3,0},skin,now));assert(!mail.read(id,1,now,frame));
}
