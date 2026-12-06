#include "combat.hpp"
#include <cassert>
int main() {
    using namespace combat;
    Fighter player;
    assert(!player.attack(0));
    player.enter();
    assert(player.attack(0));
    assert(!player.attack(1));
    assert(!player.takeContact(3));
    assert(player.takeContact(4));
    assert(!player.takeContact(4));
    assert(player.attack(8));
    assert(!player.attack(9));
    player.advance(13);
    assert(player.takeContact(18));
    assert(player.attack(23));
    player.advance(28);
    assert(player.takeContact(35));
    assert(!player.attack(44));
    player.advance(47);
    assert(player.dodge(47));
    assert(player.energy()==16);
    assert(player.defend(51,false)==Defense::dodged);
    assert(player.defend(52,false)==Defense::hit);
    assert(player.setGuard(52,true));
    assert(player.defend(59,false)==Defense::hit);
    assert(player.defend(59,true)==Defense::parried);
    assert(player.setGuard(59,true));
    assert(player.defend(60,true)==Defense::blocked);
    assert(player.setGuard(61,false));
    player.advance(71);
    assert(player.energy()==14);
    player.advance(72);
    assert(player.energy()==15);
    player.leave();
    assert(player.defend(73,true)==Defense::hit);
    assert(!player.attack(73));
    Fighter a,b; a.enter(); b.enter(); assert(a.attack(0)); assert(b.attack(0));
    assert(a.takeContact(4)); assert(b.takeContact(4));
    assert(!a.takeContact(4)); assert(!b.takeContact(4));
}
