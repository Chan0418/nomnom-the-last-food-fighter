# Nomnom: The Last Food Fighter

**Nomnom: The Last Food Fighter** is a 2D platformer written in C++17 for Windows. Play as Nomnom, learn four food powers from Chichi, and take on Lord Malatang through a tutorial and two levels.

## Features

| Food | Abilities |
| --- | --- |
| Fries | Kick through breakable blocks and place platforms |
| Tomyam | Launch fireballs and cross fire and lava safely |
| Popcorn | Double jump and dash |
| Energy Bar | Move faster, dash, operate switches and levers, and cross electric traps safely |

- **Campaign:** An intro video, a tutorial, and two levels with enemies, traps, and moving platforms.
- **Health and recovery:** Hazards cost a life and return Nomnom to recent safe ground or a checkpoint.
- **HUD:** Hearts, the current food, and ability prompts that reflect your key bindings.
- **Progress:** Checkpoints and level finishes autosave. Continue resumes saved progress, and results show your time and personal best for the level. New Game keeps your best times.

## Controls

| Action | Default |
| --- | --- |
| Move | `A` / `D` |
| Jump / double jump in Popcorn form | `Space` |
| Crouch | `S` |
| Interact | `I` |
| Kick | `J` |
| Place a platform or fire a fireball | `K` |
| Dash | `L` |
| Open the food menu and choose a food | Hold `Left Shift` and use `W` / `A` / `S` / `D` |
| Pause | `Esc` |
| Skip the intro | `Esc` or the green **Next** button |
| Fullscreen | `F11` or `Alt+Enter` |
| Manual save / restore | `H` / `B` |

Gameplay bindings can be changed in Settings. The game stores them with autosaves and best times under `%LOCALAPPDATA%\NomnomTheLastFoodFighter`.

## Requirements

- Windows x64
- Visual Studio with **Desktop development with C++** and a Windows SDK for building
- CMake 3.20 or later for building

## Build and run

To build from source, run these commands from the project root in a Visual Studio Developer PowerShell.

```powershell
cmake -S . -B build -A x64
cmake --build build --config Release
.\bin\Release\Nomnom.exe
```

You can also open the folder as a CMake project in Visual Studio. Keep the executable inside the project so it can find `assets/`.

## Project structure

```text
NomnomTheLastFoodFighter/
├── assets/                   # Sprites, backgrounds, fonts, audio, and intro video
├── src/
│   ├── app/                  # Window, main loop, save data, and shared game data
│   ├── assets/               # Resource paths, images, and bitmap fonts
│   ├── audio/                # Music and sound effects
│   ├── gameplay/             # Movement, collision, level rules, and enemy behavior
│   │   └── levels/           # Tutorial, Level 1, and Level 2
│   ├── input/                # Keyboard and mouse input
│   ├── render/               # Drawing, HUD, and screen layouts
│   │   └── screens/          # Intro, menus, and results
│   └── main.cpp              # Windows entry point
├── .gitignore
├── CMakeLists.txt
├── COPYRIGHT.txt
└── README.md
```

Player movement, jumps, dashes, kicks, and fireballs are in `src/gameplay/playerGameplay.cpp`. Enemy attacks and contact damage are in `src/gameplay/enemyGameplay.cpp`, and trap damage and elemental immunities are in `src/gameplay/hazards.cpp`. The level files define object placements and when the levels run these gameplay checks.

## Required assets

The package includes the 334 assets used by the C++ game. Keep their paths under `assets/` intact. The intro uses `nomnomintro.mp4`, the main menu uses `main menu.wav`, and both numbered levels use `level 1.wav`. The tutorial uses `Towball - Towball's Crossing/16 7pm _ Towball's Crossing.mp3`.

## Asset credits and licensing

License terms apply to the individual assets. See [COPYRIGHT.txt](COPYRIGHT.txt) for the project notice.

- **Dinosaur sprites** by Arks, [@ArksDigital](https://twitter.com/ArksDigital). CC BY 4.0. The game uses the original Arks sprites with minor adjustments by **Chan0418**. [Dino Character Sprites](https://arks.itch.io/dino-characters) · [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/)
- **Main-menu, tutorial, and level music** by Towball, from Towball’s Crossing under CC BY 4.0. The locally renamed files are `main menu.wav` and `level 1.wav`. [Towball’s Crossing](https://towball.itch.io/towballs-crossing) · [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/)
- **UI buttons** by Kicked-in-Teeth. CC BY-SA as listed by the creator. [UI Buttons](https://kicked-in-teeth.itch.io/button-ui)
- **16×16 emotes** by Tomcat94. CC0. [16×16 Emotes](https://gdevelop.io/asset-store/free/16x16-emotes-16x16-emotes-by-tomcat94)
- **Spell effects** by Ppeldo. CC0. [Pixel Art Spell Magic FX](https://gdevelop.io/asset-store/free/pixel-art-spell-magic-fx-pixel-art-spell-magic-fx)
- **Animated traps** by David, distributed by Foozle. CC0. [Pixel Trap Pack](https://foozlecc.itch.io/trap-pack)
- **Heart UI and effects** by GrafxKid. CC0. [Mini FX, Items & UI](https://grafxkid.itch.io/mini-fx-items-ui)
- **Chichi and Bub** sprites by GrafxKid. CC0. [Sprite Pack 1](https://grafxkid.itch.io/sprite-pack-1)
- **Chomps** sprites by GrafxKid. CC0. [Sprite Pack 5](https://grafxkid.itch.io/sprite-pack-5)
- **Orchid Owl** sprites by GrafxKid. CC0. [Sprite Pack 4](https://grafxkid.itch.io/sprite-pack-4)
- **at01 pixel font** by GrafxKid. CC0. [at01 Pixel Font](https://grafxkid.itch.io/at01)
- **Parallax sky** by CraftPix / Free Game Assets. Free to use under the publisher’s file license. [Free Sky Backgrounds](https://free-game-assets.itch.io/free-sky-with-clouds-background-pixel-art-set) · [CraftPix file license](https://craftpix.net/file-licenses/)
- **Fire projectile reference** by BDragon1727. [Fire Pixel Bullet 16×16](https://bdragon1727.itch.io/fire-pixel-bullet-16x16)
- **Terrain and foliage** by Wishforge Games. CC BY 4.0. [Pixel Platformer](https://gdevelop.io/asset-store/free/pixel-platformer-pixel-platformer-pack) · [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/)
- **Spinning heart pickups** by Exuin. The four `Heart_Spinning_*.png` frames are separate from the heart HUD art. CC0. [Spinning Items](https://gdevelop.io/asset-store/free/spinning-items-16x16-pixel-art-spinning-items)
- **Pixel Adventure terrain, traps, moving platform art, breakable block frames, and other sprites** by Pixel Frog. CC0. [Pixel Adventure asset listing](https://gdevelop.io/asset-store/free/pixel-adventure-pixel-adventure-pack) · [Original Pixel Adventure release](https://pixelfrog-assets.itch.io/pixel-adventure-1)
- **Not Jam Old Style 11 and Not Jam Third Dimension 15** by Not Jam. CC0. [Not Jam Font Pack](https://not-jam.itch.io/not-jam-font-pack)
- **Checkpoint 1, Coin 2, Damage 1, Jump 1, Powerup 1, and Switch 1** by JDSherbert. See the creator’s downloadable license for the pack terms. [Pixel Game Essentials SFX Pack](https://jdsherbert.itch.io/pixel-game-essentials-sfx-pack)
- **Whoosh Effect** by DRAGON-STUDIO and **Punch 2** by JakeEaton (Freesound), distributed on Pixabay. [Whoosh Effect](https://pixabay.com/sound-effects/film-special-effects-whoosh-effect-382717/) · [Punch 2](https://pixabay.com/sound-effects/film-special-effects-punch-2-37333/) · [Pixabay Content License](https://pixabay.com/service/license-summary/)
- **Intro video and its audio** were created by **Chan0418**. The bundled file is `nomnomintro.mp4`.
