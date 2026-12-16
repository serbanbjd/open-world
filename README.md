# Medieval Open World POC (Unreal Engine 5)

A small, original proof-of-concept medieval open world, built entirely in C++. There are no
content assets you have to download: the whole valley is generated from code when you press Play, using
only the engine's built-in basic shapes. Realistic animated characters are an optional import, see
[Realistic characters](#realistic-characters).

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

## Realistic characters

Without this step you play a knight made of basic shapes. With it, the player and the villagers become realistic
people with motion-matched animation from Epic's free **Game Animation Sample**. Those assets belong to Epic, so they
are not in this repository (`.gitignore` leaves them out) and everyone imports their own copy:

1. Get *Game Animation Sample* from Fab and create the project with Unreal Engine 5.9 (about 7 GB).
2. Build this project (see above) and close Unreal.
3. Run `Tools/import_characters.sh`. Pass the sample's folder if it is not in `~/Documents/Unreal Projects/GameAnimationSample`.
   It needs macOS. It copies about 3 GB, which takes no extra space when both folders are on the same APFS disk.

The script copies only what the characters need, then makes the sample's `SandboxCharacter_CMC` Blueprint a child of
`AMedievalCharacter`. That keeps the quest, gold, HUD and interaction code while the Blueprint does the movement. The
controls are the same, plus C to crouch and Left Ctrl to walk. Sprint is 7 m/s instead of 9.5 m/s, to match the animation.
The first start after importing is slow, because Unreal compiles shaders and builds the animation database.

Villagers find their way around houses and stalls with a navigation mesh that is built around the village when the game
starts. They turn to look at you when you come within 5 m. `Tools/make_cloth_material.py` makes the material that recolours
their modern clothes.

### MetaHumans

After that import, the hero, the elder, the guard and the villagers can be **MetaHumans**, each with their own face, hair
and build. They keep the sample's movement: a hidden sample character is animated and the MetaHuman copies it.

1. In the Epic Games Launcher, install *MetaHuman Creator Core Data* for Unreal Engine 5.9 (about 6 GB).
2. Close Unreal and run `Tools/create_metahumans.sh` (macOS). It takes about 10 minutes and 2 GB, and needs an Epic sign-in,
   because Epic's servers rig the faces. If it stops halfway, run it again and it continues.

`Tools/create_metahumans.py` lists who is based on which ready-made person, and `Tools/connect_metahumans.py` sets hair
colours. MetaHuman's free outfit is a T-shirt and shorts, so the game dyes those and adds sleeves, trousers and shoes with
`M_MedievalUnderclothes` (made by `Tools/make_underclothes_material.py`). These follow the body closely, so real medieval
clothes need a clothing pack. Without MetaHumans the game uses the sample's characters.

## How it is put together

All code is in `Source/MedievalPOC/`.

| File | What it does |
| --- | --- |
| `MedievalWorldLayout` | The map in one place: the height function (Perlin noise, hills, lake, mountains, flattened settlements), positions of the village, castle, lake and ruins, the road, and which surface each terrain triangle gets. |
| `MedievalWorldGenerator` | Builds everything: terrain chunks (procedural mesh with collision), water, boundary walls, houses, castle, ruins, trees, rocks, and spawns the gameplay actors. Buildings and nature are instanced meshes batched by shape and colour, so draw calls stay low. |
| `MedievalGameMode` | Spawns the generator and the sky when the game starts and places the player in the village. |
| `MedievalCharacter` | Third-person character, Enhanced Input set up in code (no input assets), interaction focus, gold, quest state and messages. |
| `MedievalHUD` | Canvas HUD. |
| `MedievalSky` | Sun, moon, sky atmosphere, volumetric clouds, sky light, height and volumetric fog, and the camera look (exposure, bloom, colour grade, Lumen quality) with the day/night cycle. |
| `MedievalInteractable` | Base class for anything you can use with E. |
| `MedievalNPC`, `TreasureChest`, `CastleGate` (gate + lever), `RelicPickup` | The interactable actors. |
| `MedievalAssets` | Loads the engine's basic shapes, the colour palette, and makes material instances of `M_MedievalSurface` with a roughness/variation look per colour (falls back to the engine's flat `BasicShapeMaterial`). |

`Content/Materials/M_MedievalSurface` is generated by `Tools/make_materials.py` (no textures: world-space noise
breaks up each colour and varies roughness). To rebuild it, enable the Python Editor Script Plugin and run the
script from Tools > Execute Python Script.

To check the look without playing, run the game with `-TimeOfDay=17.3 -ViewYaw=40 -ViewPitch=-4 -AutoScreenshot=45`:
it holds the clock and camera, saves a screenshot under `Saved/Screenshots` after 45 seconds and quits. `MedievalGameMode.h`
lists more options for checking movement and conversations, such as `-PressKeys=W+LeftShift` and `-VisitPerson=Maren`.
`-MeasureTo=/tmp/result.txt` writes the average frame rate to a file and quits; it also works in release builds, unless macOS
sandboxes the app.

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
