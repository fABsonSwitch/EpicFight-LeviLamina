#pragma once
#include "combat.hpp"
#include <cstdint>
#include <optional>
namespace epic {
enum class Command : std::uint8_t { enter, leave, attack, dodge, guardOn, guardOff };
struct Input { std::uint32_t protocol; std::uint64_t epoch, sequence; Command command; };
struct Eligibility { bool alive{}, sameWorld{}, sleeping{}, melee{}, firearm{}; };
// One instance per authenticated transport peer. Never trust a peer id, clock,
// weapon eligibility or damage amount embedded in a client payload.
class HostSession {
    combat::Fighter fighter_;
    std::uint64_t epoch_{}, last_{};
    bool battle_{};
    std::optional<combat::Tick> tick_;
public:
    explicit HostSession(std::uint64_t epoch):epoch_(epoch){}
    void invalidate(){fighter_.leave();battle_=false;}
    void advance(combat::Tick now, Eligibility e){
        if(tick_ && now<=*tick_) return;
        tick_=now;
        if(!valid(e)) invalidate();
        if(e.alive && e.sameWorld) fighter_.advance(now);
    }
    bool accept(Input in, combat::Tick now, Eligibility e){
        if(in.protocol!=1 || !epoch_ || in.epoch!=epoch_ || !in.sequence || in.sequence<=last_ || !tick_ || now!=*tick_) return false;
        if(static_cast<unsigned>(in.command)>static_cast<unsigned>(Command::guardOff)) return false;
        last_=in.sequence;
        if(!valid(e)){invalidate();return false;}
        switch(in.command){
        case Command::enter: if(battle_) return false; fighter_.enter();battle_=true;return true;
        case Command::leave: invalidate();return true;
        case Command::attack:return battle_&&fighter_.attack(now);
        case Command::dodge:return battle_&&fighter_.dodge(now);
        case Command::guardOn:return battle_&&fighter_.setGuard(now,true);
        case Command::guardOff:return battle_&&fighter_.setGuard(now,false);
        }
        return false;
    }
    std::optional<combat::ContactWindow> sweepContact(combat::Tick now, Eligibility e){
        if(!valid(e)){invalidate();return {};}
        if(!battle_||!tick_||now!=*tick_)return {};
        return fighter_.takeWindow(now);
    }
    bool contact(combat::Tick now, Eligibility e){return sweepContact(now,e).has_value();}
    bool battle()const{return battle_;}
    unsigned stamina()const{return fighter_.energy();}
private:
    static bool valid(Eligibility e){return e.alive&&e.sameWorld&&!e.sleeping&&e.melee&&!e.firearm;}
};
}
