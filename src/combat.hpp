#pragma once
#include "sword_reference.hpp"
#include <algorithm>
#include <cstdint>
#include <optional>
namespace combat {
using Tick = std::uint64_t;
enum class Defense { hit, blocked, parried, dodged };
struct ContactWindow {
    std::uint64_t action;
    unsigned clip;
    double from, to;
};
// Normalized 1x ground sword timing. Host must supply monotonically increasing
// ticks; no client-supplied timing, hit or damage values. Guard, dodge and
// stamina remain provisional, as do speed scaling and transition links.
class Fighter {
public:
    void enter() { active = true; }
    void leave() { active = stance = guard = dodgeActive = false; next = step = 0; lastAction.reset(); lastContact.reset(); }
    void advance(Tick now) {
        if (stance && elapsed(now) + 1e-9 >= epic::reference::sword[step].duration) stance = false;
        if (lastAction && now >= *lastAction && now - *lastAction > 16) next = 0;
        if (now >= dodgeUntil) dodgeActive = false;
        if (!guard && !locked(now) && now >= dodgeUntil && now >= lastSpend + 12 && stamina < 20) ++stamina;
    }
    bool attack(Tick now) {
        if (!active || guard || now < dodgeUntil || locked(now) || (lastAction && now < *lastAction)) return false;
        if (lastAction && now - *lastAction > 16) next = 0;
        step = next;
        next = (next + 1) % static_cast<unsigned>(epic::reference::sword.size());
        started = now; lastAction = now; lastContact.reset();
        ++serial; if (!serial) ++serial;
        stance = true;
        return true;
    }
    std::optional<ContactWindow> takeWindow(Tick now) {
        if (!active || !stance || now <= started || (lastContact && now <= *lastContact)) return {};
        auto const& phase = epic::reference::sword[step];
        double to = std::min(elapsed(now),phase.contact);
        double from = std::max(elapsed(now-1),phase.preDelay);
        // Only the current host tick's interval. Never replay missed ticks,
        // sample an empty boundary, or accept the same interval twice.
        if (to-from <= 1e-9) return {};
        lastContact = now;
        return ContactWindow{serial,step,from,to};
    }
    bool takeContact(Tick now) { return takeWindow(now).has_value(); }
    bool dodge(Tick now) {
        if (!active || guard || locked(now) || now < dodgeUntil || stamina < 4) return false;
        stamina -= 4; lastSpend = now; dodgeUntil = now + 5; dodgeActive = true;
        stance = false; next = 0; lastAction = now; return true;
    }
    bool setGuard(Tick now,bool held) {
        if (!held) { guard = false; return true; }
        if (!active || locked(now) || now < dodgeUntil || stamina == 0) return false;
        if (!guard) { guardStarted = now; stance = false; next = 0; lastAction = now; }
        guard = true; return true;
    }
    Defense defend(Tick now,bool fromFront) {
        if (!active) return Defense::hit;
        if (dodgeActive && now < dodgeUntil) return Defense::dodged;
        if (!guard || !fromFront || stamina == 0) return Defense::hit;
        lastSpend = now; --stamina;
        if (stamina == 0) guard = false;
        return now - guardStarted < epic::reference::parryTicks ? Defense::parried : Defense::blocked;
    }
    unsigned energy() const { return stamina; }
private:
    double elapsed(Tick now) const { return now >= started ? static_cast<double>(now-started)/20. : 0.; }
    bool locked(Tick now) const { return stance && (now<started || elapsed(now)+1e-9<epic::reference::sword[step].recovery); }
    Tick started{},dodgeUntil{},lastSpend{},guardStarted{};
    std::optional<Tick> lastAction,lastContact;
    std::uint64_t serial{};
    unsigned step{},next{},stamina{20};
    bool active{},stance{},guard{},dodgeActive{};
};
}
