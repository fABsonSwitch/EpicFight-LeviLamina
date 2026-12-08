# EpicFight-LeviLamina
Native Windows x64 Minecraft Bedrock 1.26.60.5 port development, referencing Epic Fight 20.15.2.
## Development 0.0.2
Standalone prototype + host session validation model + animation/input/camera ownership policy + native SDK observer. Native target pins LeviLamina 26.60.13, LLVM major 22; xmake and transitive buildscript are not yet fully locked. Native observer does not alter gameplay, play animations, send packets, apply damage or change camera. No playable release yet.
## Assets
Run python tools/convert.py reference/epic-fight-20.15.2-mc1.20.1-forge.jar generated
with the permission-covered original. EFAC is a lossless source-space intermediate, not a Bedrock animation resource. No original assets in this commit. Preserve upstream notices. Do not distribute assets outside permission scope. Upstream: Epic Fight by Antikythera Studios and contributors, https://github.com/Antikythera-Studios/epicfight/tree/5c7f6e796a9ee239ffc59b812e15368a1038c34c.
## Tests
CMake / CTest builds core and ownership/session models. GitHub Windows builds the native observer separately. Neither proves in-game behaviour. Combat timing values in combat.hpp remain provisional. See docs/milestones.md.

## Local diagnostic preparation (not playable)
Download and extract the successful CI native observer artifact into a clean directory containing manifest.json and its DLL. With Python 3.10+ and your authorized original JAR, run from the repository:

```powershell
python tools/prepare_local.py "C:\path\epic-fight-20.15.2-mc1.20.1-forge.jar" "C:\path\extracted-observer" "local-test\EpicFightLeviLamina"
```

The script verifies the reference SHA via the converter, creates a new local folder with the native artifact, both required caches and upstream notices, and refuses to overwrite an existing folder. Do not upload the local-test folder or generated caches. Only use a disposable test world and the pinned runtime. When a sword attack reaches the observer, the log should report source pose and controller callbacks and target bone data if the hooks actually fire. No visible Epic Fight animations, custom damage or multiplayer functionality is provided by the diagnostic package. Live results are not yet verified.
