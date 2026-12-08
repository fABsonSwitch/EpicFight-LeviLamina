# Epic Fight: experimental native sword combat test kit

This is a source-implemented testing candidate, not a verified release. Use only Minecraft Bedrock 1.26.60.5 Windows x64 and LeviLamina 26.60.13. Use a disposable world. Do not redistribute generated original animation assets.

1. Extract this entire test kit. Keep the native/ and tools/ directories.
2. With Python 3.10 or newer, open PowerShell in the extracted kit. Use your authorized original 20.15.2 Forge JAR (the converter validates its SHA-256).
3. Prepare a fresh local mod directory:
   
   ```powershell
   python tools/prepare_local.py "C:\path\epic-fight-20.15.2-mc1.20.1-forge.jar" "native" "local-test\EpicFightLeviLamina" --experimental-host-sword
   ```
4. With Minecraft closed, back up and remove the old installed EpicFightLeviLamina folder. Copy the newly prepared EpicFightLeviLamina folder into LeviLauncher's mods directory. Do not install two copies.
5. Start Minecraft and a disposable locally hosted survival world. Equip a normal vanilla sword, use third person, stand on level ground. Do not sprint, jump, dual wield or use guns for the first combat check.

## Intended test scope
- Three distinct original sword attack poses, in sequence when attacks are spaced approximately 0.4 s, 0.4 s and 0.6 s apart. Use a target in reach. Visual playback is unverified.
- A living non-player target is damaged only when the deferred source sword contact intersects its current bounding box. The replay uses native attack handling, so vanilla immunity, damage and enchantment behavior may differ from Java Epic Fight.
- If a target leaves the hitbox before contact, damage should not replay. Do not mistake an ordinary vanilla hit for confirmed custom collision.
- Check logs for EPIC_WEAPON_POSE_WRITTEN, EPIC_HOST_SWORD_REQUEST and EPIC_HOST_SWORD_CONTACT. Logs are useful evidence but actual visible motion and target health must be checked.
- After the basic check, test optional Actions & Stuff and Smooth Moves separately, then together in the user's normal pack order. Confirm noncombat motion is preserved. Changed core rigs may safely fall back to their existing animations.

This candidate does not implement free-aim multi-target sweeping, PvP replacement, special-attack hitboxes or authoritative multiplayer animation synchronization. The hook path may not be used by all native game modes. If hooks fail or you see unintended behavior, remove resources/experimental-host-sword.flag and restart (vanilla damage); remove the mod entirely to restore normal rendering. The test-kit artifact excludes original assets by design.
