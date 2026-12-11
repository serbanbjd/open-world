# Medieval Open World POC (Unreal Engine 5)

A small, original proof-of-concept medieval open world, built entirely in C++. There are no
content assets to download: the whole valley is generated from code when you press Play, using
only the engine's built-in basic shapes.

## What's in it

- **A 2.4 km x 2.4 km valley** with low-poly procedural terrain (grass, dirt roads, sandy shores,
  rock and snowy peaks), a lake, and a ring of mountains closing off the map.
- **Eldmoor village**: about 18 timber-framed houses around a square with a well and market stalls.
- **A hilltop castle** to the north-east: curtain walls with battlements, corner towers, a gatehouse
  with a working portcullis, and a central keep.
- **Old ruins** to the south-east, plus forests, bushes and rocks.
- **A third-person knight** with walk, sprint and jump.
- **NPCs**: an elder who gives the quest, villagers who wander the square and gossip, and a castle guard.
- **Interaction**: chests with gold (a few hidden in the wilds, marked by stone posts with a gold ball),
  the gate lever, and the quest relic.
- **A short quest**: talk to Elder Maren, open the castle gate, take the Sunstone from the courtyard,
  bring it back for a reward.
- **Day/night cycle** with sun, moon, sky atmosphere, real-time sky light, fog and Lumen.
- **A HUD** showing gold, time of day, facing, the current objective with distance and direction,
  interaction prompts and messages.

## Controls

| Action | Keyboard / mouse | Gamepad |
| --- | --- | --- |
| Move | W A S D | Left stick |
| Look | Mouse | Right stick |
| Jump | Space | A / Cross |
| Sprint | Left Shift (hold) | Left stick click |
| Interact | E | X / Square |
| Fast-forward time | T (hold) | |

## Requirements

- Unreal Engine **5.8** (from the Epic Games Launcher). Earlier 5.x versions should also work: right-click
  `MedievalPOC.uproject` and choose *Switch Unreal Engine version*.
- **macOS**: Xcode. **Windows**: Visual Studio 2022 with the "Game development with C++" workload.

## Build and run

1. Clone this repository.
2. Build the editor target, either way:
   - Double-click `MedievalPOC.uproject` and answer **Yes** when asked to rebuild the missing modules, or
   - run `./build_mac.sh` (macOS) or `build_win.bat` (Windows). Set `UE_ROOT` if your engine is not in
     the default install location.
3. Open `MedievalPOC.uproject`. The editor opens the empty engine map `/Engine/Maps/Entry`.
4. Press **Play**. The first launch compiles shaders, which can take a few minutes; after that,
   generating the world takes a few seconds.

You can also play from any empty level of your own (File > New Level > Empty Level): the project's
default game mode, `MedievalGameMode`, builds the world and spawns the player wherever it runs.

## How it is put together

All code is in `Source/MedievalPOC/`.

| File | What it does |
| --- | --- |
| `MedievalWorldLayout` | The map in one place: the height function (Perlin noise, hills, lake, mountains, flattened settlements), positions of the village, castle, lake and ruins, the road, and which surface each terrain triangle gets. |
| `MedievalWorldGenerator` | Builds everything: terrain chunks (procedural mesh with collision), water, boundary walls, houses, castle, ruins, trees, rocks, and spawns the gameplay actors. Buildings and nature are instanced meshes batched by shape and colour, so draw calls stay low. |
| `MedievalGameMode` | Spawns the generator and the sky when the game starts and places the player in the village. |
| `MedievalCharacter` | Third-person character, Enhanced Input set up in code (no input assets), interaction focus, gold, quest state and messages. |
| `MedievalHUD` | Canvas HUD. |
| `MedievalSky` | Sun, moon, sky atmosphere, sky light and fog with the day/night cycle. |
| `MedievalInteractable` | Base class for anything you can use with E. |
| `MedievalNPC`, `TreasureChest`, `CastleGate` (gate + lever), `RelicPickup` | The interactable actors. |
| `MedievalAssets` | Loads the engine's basic shapes and makes flat-colour materials from `BasicShapeMaterial`; the colour palette. |

To change the world, edit the constants in `MedievalWorldLayout.cpp` (positions, heights, noise) or the
`Seed`, `TreeCount`, `BushCount` and `RockCount` properties on `AMedievalWorldGenerator`.

## Known limitations (it's a POC)

- Everything is a blockout made of basic shapes; houses and the keep can't be entered.
- The character is a static-mesh blockout without animation.
- NPCs wander by simple steering, without navigation or avoidance.
- The terrain is a procedural mesh, not a Landscape, so it has no foliage painting or layer blending.
- No saving, combat or inventory beyond gold and the quest item.

## Suggested next steps

1. Swap the blockout character for a skeletal mesh with an animation blueprint.
2. Replace the procedural terrain with a Landscape (export the height function to a heightmap) and use PCG for foliage.
3. Replace blockout buildings with modular medieval meshes, keeping the same layout code.
4. Add a nav mesh and AI controllers for NPCs, then combat and a simple inventory.
