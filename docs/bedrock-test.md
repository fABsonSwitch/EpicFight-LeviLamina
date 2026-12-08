# Epic Fight Bedrock player + mob calibration kit
Read-only diagnostic, not a playable port. Requires Bedrock 1.26.60.5, LeviLamina 26.60.13, Windows x64.
## Install
1. Download the test kit artifact and extract the ZIP.
2. Place epic-fight-20.15.2-mc1.20.1-forge.jar beside START-HERE.md. Install Python 3.10+ if necessary.
3. Open PowerShell in the extracted folder and run:
   ```powershell
   python tools/prepare_local.py epic-fight-20.15.2-mc1.20.1-forge.jar native EpicFightLeviLamina
   ```
4. Copy the generated EpicFightLeviLamina folder into the matching LeviLauncher mods folder. Remove older copies. It contains mob-calibration.flag and both caches. No rotation profile is generated; do not create one yet.
5. Use a fresh disposable world with cheats on, Normal difficulty, Creative mode and third person. Temporarily disable animation-changing packs/mods to measure the stock rig; keep a backup of your normal configuration.
## Player
- Equip a vanilla diamond sword, swing at air, then swing at a zombie.
- Switch between first and third person. Return to third person for mobs.
## Mobs
Spawn one at a time with spawn eggs or /summon; keep each in view for at least four seconds, then remove it. Where safe, watch it move/attack as well. Captures are capped at three samples per type each launch, and may miss some animations. The mod does not force an attack or modify mobs.
- Zombie, husk, drowned
- Skeleton, stray, bogged, wither skeleton
- Enderman, creeper, spider, cave spider, iron golem
- Pillager, vindicator, evoker (Bedrock evocation_illager), ravager, vex, witch
- Piglin, piglin brute, zombified piglin (Bedrock zombie_pigman), hoglin, zoglin (test Nether mobs in Nether)
- Wither (test far away from builds, in a disposable world)
- Ender Dragon (separate disposable End world, or the same world's End; observe from a safe distance)
## Send results
Close Minecraft, send latest.log plus any rotated log and crash log if present. Look for EPIC_MOB_BEGIN, EPIC_MOB_BONE, EPIC_MOB_END and the existing player source pose/controller logs. Note any mob that wasn't available or did not appear in logs. Only logs are needed; do not upload the locally generated assets. If the game crashes, send the crash log and remove the mod. Removing resources/mob-calibration.flag disables mob sampling on restart. No visible Epic Fight animations or combat changes expected in this test.

## Parent topology follow-up
The controller returned unresolved parent index -2 in the first live capture. This revision attempts to read the registered static skeletal hierarchy and matches exact unique bone names, count, registry ID and all available parent edges. It reports EPIC_RIG_STATUS and EPIC_RIG_PARENT; unresolved, cyclic, mismatched or cross-hierarchy data is rejected, never treated as root. Existing explicit sword profiles now match by validated topology even when the target array is not in parent-first order. No default rotation profile or mob playback is enabled. First verify player plus one zombie on a disposable world; do not repeat the full mob checklist until the new hook has been validated. The registry accessor and threading assumptions require live verification.

## Offline player mapping report
The included `tools/calibrate_player.py` reads a single launch log with resolved player topology. Run `py tools/calibrate_player.py latest.log` to inspect a validated parent-first mapping of the captured 17-bone rigid player model to the original biped. This only reports; it never writes a profile by default. Explicit profile output requires a separately validated rotation slot, units, orthonormal basis and confirmation of the Euler convention. No guessed default calibration is shipped. Elbows and knees still need articulated geometry; this mapping only supports a rigid preview. Unknown geometry or unresolved -2 parent links fail closed.

## Experimental automatic sword preview
On the pinned runtime with original caches, the native code now attempts the three original sword clips on a validated exact 17-bone stock player rig without requiring a manually generated profile. The rotation slot, degrees and provisional X-reflection basis are drawn from the captured raw transforms and original model axes. The Euler convention, final render order, and visual appearance remain unverified; rigid limbs cannot reproduce original elbows/knees. Create resources/disable-sword-preview.flag to disable automatic preview on restart (remove any explicit preview-calibration.txt as well). Mismatched topology, invalid rest/scale, stale actor or absent source assets retain stock rendering. EPIC_SWORD_POSE_WRITTEN identifies successful writes per clip, not proof that the final on-screen pose is correct. Vanilla attack and damage remain unchanged. No multiplayer animation transport yet.

Build 33's native job failed LNK2019 for the generated `_globalSkeletalHierarchies` accessor (not exported by the pinned SDK import library). The direct import has been removed. Runtime resolution of the exact named accessor is optional. For the local player only, the fallback uses Mojang's [stock humanoid model](https://github.com/Mojang/bedrock-samples/blob/main/resource_pack/models/entity/humanoid.custom.geo.json) parent names and the exact 17 rest offsets from the live calibration log, checking every name, parent if available, rest translation, rotation and scale. No guessed parent root for -2; unknown or slim/custom geometry that differs fails closed. Mob registry resolution may still be unavailable. Visual validation remains outstanding.

## Expanded local biped preview
The original three sword IDs and recovery gates are retained. All compatible biped clips are bound and sampled at startup, with failed bindings counted separately. The local accepted-mainhand-swing hook now selects a complete basic sequence by exact recognized held-item identifier and default weapon style, using the same calibrated stock-player rotation adapter. Other weapon timing currently uses clip length, not Java attack-speed modifiers or phase metadata. Missing basic clips disable their sequence instead of substituting fabricated assets. Dash and jump attacks now have experimental native dispatch on a successful mainhand swing with grounded sprint or positive jump state (not swimming/gliding/in water). The actual offhand item selects the weapon style. Unsupported special clips return to vanilla. Mounted, locomotion, ranged, guard and skill triggers are not connected. Custom weapon items must exist independently; no registration, mob animation playback or multiplayer animation transport is added. Vanilla damage is unchanged. The existing disable-sword-preview.flag disables automatic rotation writes for the expanded preview too. A successful CI build does not establish visible in-game playback.

## Optional animation resource-pack compatibility (Actions & Stuff / Smooth Moves)
The native override executes after the existing animation controller and only while a valid local attack frame exists. A resolved humanoid hierarchy can include additional bones (up to 128 total) if all ten mapped core joints retain the measured stock direct-parent relationships and bind transforms. Additional bones are never written; their local transforms remain resource-pack-owned. Ordinary locomotion, facial/cosmetic animation, model/texture selection and noncombat events remain with the active resource packs. The original stock fallback is retained; unknown -2 parents, ambiguous hierarchies and altered core topology fail closed. The rotation-only renderer does not reproduce articulated elbows/knees or support arbitrary renamed/reparented rigs. This is interoperability infrastructure with synthetic regression tests, not a live compatibility certification for either named pack; no pack assets are redistributed. When further locomotion hooks are added, keep them disabled by default under animation packs unless the user explicitly enables Epic Fight locomotion. Existing sleep and unsupported-item cancellation remain in place.

### Combat rig cache and stricter automatic geometry validation
For a single target hierarchy, the render thread caches the validated profile and target index ordering. Cache keys own bone names, resolved parent indices and exact bind transforms; the cache is invalidated when those differ or the mod generation changes. Current transforms and mapped scales are still validated each callback. Multiple hierarchies retain the ambiguity check and uncached matching path. Automatic writes now require the measured core bind transforms even for 17-bone rigs; the previous looser stock mapping is no longer a bypass. Exact calibrated stock topology is still recoverable for unresolved -2 parents. Explicit local profiles remain available for legitimately different rigs. No FPS or actual pack compatibility claim is made until live testing.
