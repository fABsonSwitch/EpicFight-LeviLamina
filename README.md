# EpicFight-LeviLamina
Native Windows x64 Minecraft Bedrock 1.26.60.5 port development, referencing Epic Fight 20.15.2.
## Development 0.0.2
Standalone prototype + host session validation model + animation/input/camera ownership policy + native SDK observer. Native target pins LeviLamina 26.60.13, LLVM major 22; xmake and transitive buildscript are not yet fully locked. Native observer does not alter gameplay, play animations, send packets, apply damage or change camera. No playable release yet.
## Assets
Run python tools/convert.py reference/epic-fight-20.15.2-mc1.20.1-forge.jar generated
with the permission-covered original. EFAC is a lossless source-space intermediate, not a Bedrock animation resource. No original assets in this commit. Preserve upstream notices. Do not distribute assets outside permission scope. Upstream: Epic Fight by Antikythera Studios and contributors, https://github.com/Antikythera-Studios/epicfight/tree/5c7f6e796a9ee239ffc59b812e15368a1038c34c.
## Tests
CMake / CTest builds core and ownership/session models. GitHub Windows builds the native observer separately. Neither proves in-game behaviour. Combat timing values in combat.hpp remain provisional. See docs/milestones.md.
