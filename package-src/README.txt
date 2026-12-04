Vampire Blaze for the Datafrog SF3500
=====================================

An unofficial port of "Vampire Blaze", the free Windows platform game (originally from the Japanese doujin
scene; on Steam as "VampireBlaze", free to play, by dhr-Lab / dHR研, released 24 March 2026). The game's own
credits read: RED式 DraculaGame Project (2005~2007). It is a classic Castlevania-style action game with two
playable characters, seven stages and six extra ones.

The original is a Windows program on ZG-Engine. This port is a new engine that runs the game's own files.
It is not made or endorsed by the game's makers.

THIS PACKAGE DOES NOT CONTAIN THE GAME. You bring your own copy: the game is free on Steam.


GETTING THE GAME'S FILES  (once, on a PC)
-----------------------------------------
 1. In Steam, add "Vampire Blaze" (app 4434310, free) to your library and install it.
 2. Right-click it > Manage > Browse local files. In the folder that opens there is a folder named
    "vampireblaze" with scene.scn, BMP, MUSIC, ST00 ... in it (about 57 MB).
 3. Copy that whole "vampireblaze" folder into the port's  gamedata  folder on the card, so that this exists:
        roms/ports/vampireblaze/gamedata/vampireblaze/scene.scn
    (The port looks for scene.scn anywhere below gamedata.)
The port was made for Steam build 22208563 (March 2026). Other builds may not run; if the files are missing or
not recognised, the game says so on the screen and tells you where to put them.


INSTALL
-------
Unpack the download into the card's roms/ports/ folder. It holds "Vampire Blaze.sh", the "vampireblaze" folder
and the box art in .res. Add the game's files as above, then start Vampire Blaze from the Ports list.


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
  CONFIG       the game's own key settings (the port's buttons are fixed)
  TUTORIAL     the game's tutorial, in English (the port has re-worded it so that it reads well)
  EXIT GAME    back to the front-end


THE OPTIONS MENU  (SELECT)
--------------------------
  How to play     three pages of controls, weapons and tips
  Music volume    left / right
  Effects volume  left / right
  Speed counter   shows or hides the "FPS" line of the game's HUD. It shows the speed the game really runs at
                  (60 when all is well), not a fixed number.


SAVES, SETTINGS AND LOGS
------------------------
  gamedata/gdata1.dat   the game's saved progress
  gamedata/system.ini   volumes and the speed counter
  log.txt               what the port printed on its last run, ending with an exit code; the one before is
                        log.prev.txt. Send both if you report a problem.


GOOD TO KNOW
------------
  * The port draws 30 pictures a second and runs the game at its original speed (two game steps a picture).
  * The first load of a stage takes a couple of seconds.
  * The tutorial's text is pictures in the original, in an English that is hard to follow. The port draws its
    own wording over it when the game loads (src/tutorial_text.c); nothing in your game files is changed.
  * Everything the port changes is done in memory while it runs; your copy of the game is never written to.


LICENCE AND CREDITS
-------------------
See NOTICE.md and the licenses folder. The port's program is MIT licensed; the game is not part of it.
