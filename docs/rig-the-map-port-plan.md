# Rig the Map port plan for DListers

Build a native Canis game that feels like Rig the Map. The defining loop is a short building phase that lets teams change the routes and surfaces they fight on, followed by first-person combat with limited lives. Match the choices available to players and the timing, scale, and feedback of those choices. Write the gameplay in C++ using SuperPupUtilities conventions.

## References and scope

- Use the Unity project at `/home/eric/Git/RigTheMap`, inspected at `7be3e41`, for gameplay, authored values, map scale, and audiovisual references. Start with its weapon registry and assets, player prefabs, placement preview, match rules, and spawn scenes.
- Use `/home/eric/Git/RigTheMapCanis` for its documented map conversions, asset provenance and playtest evidence. Review reusable rendered assets individually. Write DListers' gameplay in this checkout.
- Use `/home/eric/Git/SPUTestGround` at `ddf2bb0` for the SuperPupUtilities library brought into DListers. Keep its namespace and mirrored source and header directories.
- DListers pins Canis at `4b15878`. Keep this engine revision through the first playable slice. Put port-specific code under `game/include/RigTheMap/` and `game/src/RigTheMap/`, and content under `project/assets/RigTheMap/`.

## What to match in play

| Area | Reference target |
| --- | --- |
| Movement and camera | Responsive aiming, clean stop and start, sprint and jump distances, air control, landing, knockback, camera height and field of view. Tune on the source map's geometry so routes and jumps feel familiar. |
| Building | Fast switching and rotation, a readable validity preview, a visible placement limit, and placed objects that change combat routes. Preserve the original piece behavior, including ice, towers, barricades, jump pads, spikes, health pickups, and one-way walls. Keep placements between rounds. |
| Combat | Distinct aim, fire rhythm, reload, impact, and movement effects. Use the rifle and SixShooter as readable baselines, then tune shotgun spread and self-knockback, hammer wind-up and impact, and the shark's homing projectile and blind effect. Start from the authored weapon values. |
| Match | Blue and Green, a 40-second build phase, three lives and three placements by default, five-second respawns while lives remain, and first to two round wins. Verify phase resets, low-player timer behavior, ties, and late joins in the reference. Practice mode can advance with one local player. |
| Presentation | Carry over the playful weapon and character silhouettes, team readability, map sightlines, and recognizable cues where reusable assets are available. Give firing, reloading, getting hit, placement rejection, and the end of a round distinct feedback. |

## SuperPupUtilities reuse

| Utility | Use in DListers |
| --- | --- |
| `Helper::Health` | Authoritative health, damage, heal and death. The match code owns teams, remaining lives and respawn eligibility. |
| `Helper::Timer` and `Managers::TimerManager` | Fixed-step phase, cooldown and respawn timing where timers have a clear scene owner. Keep replicated deadlines and phase transitions in the match state. |
| `SimpleObjectPool` and `Bullet` | Reuse for short-lived projectile effects, tracers and impacts where their behavior fits. Implement the shark's distinct steering and statuses in a focused component. Keep visual hits separate from authoritative damage. |
| `I_Weapon` and `Inventory` | Reuse when they fit weapon selection and equipment. Keep per-weapon magazine and reload behavior explicit, including switching and cancellation. |
| Canis signals and editor exports | Expose authored references and tuning with `CANIS_EDITOR_EXPORT`. Connect HUD and effects to health, ammo, placement and round changes through signals. Use `Ready`, `Update` and `FixedUpdate` for their normal responsibilities. |

Keep match rules in a small, testable module. Use separate scripts for player control, weapon handling, placement, match flow, HUD and lobby. Use Canis math, input actions, colliders and raycasts. Reuse Animator, prefabs, particles and audio for presentation.

## Naming convention

Apply these rules to new gameplay code and public interfaces in the port.

- Class names use PascalCase nouns, such as `PlayerController` and `MatchDirector`.
- Public member variables use camelCase, such as `moveSpeed`.
- Private member variables use `m_camelCase`, such as `m_verticalSpeed`.
- Functions and methods use PascalCase, such as `CanPlace` and `ApplyDamage`.
- Parameters use `_camelCase`, such as `_deltaTime` and `_target`.

Use the same names for editor-exported gameplay fields so the Inspector and source are easy to read together.

## Implementation milestones

1. **Reference baseline.** Record short clips of traversal, each weapon, placement and one match transition. Record the tuning values and source map landmarks. Choose the default `GameScene` for the first slice and verify a list of other playable maps with valid team spawns. The current Unity build list includes Plaza. Confirm it in the current playable build before putting it in the port's rotation.
2. **One playable local match.** Import the first map and check spawn grounding, sightlines and collision. In one practice scene, implement aiming, sprinting and jumping, a target that can fight back, the rifle and SixShooter, a placement preview and a few pieces that affect movement, then play through Build, Fight and Match Over. Wire up a readable HUD. This slice should already show why building changes the next fight.
3. **Complete the distinct mechanics.** Add the seven-piece palette, the remaining weapon behaviors, surface effects, health pickups, and correct phase transitions. Set up first- and third-person animations, recoil, hit feedback, audio and round cues. Add more maps only after checking team spawns, collision and placement surfaces for each one.
4. **Add real multiplayer.** Use Canis `NetworkSession` for direct play first and the configurable CanisRelay service for relay play. The host owns phase, spawn, damage, ammo, placements, scores and victory. Clients send input and action intent and interpolate remote changes. Start with two local processes, test both transports, then measure larger sessions up to the original 32-player target before advertising that capacity.
5. **Polish and package.** Add the launch menu and lobby, match settings, team and scoreboard displays, rematch and return flows, and controller prompts. Tune using matched recordings of the same runs in both games. Test a packaged game as well as Editor Play and Stop.

## Engine decisions before implementation

Canis already provides input actions, physics colliders and raycasts, scene/prefab loading, Animator, UI, signals, particles, audio and direct/relay sessions. Start with those. Use a focused movement test to check capsule ground contact, steps, ramps, jumping and surface effects. If the current 3D physics API cannot support that feel, write a separate engine plan for the smallest reusable character-motion or sweep API and define its tests before changing Canis. Apply the same rule to any demonstrated networking or editor-authoring gap.

## Acceptance checks

- Play one complete local match on the first map. Show a placement changing the route, a rejected placement leaving the budget intact, a hit, a reload, a limited-life respawn and a match result.
- Compare ground speed and jump reach, build preview responsiveness, weapon rhythm and impact, and room-to-room timings against the baseline captures. Ask the game owner to play the local slice before tuning the rest of the maps.
- Exercise deterministic round rules and the resource limits, then verify two real processes agree on placement, damage, respawns and the result on both direct and relay sessions. Include failed joins and disconnects.
- Verify the game opens from the normal DListers build and a standalone package. Check that scene references, maps, textures, sounds and credits travel with the package.

## Follow-up plan for the teaching example

The playable port gives us a baseline for match rules, five maps, and direct and relay play. This pass moves asset wiring into the editor, brings the HUD and effects closer to the Unity original, and makes the scripts easier for students to follow.

### 1. Capture the reference and prove Inspector wiring

- Record Unity and Canis at 1280×720 on GameScene. Capture Build, normal combat, low health, low ammo, reload, a confirmed hit, respawn, and match results. For effects, record each weapon firing and striking a player and a surface. Use the Unity HUD assets and weapon prefab references to identify the content that actually appears in play.
- Build one small editor-authored slice on the existing Canis revision. Use the player, rifle, barricade, HUD, and one muzzle effect. Export entity references and typed scene, model, material, texture, and audio handles where applicable. Use Canis scene handles for reusable prefabs.
- Verify drag-and-drop, save and reopen, prefab instantiation, and standalone loading. Check that changing a rifle sound or the barricade prefab in the Inspector takes effect without a rebuild. For any field the pinned editor cannot bind or serialize, reproduce the gap in the slice and write a separate engine plan before changing Canis.

### 2. Move the game into scenes and prefabs

- Author a bootstrap scene with a match director and references to the menu, lobby, and five map scenes. Put team spawn entities in the maps. Keep stable map, weapon, and construction IDs for networking. Resolve the assigned scene at the Canis network API boundary.
- Create reusable player, viewmodel, weapon, construction, pickup, HUD, menu, and effect prefabs. Give each scene or prefab a clear root and wire its child entities through public exported fields. Attach native colliders where they preserve movement, placement, and hit behavior.
- Move authored movement values, match defaults, weapon tuning, and placement data into Inspector fields. Keep instance state private to the scripts or the host simulation as appropriate. Report a missing required reference with the owning scene or prefab and field name.
- Remove literal asset paths and hierarchy-name lookups from the Rig the Map gameplay code. Put the asset relationships in serialized scene and prefab references. Verify that moving or renaming an assigned asset in the Canis editor preserves the reference.

### 3. Use the SuperPupUtilities script patterns

- Use `PlatformerPlayer` as the model for player control and `PlatformerHUD` as the model for HUD references and signal handlers. Give the player controller, weapon controller, build tool, match director, and HUD distinct responsibilities. Use `Ready` for scene wiring, `Update` for input and presentation, and `FixedUpdate` for authoritative simulation.
- Reuse `Health` signals for damage, healing, and death. Keep one authoritative health value per player with snapshots reflecting it. Use the existing `TimerManager` lifecycle for scene-owned countdowns and feedback. Keep replicated phase and respawn deadlines in the fixed-step rules. Verify that each timer advances once per intended update.
- Keep the rule and network tests usable outside the presentation layer. Follow the agreed naming convention for exported fields and ordinary code. Keep weapon and placement authorization on the host.

### 4. Recreate the Unity HUD as a native prefab

- Use Unity's `PlayerHUD.uxml`, `PlayerHUD.uss`, and round UI as the layout reference. Recreate the bottom-left health and lives, bottom-right ammo and weapon display, centered reticle and hit marker, and build count and timer. Match the original visibility, positioning, color and feedback for each gameplay state.
- Build it in Canis with canvas anchors, text, images, and bar fills. Bind exported entity references and update individual widgets from health, ammo, hit, placement, and phase events.
- Compare the same gameplay states side by side at 1280×720 and a second aspect ratio. Check the Canis Game dock as well as the standalone window.

### 5. Port the effects as native prefabs

- Inventory the effects referenced by the active Unity gameplay assets. Start with muzzle flash and smoke, weapon trails, surface impacts and decals, player hit and death effects, shark feedback, and construction and pickup cues. Record the source asset, texture, trigger, duration, and expected appearance for each.
- Reuse source textures, flipbooks, meshes, and audio. Recreate Unity particle and VFX Graph behavior with Canis particle emitters, materials, and effect prefabs. Match trigger timing, lifetime, scale, color, and orientation. Record visual differences that remain after the comparison.
- Drive effects from accepted gameplay events. Test once per local and remote shot or placement, including a sustained fight and a map change. Reuse SuperPupUtilities pooling and Bullet behavior where they fit the effect.

### 6. Verify the complete game and the teaching workflow

- Play a full local match, test Editor Play and Stop, and launch the packaged game. Verify both direct and relay host/client matches and all five map loads. Rerun the rules, combat, and network tests.
- Perform three changes entirely in the Inspector. Swap a weapon sound, replace a construction prefab, and adjust a HUD reference. Save, reopen, and verify all three in play. Check that the released gameplay source contains no hard-coded asset paths and that the packaged build resolves the assigned references.
- Link side-by-side HUD and effects captures in the source guide. Give students a short walkthrough from the bootstrap scene to one weapon prefab and one HUD signal connection.

## Effect reference

The effects are authored in [Prefabs](../project/assets/RigTheMap/Prefabs).
Combat, construction, and avatar effects are assigned on the **Player** prefab.
The **SharkProjectile** prefab owns its trail, and the **GameHud** prefab owns
damage, death, and respawn feedback. Imported textures are in
[CombatEffects](../project/assets/RigTheMap/CombatEffects). The lifetimes below
are the Canis settings. File names in the Unity column are from the original
project's Assets folder.

| Effect | Unity source | Canis trigger and appearance |
| --- | --- | --- |
| Muzzle flash | `Prefabs/Effects/CustomMuzzleFlash.prefab`, `FlashParticle.tif` | Warm camera-facing flash for 65 ms at the accepted shot's muzzle. Flash and smoke share one muzzle prefab. A shotgun volley instantiates it once. |
| Muzzle smoke | `smokeysteam.tif` | Translucent gray puff at the muzzle, fading over 300 ms. |
| Tracer and surface impact | `Prefabs/Effects/BulletImpact.prefab`, `HitExplosionSmoke_2x2.png`, bullet hole texture | A Bullet tracer travels from the muzzle to the confirmed hit. The impact emits a four-frame, 190 ms smoke burst and a fading decal oriented to the surface. |
| Player impact and death | `HitStreaks.png`, `HitExplosionSmoke_2x2.png`, original damage and elimination audio | Warm hit streaks for 130 ms on the confirmed target and a 290 ms smoke burst at the point of elimination. |
| Shark | `Prefabs/shark2f.prefab`, `Prefabs/SharkHitVisual.prefab`, `SharkBlind.shadergraph`, `SharkNomNom.asset` | Source model with a 210 ms particle trail and an impact burst. The target gets the blindness overlay and the original audio cue. |
| Hammer | Original hammer art and impact audio | Swing follows the confirmed windup. The burst and cue follow the confirmed impact. |
| Construction and health | `Art/RIG_THE_MAP/Particles/Dust/clouds.png`, construction audio and pickup model | A 280 ms dust burst and cue on accepted construction. Health spawners show the pickup model while it is available and collection updates the health bar. |

## Implementation verification

- A full local match reached Results after two round wins, with construction,
  rejected placement, reloads, kills and respawns. All five maps loaded and
  passed collision raycasts. Ten automated suites passed.
- The network probe completed two-player direct and relay matches under normal
  and lossy transport. The Linux package reached the build phase while running
  outside the checkout. The weapon replay exercised the rifle, shark, hammer,
  shotgun and six-shooter, and confirmed the rifle surface cue and hammer impact cue.
- In a separate editor project, the Game dock entered and left Play mode twice.
  Dragging a reload sound, a construction prefab and a HUD widget into the
  Inspector persisted after save. The replacement Tower spawned, the HUD followed
  the reassigned widget, and the rifle played the replacement sound after an
  asset rename that preserved its meta UUID. These edits were verification only.
- See the [HUD comparison at two aspect ratios](../build/rig-the-map-authoring-verification/hud-comparison.png)
  and the [Canis weapon effects captures](../build/rig-the-map-authoring-verification/effects-captures.png).
  These are local build artifacts. The Unity panels render the source UXML and
  USS with controlled state values.
  The Canis panels come from gameplay. The comparisons cover HUD layout and
  state changes. Original Unity VFX Graph shaders are represented by textured
  native emitters and an overlay, so effect silhouettes and blending can differ.
