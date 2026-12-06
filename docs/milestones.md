# Consolidated port milestones
- Portable combat prototype: prior Windows CI passed; timings provisional.
- Source-space converter: 376 clips, 35,181 keys, 18 rigs, 158 metadata files, 42 skill parameter files; local original JAR round-trip previously recovered. No coordinate retargeting or rendering.
- Host session model: protocol version, session epoch, monotonic action sequence, host tick and eligibility; no transport or native damage yet.
- Animation ownership model: optional pack owns ordinary poses; validated combat bone masks only; firearm/sleep precedence; actual renderer hooks pending.
- Native SDK observer: Windows compilation passed (47667208779 and 47673030267), runtime not tested.
- Source sword phase constants and collider dimensions recorded; sampled OBB primitive and strike ledger passed Windows CI (47673030267).
- Portable post-load pose interpolation (source normalized quaternion lerp, linear translation/scale), hierarchy composition and rigid socket extraction added; pose tests passed Windows CI (47677406977). No raw-matrix loader, retargeting or render hook yet.
- Outstanding: release-exact attack phases, verified blade collider transforms, animation playback/rigs, host network transport, damage, input interception, HUD, ModMenuBE, settings, LIP playable packaging, skills, bosses and full parity.
- Outstanding: inspect actual Smooth Moves and Actions & Stuff versions, TACZ/Cinematic Sleep/Day Counter integration, live single-player and swapped host P2P, OBS/shader benchmarks.
- Do not ship observer as playable or claim compatibility merely because a policy test passes.

- EFAC C++ source-cache importer: bounded file and record counts, exact matrix/TRS preservation and non-monotonic track flags. Original JAR inventory directly verified: 376 clips, 7,408 tracks, 35,181 keys (34,213 matrix, 968 TRS), seven out-of-order tracks. Python-to-C++ fixture test added. Source-space matrix-to-joint conversion and Bedrock renderer still pending. Local full-cache check: cacheTests <cache-file> original.

- Indexed EFAC lookup now owned by the native mod lifecycle, with optional local resources/animations.efac loaded relative to the DLL after the runtime version check, source inventory and sword clip checks, and cleanup on disable. No restricted source assets are uploaded; absence of a cache leaves the read-only observer unchanged. Index supports allocation-free lookup, but native animation rendering and actual gameplay remain unconnected. Windows compilation and synthetic fixture tests passed (47678436512); full reference inventory not loaded in Minecraft.

- Pinned SDK 26.60.13 CI inspection verified LocalPlayer::$swing(ActorSwingSource, HandSlot) -> bool. Added native accepted-swing observer with unchanged return and vanilla behavior, first-event diagnostic, and rollback/disable for both tick and swing hooks. This is NOT attack-intent interception: block interactions, remote player attacks, and network/damage/animation ownership need separate verified paths. Compile and in-game hook tests pending. Expanded SDK inspection to the correct world Player header, GameMode, renderer and animation declarations.
