# TireSmoke

Colored tire smoke for Forza Horizon 2 on PC (Azimuth), set for each car you own.

- **Tire Smoke Kit:** a garage upgrade under Upgrades > Custom upgrade > Tires and Rims (1,500 CR). A new kit starts with pink smoke.
- **Tire Smoke Color:** with the kit fitted, Garage > Designs and Paints > Paint Car gets a new tile. Choose all wheels, the front or rear pair, or a single one, so each wheel can have its own smoke color, then pick any color from the game's own palette, Color Fine Tune included. For normal smoke, pick the crossed-out swatch under Manufacturer Colors, or go back to the Stock part. Your color is kept for when you refit the kit.
- **Drivatars:** half of them, picked at random, get tire smoke in a random color.

Only tire smoke changes. Dust, dirt and grass keep their own look.

![Kit](screenshots/kit.png)
![Paint](screenshots/paint.png)
![Color](screenshots/color.png)

## Install

Download `TireSmoke-<version>.zip` from [Releases](https://github.com/qiangqiang101/FH2-TireSmoke/releases) and extract it into the Azimuth folder, next to `azimuth.exe`. It has the mod (`fh2-mods\TireSmoke.dll`) and the FH2 Mod Platform 2.10.0 it needs (`DWrite.dll`). If you already have a newer platform, keep your own `DWrite.dll`.

## Settings

Both are in Pause > MODS > YOUR MODS > TireSmoke:

- **Colored Tire Smoke:** turns all colored smoke on or off.
- **Drivatars with Colored Smoke:** the chance in percent. Changes count for Drivatars you meet from then on.

`fh2-mods\TireSmoke.ini` also has `[Upgrade] Price`, and `Color`, the color a new kit starts with. Restart the game after changing those.

The kit and color of each car are saved in `data\titles\1A96545B\TireSmoke\<player>\TireSmokeGarage.json`, next to your saves. The game's save only records that you bought the kit.

## Good to know

- **All Wheels**, **Front Wheels** and **Rear Wheels** set all their wheels to the color you pick, also when they had different ones. The palette starts at the left wheel's color (the front left's for All Wheels).
- Wheels only smoke when they spin or slide. In a rear-wheel drive car you mostly see the rear wheels' colors.
- **Locked tunes** (downloaded from other players): Custom upgrade opens without removing the tune and lists only the parts mods add.
- **Locked designs:** Paint Car opens without erasing the design and shows only Tire Smoke Color, plus any tiles other mods add. The design can't be changed or saved from there and stays locked. This works once the car has the Tire Smoke Kit; without it, the game asks to erase the design as usual. Apply Decals always asks.
- On a car without a locked design, the game may ask you to save your paint after you use Color Fine Tune. The smoke color is saved either way.
- The mod uses part number 49 in the game's upgrade list. NitroSystem (47) and Underglow (48) can be installed with it.

## Languages

The mod follows the game's language. It's translated into Brazilian Portuguese, British English, Czech, Dutch, French, German, Hungarian, Italian, Japanese, Korean, Polish, Russian, Spanish (Spain and Mexico) and Traditional Chinese. Menu names are the ones the game shows, which are English in a few places (all of Czech and Hungarian, and Tyres and Rims in Korean and Dutch).

The translations haven't been checked by native speakers, so corrections are welcome. Each language is a PO file in [`l10n`](l10n/); the platform's [translating guide](fh2-mod-platform/docs/translating.md) explains how to edit one and try it in the game without building the mod. After changing English text or a translation, run these from the repo's folder and build again:

```
python fh2-mod-platform/tools/l10n/extract.py --domain TireSmoke src
python fh2-mod-platform/tools/l10n/po2inc.py src/tiresmoke_l10n.inc tiresmoke_translations l10n/*.po
python tools/check_fonts.py "<game>/Mount/media/ui/Fonts.zip"
```

The last one lists characters the game's fonts don't have, which would show as boxes, and texts that are too long. The Japanese, Korean and Chinese fonts only have some characters. The main font also has boxes instead of some Czech and Hungarian letters and the Russian ё, so Czech is written without accents, Hungarian with ö and ü, and Russian with е, as in the game's own text.

## Build

```
git submodule update --init --recursive
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_TOOLCHAIN_FILE=fh2-mod-platform/cmake/mingw-w64-x86_64.cmake
cmake --build build
```

The icons are made from `icons/kit_smoke.png` and `icons/paint_smoke.png` by `tools/draw_icons.py` and packed by `tools/gen_icons.py --prefix tiresmoke` (both need Pillow and NumPy).

## Credits

- **Trinculo54:** the FH2 Mod Platform, whose way of showing the game's own message box the wheel choice uses (MIT).
- **Levilente:** NitroSystem II, whose method for adding a garage upgrade this mod uses (MIT), by way of Underglow.
- **suderek:** [FH2-PimpMyBulbs](https://github.com/suderek22/FH2-PimpMyBulbs), which worked out how the Paint Car menu and its palette can be extended.
