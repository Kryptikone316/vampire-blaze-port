# Vampire Blaze for the Datafrog SF3500

An unofficial, fan-made port of **Vampire Blaze** (free to play on Steam, app 4434310, by dhr-Lab / dHR研) to the
Datafrog SF3500 handheld (32-bit little-endian MIPS, TreeFrogUI). It is not made, approved or endorsed by the game's
makers.

**This repository holds no game files.** The port is a new engine, written from how the game's data behaves; you bring
your own copy of the game (copy the `vampireblaze` folder from a Steam install, or fetch it with SteamCMD). See
`package-src/README.txt` for the player's instructions and `package-src/PUT-GAME-FILES-HERE.txt` for the exact steps.

## What it does
- Reads the original game's data folder as it is (nothing is modified; a first-run picture cache is made next to it).
- Plays all stages with both characters, with handheld controls, an Options menu (volumes, speed counter, language,
  how-to-play) and a stage-clear fast-forward.
- Eleven languages. The game keeps its words inside its pictures, so the port paints the chosen language over them as
  each picture loads (`src/langpic.c`, `src/langsheets.c`); the port's own words are in `lang/ui.<code>.txt`. The
  translations are unofficial drafts that no native speaker has checked: corrections are welcome (edit the file for
  your language; `lang/ui.en.txt` lists every word).

## Building
```
./build.sh              # PC build (build-host/), SDL-free headless-capable host platform in src/host
./build.sh sf3500       # handheld build with development aids (needs the Codescape MIPS toolchain: SF3500_TC=...)
./build.sh sf3500 release   # the build that is given out
./package.sh [boxart.png]   # dist/vampire-blaze-sf3500-v1.0.0.zip (refuses to pack game files)
```
`tools/` holds the test and analysis programs used while writing the engine (they read a game folder you supply).
`docs/ENGINE-NOTES.md` describes the data formats and how the engine runs them.

## Licence
MIT for the port's own code (`LICENSE`). Third-party parts and the fonts are listed in `package-src/NOTICE.md` and
`licenses/`. The display, audio and gamepad glue under `src/sf3500/` derives from TreeFrogUI's pico286 SF3000 patch and
picoarch's SF3000 code.
