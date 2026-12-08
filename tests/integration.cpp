#include "ownership.hpp"
#include "session.hpp"
#include <cassert>
int main(){
 using namespace epic;
 Context c{true,true,true,false,false,true,true,false,Action::attack,rightArm|torso};
 assert(resolve(c).bones==(rightArm|torso)); assert(resolve(c).pose==Owner::epic);
 c.action=Action::none; assert(resolve(c).pose==Owner::stock); assert(resolve(c).bones==0);
 c.action=Action::attack;c.sleeping=true; assert(resolve(c).camera==Owner::sleep);
 c.sleeping=false;c.firearm=true;assert(resolve(c).input==Owner::firearm);assert(resolve(c).bones==0);
 c.firearm=false;c.menu=true;assert(resolve(c).pose==Owner::stock);
 c.menu=false;c.verifiedMask=0x8000;assert(resolve(c).pose==Owner::stock);
 c.verifiedMask=rightArm;c.runtimeReady=false;assert(resolve(c).pose==Owner::stock);
 Eligibility e{true,true,false,true,false};
 HostSession a(11),b(12);a.advance(0,e);b.advance(0,e);
 assert(a.accept({1,11,1,Command::enter},0,e));
 assert(!b.accept({1,11,1,Command::enter},0,e));
 assert(b.accept({1,12,1,Command::enter},0,e));
 assert(a.accept({1,11,2,Command::attack},0,e));
 assert(!a.accept({1,11,2,Command::attack},0,e));
 assert(b.accept({1,12,2,Command::attack},0,e));
 assert(!a.accept({2,11,3,Command::leave},0,e));
 a.advance(1,e);b.advance(1,e);
 auto wa=a.sweepContact(1,e);auto wb=b.sweepContact(1,e);
 assert(wa&&wb&&wa->clip==0&&wb->clip==0);assert(!a.contact(1,e));
 a.advance(2,e);b.advance(2,e);assert(a.contact(2,e));assert(b.contact(2,e));
 a.advance(4,e);b.advance(4,e);assert(!a.contact(4,e));assert(!b.contact(4,e));
 e.firearm=true;a.advance(5,e);assert(!a.battle());assert(!a.contact(5,e));
 e.firearm=false;a.advance(6,e);assert(a.accept({1,11,4,Command::enter},6,e));
 e.sleeping=true;a.advance(7,e);assert(!a.battle());assert(!a.accept({1,11,5,Command::attack},7,e));
 HostSession reconnect(99);e.sleeping=false;reconnect.advance(8,e);
 assert(!reconnect.accept({1,11,6,Command::enter},8,e));assert(reconnect.accept({1,99,1,Command::enter},8,e));
 // Battle mode and temporary weapon changes must not refill stamina.
 HostSession resource(42);resource.advance(100,e);
 assert(resource.accept({1,42,1,Command::enter},100,e));
 assert(resource.accept({1,42,2,Command::dodge},100,e));assert(resource.stamina()==16);
 assert(resource.accept({1,42,3,Command::leave},100,e));
 assert(resource.accept({1,42,4,Command::enter},100,e));assert(resource.stamina()==16);
 assert(!resource.accept({1,42,5,Command::dodge},100,e));
 e.firearm=true;resource.advance(101,e);assert(!resource.battle());assert(resource.stamina()==16);
 e.firearm=false;resource.advance(102,e);assert(resource.accept({1,42,6,Command::enter},102,e));
 assert(resource.stamina()==16);assert(!resource.accept({1,42,7,Command::attack},102,e));
 resource.advance(105,e);assert(resource.accept({1,42,8,Command::dodge},105,e));assert(resource.stamina()==12);
 resource.advance(116,e);assert(resource.stamina()==12);resource.advance(117,e);assert(resource.stamina()==13);
}
