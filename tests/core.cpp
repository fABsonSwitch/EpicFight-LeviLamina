#include "combat.hpp"
#include <cassert>
#include <cmath>
int main(){
 using namespace combat;
 Fighter player;assert(!player.attack(0));player.enter();assert(player.attack(0));assert(!player.attack(1));
 auto a=player.takeWindow(1);assert(a&&a->clip==0&&a->from==0&&std::abs(a->to-.05)<1e-9);
 assert(!player.takeContact(1));auto b=player.takeWindow(2);assert(b&&b->action==a->action&&std::abs(b->to-.1)<1e-9);
 assert(!player.takeContact(3));assert(!player.attack(7));player.advance(8);assert(player.attack(8));
 assert(!player.takeContact(9));auto c=player.takeWindow(10);assert(c&&c->clip==1&&c->action!=a->action);
 assert(player.takeContact(11));assert(!player.takeContact(12));assert(!player.attack(15));player.advance(16);assert(player.attack(16));
 auto d=player.takeWindow(18);assert(d&&d->clip==2);assert(player.takeContact(19));assert(!player.attack(27));
 player.advance(28);assert(player.attack(28));assert(player.takeWindow(29)->clip==0);
 player.advance(46);assert(player.attack(46));assert(player.takeWindow(47)->clip==0); // timeout
 player.advance(59);assert(player.dodge(59));assert(player.energy()==16);
 assert(player.defend(63,false)==Defense::dodged);assert(player.defend(64,false)==Defense::hit);
 assert(player.setGuard(64,true));assert(player.defend(71,false)==Defense::hit);
 assert(player.defend(71,true)==Defense::parried);assert(player.setGuard(71,true));assert(player.defend(72,true)==Defense::blocked);
 assert(player.setGuard(73,false));player.advance(83);assert(player.energy()==14);player.advance(84);assert(player.energy()==15);
 player.leave();assert(player.defend(85,true)==Defense::hit);assert(!player.attack(85));assert(!player.takeWindow(85));
 Fighter x,y;x.enter();y.enter();assert(x.attack(0));assert(y.attack(0));assert(x.takeContact(1));assert(y.takeContact(1));assert(!x.takeContact(1));assert(!y.takeContact(1));
}
