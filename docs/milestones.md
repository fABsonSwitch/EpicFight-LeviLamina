# Consolidated port milestones
- Portable combat prototype: prior Windows CI passed; timings provisional.
- Source-space converter: 376 clips, 35,181 keys, 18 rigs, 158 metadata files, 42 skill parameter files; local original JAR round-trip previously recovered. No coordinate retargeting or rendering.
- Host session model: protocol version, session epoch, monotonic action sequence, host tick and eligibility; no transport or native damage yet.
- Animation ownership model: optional pack owns ordinary poses; validated combat bone masks only; firearm/sleep precedence; actual renderer hooks pending.
- Native SDK observer: Windows compile check pending, runtime not tested.
- Outstanding: release-exact attack phases, verified blade collider transforms, animation playback/rigs, host network transport, damage, input interception, HUD, ModMenuBE, settings, LIP playable packaging, skills, bosses and full parity.
- Outstanding: inspect actual Smooth Moves and Actions & Stuff versions, TACZ/Cinematic Sleep/Day Counter integration, live single-player and swapped host P2P, OBS/shader benchmarks.
- Do not ship observer as playable or claim compatibility merely because a policy test passes.
