Vampire Blaze for the Datafrog SF3500
=====================================

An unofficial, fan-made port of "Vampire Blaze", the free Windows platform game (originally from the Japanese doujin
scene; on Steam as "VampireBlaze", free to play, by dhr-Lab / dHR研, released 24 March 2026). The game's own
credits read: RED式 DraculaGame Project (2005~2007). It is a classic Castlevania-style action game with two
playable characters, seven stages and six extra ones.

The original is a Windows program on ZG-Engine. This port is a new engine that runs the game's own files.
It is a fan project, not made, checked or endorsed by the game's makers.

THIS PACKAGE DOES NOT CONTAIN THE GAME. You bring your own copy: the game is free on Steam.


GETTING THE GAME'S FILES  (once, on a PC)
-----------------------------------------
Either way, what you need is the game's "vampireblaze" folder: the one with scene.scn, BMP, MUSIC, ST00 ... in
it (about 57 MB). It goes into the port's gamedata folder on the card. There are two ways to get it.

  A. From a normal Steam install
     1. In Steam, add "Vampire Blaze" (app 4434310, free) to your library and install it.
     2. Right-click it > Manage > Browse local files. In the folder that opens, find the folder named
        "vampireblaze" (Windows: ...\steamapps\common\vampireblaze\vampireblaze; Linux:
        ~/.steam/steam/steamapps/common/vampireblaze/vampireblaze).
     3. Copy that whole folder into the port's gamedata folder.

  B. With SteamCMD (no game launch, no Windows needed)
     This downloads exactly the files of the build the port was made for (Steam build 22208563, March 2026):
         steamcmd +login <your Steam name> +download_depot 4434310 4434311 4239424815744169789 +quit
     (4434310 is the app, 4434311 its only depot, the long number the build's manifest.) SteamCMD says where it
     put the files: a folder like  steamapps/content/app_4434310/depot_4434311  . Copy what is in it (the
     "vampireblaze" folder, or the whole depot folder) into the port's gamedata folder.
     If a login with your account is refused for this free game, an anonymous login (+login anonymous) may do.

In both cases, afterwards this must exist on the card:
        roms/ports/vampireblaze/gamedata/vampireblaze/scene.scn
(The folder itself goes in gamedata, not its contents and not an extra folder around it.)

The port was made for Steam build 22208563 (manifest 4239424815744169789). A newer build of the game is tried but
is untested, and may not run; SteamCMD with the manifest above always fetches the tested build. If the files are
missing, or are not a Steam release of the game, the port says so on the screen and tells you where to put them.


INSTALL
-------
Unpack the download into the card's roms/ports/ folder. It holds "Vampire Blaze.sh", the "vampireblaze" folder
and the box art in .res. Put the game's files into its gamedata folder as above (do this once), then start
Vampire Blaze from the Ports list.


CONTROLS
--------
  D-pad               move; Down: crouch; Up alone at the foot of stairs: climb
  A                   jump
  B                   attack
  X or Y              guard (dodge, with the right weapon)
  START               pause
  SELECT              the port's Options menu (volume, speed counter, how to play)
  SELECT + START      quit to the front-end

  In every menu and prompt of the game, A, B or START chooses.
  On the stage-clear screen, hold A or B to speed it up (the score still builds up in front of you).
  Take a weapon panel: JUMP + ATTACK together, while it is being taken, keeps the weapon you have.


THE TITLE MENU
--------------
  GAME START   pick your character (Assassin or Vampire Hunter), then stage 1
  CONTINUE     choose a stage you have reached, and a weapon
  CONFIG       KEYCONFIG and GALLERY (the game's own; the port's buttons are fixed), the difficulty, and the
               port's LANGUAGE line under them: Left / Right changes the language at once
  TUTORIAL     the game's tutorial (the port has re-worded it so that it reads well, and it speaks your language)
  EXIT GAME    back to the front-end


THE OPTIONS MENU  (SELECT)
--------------------------
  How to play     three pages of controls, weapons and tips
  Music volume    left / right
  Effects volume  left / right
  Language        left / right, as in CONFIG on the title menu (see LANGUAGES)
  Speed counter   shows or hides the "FPS" line of the game's HUD. It shows the speed the game really runs at
                  (60 when all is well), not a fixed number.


LANGUAGES
---------
English, Japanese, German, Spanish, French, Italian, Polish, Portuguese (Brazil), Russian, Turkish and
Simplified Chinese. Choose with the LANGUAGE line of CONFIG on the title menu (or in the Options menu); it is
remembered (language= in gamedata/system.ini).
What changes: every word of the game. The port's own screens, the title menu, CONFIG, the pause panel, the
whole tutorial, the HUD labels, the stage names, the stage-clear screen, game over and the "trial version ends here" message screen that is still in the game's files,
player select, stage select, the key-config and gallery screens and the credits' roles. The game keeps its words in
its pictures, so the port paints the new words over them as each picture is loaded (your files are not changed).
What stays: the names in the credits, and the button names Joy1..Joy4, Shift, Z, X, C on the key-config screen.
The translations are unofficial drafts that no native speaker has checked. Every word is in a plain text file,
lang/ui.<code>.txt (UTF-8, "id=text", "|" starts a new line), which you can correct or translate afresh; the
file ui.en.txt lists them all. Characters the program's font does not have are not drawn.


SAVES, SETTINGS AND LOGS
------------------------
  gamedata/gdata1.dat   the game's saved progress
  gamedata/system.ini   volumes, the speed counter and the language
  gamedata/cache/       the pictures of your copy of the game, made ready by the first run (see below). It can
                        be deleted at any time; it is made again the next time.
  log.txt               what the port printed on its last run, ending with an exit code; the one before is
                        log.prev.txt. Send both if you report a problem.


THE FIRST RUN
-------------
The first time the port starts with your game files (and again if they change), it shows "Getting the game
ready" and a progress bar for about a minute. It decodes every picture of your copy once and keeps them, in a
packed form, in gamedata/cache, so that stages then load several times faster. Your own game files are not
changed. Select + Start skips it (stages then just load slower, and it asks again next time).


GOOD TO KNOW
------------
  * The port draws 30 pictures a second and runs the game at its original speed (two game steps a picture).
  * Once the cache exists a stage loads in well under a second.
  * The tutorial's text is pictures in the original, in an English that is hard to follow. The port draws its
    own wording over it when the game loads (src/tutorial_text.c); nothing in your game files is changed.
  * Everything the port changes is done in memory while it runs; your copy of the game is never written to.


LICENCE AND CREDITS
-------------------
See NOTICE.md and the licenses folder. The port's program is MIT licensed; the game is not part of it.
