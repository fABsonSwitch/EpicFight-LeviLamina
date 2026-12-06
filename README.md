# EpicFight-LeviLamina
Native Windows x64 Minecraft Bedrock 26.60 port development, referencing Epic Fight 20.15.2.
## Status
Standalone C++ combat prototype only. No Minecraft DLL or playable mod yet. Timings other than explicitly checked roll cost and parry window are provisional; no live tests. The native SDK adapter, authoritative network path, animation retargeting, weapon sweeps and camera integration are outstanding.
## Tests
Build with CMake and run ctest. Windows CI builds the portable core only; its output is not a LeviLauncher package.
## Assets and credits
Upstream: Epic Fight by Antikythera Studios and its contributors, https://github.com/Antikythera-Studios/epicfight/tree/5c7f6e796a9ee239ffc59b812e15368a1038c34c.
Permission-covered JAR SHA-256: e8029554e4056da805edd4a86b99fc872c9ec4e6b4d2e7658a4184a6f8754e43.
Original assets and converted caches must remain outside this public repository. Preserve upstream notices and confirm distribution scope before packaging.
