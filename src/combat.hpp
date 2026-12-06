#pragma once
#include <array>
#include <cstdint>
namespace combat {
using Tick = std::uint64_t;
enum class Defense { hit, blocked, parried, dodged };
struct Move { Tick contact; Tick recovery; Tick buffer; };
// Provisional prototype timing; not validated against upstream.
inline constexpr std::array moves{Move{4,13,5},Move{5,15,5},Move{7,19,6}};
class Fighter {
public:
    void enter() { active = true; }
    void leave() { active = stance = queued = contacted = guard = dodgeActive = false; step = 0; }
    // Resource and recovery clocks belong to the player, not the battle-mode toggle.
    void advance(Tick now) {
        if (stance && now >= started + moves[step].recovery) {
            bool chain = queued && step + 1 < moves.size();
            auto next = step + 1;
            stance = queued = false;
            if (chain) begin(now,next);
        }
        if (now >= dodgeUntil) dodgeActive = false;
        if (!guard && !stance && now >= dodgeUntil && now >= lastSpend + 12 && stamina < 20) ++stamina;
    }
    bool attack(Tick now) {
        if (!active || guard || now < dodgeUntil) return false;
        if (!stance) { begin(now,0); return true; }
        auto move = moves[step]; auto end = started + move.recovery;
        if (queued || step + 1 == moves.size() || now < end - move.buffer || now >= end) return false;
        queued = true; return true;
    }
    bool takeContact(Tick now) {
        if (!stance || contacted || now != started + moves[step].contact) return false;
        contacted = true; return true;
    }
    bool dodge(Tick now) {
        if (!active || guard || stance || now < dodgeUntil || stamina < 4) return false;
        stamina -= 4; lastSpend = now; dodgeUntil = now + 5; dodgeActive = true; return true;
    }
    bool setGuard(Tick now,bool held) {
        if (!held) { guard = false; return true; }
        if (!active || stance || now < dodgeUntil || stamina == 0) return false;
        if (!guard) guardStarted = now;
        guard = true; return true;
    }
    Defense defend(Tick now,bool fromFront) {
        if (!active) return Defense::hit;
        if (dodgeActive && now < dodgeUntil) return Defense::dodged;
        if (!guard || !fromFront || stamina == 0) return Defense::hit;
        lastSpend = now; --stamina;
        if (stamina == 0) guard = false;
        return now - guardStarted < 8 ? Defense::parried : Defense::blocked;
    }
    unsigned energy() const { return stamina; }
private:
    void begin(Tick now,std::size_t index) { step=index; started=now; stance=true; contacted=false; }
    Tick started{},dodgeUntil{},lastSpend{},guardStarted{};
    std::size_t step{};
    unsigned stamina{20};
    bool active{},stance{},queued{},contacted{},guard{},dodgeActive{};
};
}
