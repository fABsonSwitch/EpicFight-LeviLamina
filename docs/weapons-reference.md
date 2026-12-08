# Weapon family registry — first integration increment
Reference: upstream Epic Fight 20.15.2 snapshot 5c7f6e796a9ee239ffc59b812e15368a1038c34c, WeaponCapabilityPresets.java and Animations.java. Local exact-JAR SHA-256: e8029554e4056da805edd4a86b99fc872c9ec4e6b4d2e7658a4184a6f8754e43.
- 27 style-specific sequences, 108 motion mappings, 15 innate-skill identifiers, 16 categories including shield.
- Preserve separate basic, dash, air and mounted actions; pitch variants for aim and shot.
- Exact vanilla and original item IDs, no arbitrary custom or TACZ weapon classification. Style selection context is portable only; native offhand, mount, sheath and skill states not wired.
- Two original accessor paths (tool_auto1 and dagger_dual_airslash) are absent from the pinned source tree and exact release JAR. Do not silently replace them. Resolve original loader alias/fallback semantics before enabling those actions.
- Native startup audits each referenced animation against the user's local cache; does not enable more weapon playback or custom items yet.
- Next: family-aware action clock with original per-clip timing and asset binding; native equip state and ranged events; item registration, models, textures, recipes, stats and multiplayer authority; then original skills/stances and collision. Existing sword preview remains intact.
