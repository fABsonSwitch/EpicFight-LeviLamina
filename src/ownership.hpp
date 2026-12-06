#pragma once
#include <cstdint>
namespace epic {
enum class Owner : std::uint8_t { stock, epic, firearm, sleep };
enum class Action : std::uint8_t { none, stance, attack, dodge, guard, parry, stagger, skill };
enum Bone : std::uint16_t { torso=1, head=2, rightArm=4, leftArm=8, rightLeg=16, leftLeg=32, root=64 };
struct Context {
    bool runtimeReady{}, living{}, worldReady{}, sleeping{}, firearm{}, melee{}, battle{}, menu{};
    Action action{};
    // Mask is supplied by a validated clip and mapped to the actual rendered rig.
    std::uint16_t verifiedMask{};
};
struct Ownership { Owner input{}, camera{}, pose{}; std::uint16_t bones{}; };
constexpr Ownership resolve(Context c) noexcept {
    if (!c.runtimeReady || !c.living || !c.worldReady) return {};
    if (c.sleeping) return {Owner::stock,Owner::sleep,Owner::stock,0};
    if (c.firearm) return {Owner::firearm,Owner::firearm,Owner::firearm,0};
    if (!c.melee || !c.battle || c.menu) return {};
    if (c.action == Action::none || !c.verifiedMask) return {};
    constexpr std::uint16_t allowed = torso|head|rightArm|leftArm|rightLeg|leftLeg|root;
    if (c.verifiedMask & ~allowed) return {};
    return {Owner::epic,Owner::epic,Owner::epic,c.verifiedMask};
}
}
