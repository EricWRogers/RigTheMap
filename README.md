# DListers

DListers is the native Canis port of **Rig the Map**. Build cover and change routes before the Blue and Green teams fight for two round wins.

Template release: **super-alpha-0013**, using Canis
`4b158782f4faa0a3954faeb503010f2c00e84608` from `develop`.
See the [release notes](docs/releases/super-alpha-0013.md).

The project uses the standard Canis layout.

- `canis/` as the engine submodule
- `external/` as dependency submodules
- `game/` for gameplay code
- `project/` for runtime assets and editor-facing project files
- `project_settings/` as the source project settings copied into `project/` by the build
- `cmake/`, `scripts/`, `.gitmodules`, and root `CMakeLists.txt`

## Build

```bash
git submodule update --init --recursive
python3 -m pip install -r game/tools/requirements-input.txt
cmake --preset debug
cmake --build --preset debug -j24
```

Input generation needs PyYAML 6.0.3 or a later 6.x version. If the editor or
VS Code starts CMake with a virtualenv that lacks PyYAML, the generator checks
the other Python interpreters on PATH. CMake reports the interpreter it uses
for input generation.

Project identity lives in `project_settings/project.canis`:

```yaml
gameName: DListers
gameVersion: 0.0.0
assetVersion: 0.0.0
executableName: DListers
```

`gameName` is the human-facing window title. `executableName` must not contain
spaces and is read by root CMake to name the executable target and output file.
Reconfigure CMake after changing `executableName`. The release manifest records
`gameVersion` and `assetVersion`, and Steam release archives use `gameVersion`.

## Run

```bash
./project/DListers --game-only
```

The editor's **Launch** button starts a separate game-only process. An empty
`launchExecutablePath` is recommended because Canis then launches the currently
running product executable from the correct runtime directory.

## Play Rig the Map

Choose **Play Local** for a complete match against a practice opponent. You start
on the Blue side and the practice opponent starts on the Green side. Choose a
level from **Map Name**. **Create** and **Join** support LAN and CanisRelay.
**Settings** controls audio and the host's lives and placement budget. Under
**Primary Weapons**, choose which weapons can be assigned in hosted and local
matches. Turn all four off for pistol-only combat. In the
lobby, choose a team and ready up before the host starts. Direct sessions use
the host address and UDP port. Desktop relay sessions use the relay address,
UDP port and join code. Browser players use WebRTC and the same room codes.

The rotation includes GameScene, JoshScene, Farm, IndieFest and Plaza. Each round
starts with 40 seconds to place structures. The default is three placements and
three lives per player. Structures stay on the map between rounds. The first
team to win two rounds wins the match.

| Action | Keyboard and mouse | Gamepad |
| --- | --- | --- |
| Move / aim | WASD / mouse | Left / right stick |
| Sprint / jump | Left Shift / Space | Left stick press / South |
| Fire or place | Left click | Right trigger |
| Reload | R | West |
| Primary / secondary | 1 / 2 | North / D-pad down |
| Choose structure | Mouse wheel | D-pad left / right |
| Rotate structure | Q / E | Left / right bumper |
| Pause or back | Escape | East |

Use Tab to view the scoreboard in a match. In local practice, F2/F3 cycle the
primary weapon, F7 restarts directly in combat and F9 restarts with the build phase.

### Editing menu controls

Open `project/assets/Prefabs/MatchMenu.scene` and select a button.
In its `Canis::UIButton`, choose the target entity, target script, and named
action. For example, **Play Local** is wired to `MainMenu` → **Play Local**.
The action registrations are in the page scripts under `game/src/UI`.

A button's `MenuButton.row` supplies its live label, enabled state, and
keyboard focus. Its `UIButton` binding chooses the function. On the map
selection page, each `MapChoice` also has an editable scene reference.

For text fields, select the row's `Canis::UIInputField`. Its `displayEntity`
points to the text label, and its `targetEntity`, `targetScript`, and
`targetProperty` bind the value to `ConnectionFields` on the menu root.
Set the placeholder, allowed characters, and length limit on the input field.
Press Delete to clear an existing value while the field has focus.

## Inspector walkthrough

1. Open [MainMenu.scene](project/assets/MainMenu.scene) and select
   **Match director**. Its Inspector contains the menu, lobby, five maps, shared
   prefabs, movement values and round defaults. The map scenes contain
   [TeamSpawn](game/include/TeamSpawn.hpp) scripts that mark each team's
   starting positions. Open the **Player** prefab for construction and combat
   effects, and the **SharkProjectile** prefab for trail settings. Keep the order
   of the map, weapon and construction slots
   when swapping assignments because the host and clients use the slot IDs.
2. Expand **Match director** and select **Rifle definition**. Drag an audio asset
   onto `reloadSound`, or a scene prefab onto `viewmodel`. Open the assigned
   [Rifle prefab](project/assets/Prefabs/Rifle.scene) to edit its model
   and material. The weapon root is the grip, and the **Muzzle** child places
   its flash and tracer. The [Avatar prefab](project/assets/Prefabs/Avatar.scene)
   holds the same weapon prefab at its hand mount. To try the same workflow
   for construction, open **Trench
   Barricade definition** and drag a prefab onto `prefab`. Its bounds control
   the placed structure's collision and should match the replacement mesh.
3. Open [GameHud.scene](project/assets/Prefabs/GameHud.scene). Select
   **Game HUD** and drag widgets from the Hierarchy into the
   [GameHud](game/include/UI/GameHud.hpp) fields. In the same Inspector,
   expand **Health** and follow its `healthChanged` connection to
   `GameHud.OnHealthChanged`. The match copies the local player's replicated
   health into this component. Its **hurt** and **outOfHealth** signals call
   **PlayerFeedback**, which owns the damage overlay, timer, and audio.
4. Save, reopen the scene, and play. Try **Play Local**, then use F7 to enter
   combat or F9 to start with construction. Asset handles follow the UUID when
   an asset and its meta file move together.

## Port structure

- [Simulation](game/src/Simulation.cpp) sets the order of the host and offline
  gameplay update. For individual rules, open
  [rounds](game/src/Match/RoundRules.cpp), [health](game/src/Player/MatchHealth.cpp),
  [weapons](game/src/Weapons/MatchCombat.cpp), or
  [the shark projectile](game/src/Weapons/SharkProjectile.cpp).
- Start at [ConstructionTool](game/src/Construction/ConstructionTool.cpp) to
  follow placement. It checks the local preview and emits a request. The host
  checks it again in [ConstructionRules](game/src/Construction/ConstructionRules.cpp),
  then [ConstructionView](game/src/Construction/ConstructionView.cpp) shows the
  confirmed prefab. The definition's editable bounds supply collision.
- [NetworkGame](game/src/Multiplayer/NetworkGame.cpp) handles the host and guest
  updates. [MatchActions](game/src/Multiplayer/MatchActions.cpp) turns received
  commands into gameplay calls. [MatchSnapshot](game/src/Multiplayer/MatchSnapshot.cpp)
  encodes and validates current match state. Canis supplies the command retry
  queue and snapshot framing for both direct and relay play.
  The host sends movement at 120 Hz and match snapshots at up to 60 Hz.
  Remote players interpolate with a two-tick buffer of about 16.7 ms.
  Clients acknowledge placement transforms, and later snapshots still report
  health-pickup availability.
- [Presentation](game/src/Presentation.cpp) spawns the player, HUD,
  and menu, then connects their live instances.
  [CombatFeedback](game/src/Effects/CombatFeedback.cpp) plays confirmed combat
  events and signals the hit marker. [CombatEffects](game/src/Effects/CombatEffects.cpp)
  uses SuperPupUtilities Bullet for tracers.
- [ConstructionView](game/src/Construction/ConstructionView.cpp) owns placement
  previews, pieces and pickups. [WorldActors](game/src/WorldActors.cpp)
  spawns avatars and sharks. [SharkView](game/src/Weapons/SharkView.cpp) owns
  each shark's trail. The [Muzzle prefab](project/assets/Prefabs/Muzzle.scene)
  contains both the flash and smoke. Each [EffectEmitter](game/src/Effects/EffectEmitter.cpp)
  plays its authored particles in `Ready`.

The HUD uses the layout from Unity's `PlayerHUD.uxml` and `PlayerHUD.uss` with
the original reticle art. See the [effect reference](docs/rig-the-map-port-plan.md#effect-reference)
for source assets and Canis prefab settings. The port adapts the earlier
RigTheMapCanis foundation and uses the original Unity project for maps, meshes,
audio and tuning. Plaza and the seven construction meshes were exported from
the Unity 7 branch. Character locomotion uses a procedural gait.

## Runtime validation

Canis supports deterministic, offscreen scene capture. After building:

```bash
./scripts/capture-runtime-scene.sh \
  assets/MainMenu.scene validation/rig-the-map.png 1280 720 1
```

The port was exercised through a full local match, all five map loads, Editor
Play and Stop, and a standalone Linux build. Two players completed direct UDP
and CanisRelay matches with and without packet loss. See the
[verification notes](docs/rig-the-map-port-plan.md#implementation-verification).

## Native package

```bash
JOBS=24 ./scripts/package-native.sh
```

The relocatable package is written to `build-native-release/package`.
Settings are copied explicitly even when gameplay code does not relink.

## Release build dialog and CLI

The editor's **Release** dialog uses `scripts/build-release.cmake` and requires
CMake 3.25 or later. To package the native C++ starter from the command line:

```bash
cmake -DPLATFORM=desktop -DSCENE=assets/scenes/default.scene \
  -DOUTPUT=Builds/Desktop -DCSHARP=OFF -DSTEAM_AUDIO=OFF \
  -DJOBS=8 -P scripts/build-release.cmake
```

Use an empty folder or a folder containing an existing Canis release. A
successful rebuild replaces the previous release contents. The tool also
supports `web`, PC-connected `desktop-vr`, and `steam`. Web requires Emscripten,
and managed web also requires the .NET wasm-tools workload. Desktop VR requires
OpenXR. Steam releases produce a versioned ZIP and use Valve's Sniper SDK
container on Linux. Intel macOS 10.15 desktop releases require C# and OpenXR
disabled.

CMake accepts `CANIS_PROJECT_CONFIG`, `CANIS_BUILD_ASSETS_DIRECTORY`, and
`CANIS_BUILD_SETTINGS_DIRECTORY` overrides for isolated release staging.
Use `-DPROJECT=/path/to/project` to package that project's assets and settings
with the native code, tags, and input schema from this source checkout.

## Web build

```bash
CANIS_SKIP_EMSDK_BOOTSTRAP=1 JOBS=24 ./scripts/build-web.sh web-release
```

The template includes a generic Emscripten shell and IDBFS persistence setup in
`project/web/`. Customize the HTML title and loading presentation for the game.

The editor's **Release Build** dialog adds `itch-upload.zip` to the Web
output folder when the export fits itch.io's limits. To package an existing
web export manually, run:

```bash
python3 scripts/package-itch-web.py build-web-release/web build/RigTheMap-itch.zip
```

Pass the folder containing `index.html`. The packager splits large data files
and checks itch.io's per-file and total extracted size limits.

### Browser multiplayer

Choose **Create Relay Lobby** or **Join with Code** in the Web build. Either a
browser or a desktop player can host the same lobby. The player's game still
runs the match. CanisRelay forwards packets between browser transports and
desktop UDP. The browser tries WebRTC first and falls back to secure WebSocket
if the WebRTC connection cannot be established.

Set `MatchDirector.webRelayAddress` in the startup scene to the HTTPS base URL
of the relay signaling endpoint. Canis posts to `/webrtc/offer` on that URL.
The default RigTheMap scene uses `https://ericwrogers.com`. Desktop builds use
`MatchDirector.relayAddress` and the separate UDP port. For local development,
enter `http://127.0.0.1:8080` as the browser's relay address and run CanisRelay
with local signaling enabled.

Keep the browser host's tab visible while running a match. Browsers can pause
the simulation loop in background tabs.

## Prefabs

Prefab instances retain a source link in the editor. **Rebuild All Prefabs In
Scene** now refreshes outer prefabs before recursively rebuilding nested prefab
instances, so nested UI and model prefabs are not overwritten by a stale parent
expansion.

## C# scripts in VS Code

Install the .NET 10 SDK and the Microsoft C# extension, then open this repository
folder in VS Code. The workspace loads [CanisTemplate.slnx](CanisTemplate.slnx).
C# files added under `project/assets/` can navigate directly to the Canis.Core
source. To run them in Canis, configure with `-DCANIS_ENABLE_CSHARP=ON` and
rebuild. Enable C# in the Release dialog or pass `-DCSHARP=ON` when packaging a
project with C# scripts.

## Create A Script

```bash
./scripts/create-game-script.sh Gameplay/MyScript
```

The default project opens `project/assets/scenes/default.scene`, which contains a camera, light, and cube models using the generic default assets.

Mark editable C++ fields and Signal actions with `CANIS_EDITOR_EXPORT` in the
script header. Native builds run `CanisScriptExports` to synchronize registration
code in matching `.cpp` files, including changes made outside the editor. These
are intentional edits to authored sources; review them before committing. Build
natively once after export changes before a web-only cross-build. Newly generated
scripts use combined `namespace A::B` syntax supported by the synchronizer.

## Input actions and entity values

The Input Actions editor edits `project_settings/input.canis`. Rebuild after changing action names or IDs to regenerate `InputActions.generated.hpp`. Gameplay starts enabled; enable the UI map when opening menus. Default glyph sheets cover English keyboards, Xbox, PlayStation, Switch, and Steam controllers.

```cpp
#include <InputActions.generated.hpp>
#include <Canis/InputManager.hpp>

auto& input = scene.GetInputManager();
auto jump = input.Action(InputAction::Jump);
// Select a controller with input.Action(InputAction::Jump, controllerIndex).
```

Steam Input is optional and disabled by default. Native builds can enable it with `-DCANIS_ENABLE_STEAM_INPUT=ON -DCANIS_STEAMWORKS_SDK=/path/to/sdk`. Generated Steam manifests are placed under the build directory's `game/generated/steam`; published controller configurations remain project-specific.

Project tags generate `Tags.generated.hpp` with stable numeric IDs. Add uppercase-leading tag names in Project Settings, then rebuild. Include `Canis/Components.hpp` when using built-in components. Store entity references as `Canis::Entity` values and check validity before access; their owning scene must still exist. Multiple different scripts live in an optional `ScriptComponent`, managed through Entity's script methods. See [entity API](docs/entities.md).

Tests are disabled by default to keep normal builds focused on the game and engine.
To build and run the engine and generator checks explicitly:

```bash
cmake --preset debug -DBUILD_TESTING=ON
cmake --build --preset debug -j24
ctest --test-dir build-debug --output-on-failure
```

To disable tests again, run `cmake --preset debug -DBUILD_TESTING=OFF`.
Existing build directories retain their cached setting; for a build configured
without presets, use `cmake -S . -B build -DBUILD_TESTING=OFF`.

Native GCC/Clang builds can enable AddressSanitizer and UndefinedBehaviorSanitizer with `-DCANIS_ENABLE_SANITIZERS=ON`.
