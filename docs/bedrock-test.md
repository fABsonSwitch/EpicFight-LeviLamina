# Epic Fight Bedrock diagnostic test kit
This is not a playable port. For the exact pinned runtime Minecraft Bedrock 1.26.60.5 and LeviLamina 26.60.13, Windows x64 only.

1. Extract the test kit ZIP.
2. Place your authorized original epic-fight-20.15.2-mc1.20.1-forge.jar beside START-HERE.md. Install Python 3.10+ if necessary.
3. Open PowerShell in the extracted test kit and run:
   ```powershell
   python tools/prepare_local.py epic-fight-20.15.2-mc1.20.1-forge.jar native EpicFightLeviLamina
   ```
   The output is a new EpicFightLeviLamina folder containing manifest, DLL, and locally generated animation/armature caches and notices. No profile is generated automatically.
4. Copy that entire folder into the mod directory of the matching LeviLauncher instance. Keep other copies of this mod disabled or removed. Use a disposable world.
5. Launch, enter third person, hold a vanilla sword, and swing in air and at a mob. Capture latest.log and any crash log. Look for source joint lines, accepted swing, source pose, and controller pose callback plus target bone rawCurrent/rawRest.
6. Send the log for calibration. The first run is read-only by default; visual Epic Fight animation playback is not expected. Do not invent a calibration file or upload the locally generated source caches publicly.
If the mod doesn't load, send the log rather than enabling additional experimental changes. Remove the mod folder to revert.
