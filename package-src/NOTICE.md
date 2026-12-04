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
* **The tutorial wording** is the port's own: it is drawn in place of the game's tutorial pictures while the
  game runs (the small button, candle and gauge pictures in it are taken from the game's own picture at
  that moment, in memory). Nothing of it is stored outside the program.
* **The translations** (`lang/ui.*.txt`) are the port's own unofficial drafts, written for this port and not
  checked by native speakers. They contain no text from the game's files except the names of the game's own menu
  words and the tutorial's meaning, which they re-word.
* **Built in:** stb_image (public domain or MIT), dr_mp3 (public domain or MIT-0), the font8x8 basic table
  (public domain). The letters of the port's menus and the tutorial are pictures rendered from Noto Sans CJK
  Bold and Noto Sans Bold (SIL Open Font License 1.1) and DejaVu Sans / Serif Condensed Bold (the DejaVu
  fonts licence). Texts are in `licenses/`.
* The display, audio and gamepad glue is derived from TreeFrogUI's pico286 SF3000 patch and picoarch's
  SF3000 code.
* The box art, if present, was supplied by the port author and is used only to identify the game.
* This software is provided as-is, without warranty of any kind. Use at your own risk.
