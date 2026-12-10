# Notice

This package is an unofficial port of **Vampire Blaze** to the Datafrog SF3500. It is a fan project, not made, checked or
endorsed by the game's makers. It is free and must not be sold.

* **The game is not in this package.** Vampire Blaze is free on Steam (app 4434310; developer and publisher
  listed as dhr-Lab / dHR研, released 24 March 2026); its own credits read "RED式 DraculaGame Project
  2005~2007". Its files belong to its makers. The port runs the player's own copy, which the player copies
  from their Steam install into `gamedata/`; no game file is included, changed or written to.
* **The cache** (`gamedata/cache`, made on the player's card by the first run) holds the player's own pictures in
  a decoded, packed form for faster loading. It is made from the player's copy, stays on their card, and is not part
  of this package.
* **`vampireblaze.mipsel`** is a new engine written for this port from the behaviour of ZG-Engine 1.6 and
  2.6 as seen in the game's data. No code from ZG-Engine or its editor is in it. MIT licence
  (`licenses/port-mit.txt`).
* **Words of the game that are in this package.** The game keeps its words inside its pictures, so the port paints
  them anew, in the player's language, over the pictures as they are loaded (the player's files are not changed).
  To do that the program, and the word files `lang/ui.*.txt` (`ui.en.txt` lists them all in English), hold text that
  belongs to or follows the game, and this notice says exactly what, so it can be judged:
  * the game's own short English titles: the stage names, the credits' role lines, and the words of its menus,
    HUD, stage-clear and game-over screens;
  * the tutorial: the game's English tutorial is hard to read, so the port re-words it. The wording is the port's
    own, but it follows the original's boxes in order and says the same things (functional instructions). The small
    button, candle and gauge pictures in it are taken from the game's own picture at that moment, in memory;
  * the message the game's files still hold that says the trial version ends there, which the port translates from
    the Japanese.
  The translations into the other languages are the port's own unofficial drafts, not checked by native speakers.
  None of this is game artwork, sound or level data. If the game's makers ask for any of it to be removed or kept
  apart from the package, it will be.
* **Built in:** stb_image (public domain or MIT), dr_mp3 (public domain or MIT-0), the font8x8 basic table
  (public domain). The letters of the port's menus and the tutorial are pictures rendered from Noto Sans CJK
  Bold and Noto Sans Bold (SIL Open Font License 1.1) and DejaVu Sans / Serif Condensed Bold (the DejaVu
  fonts licence). Texts are in `licenses/`.
* The display, audio and gamepad glue is derived from TreeFrogUI's pico286 SF3000 patch and picoarch's
  SF3000 code.
* The box art, if present, is fan art by the port author, made for this port and used only to identify the game.
  The scene on the label is hand-drawn by the port author. The floppy disk it sits on is the Ports Collection's base
  box art (by Maheshivara). The title lettering was redrawn to match the game's title logo, with the help of AI
  tools; no picture from the game is in it. The artwork of the game itself remains its makers'.
* This software is provided as-is, without warranty of any kind. Use at your own risk.
