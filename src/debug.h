/* Development aids. Everything between #ifdef VB_DEBUG and #endif is for whoever works on the port, and is left
 * out of a release: build with -DVB_RELEASE (./build.sh sf3500 release). That removes
 *   - the gameplay trace and the hit log in the log file, the script tracing and the VB_* test variables,
 *   - the key history and the state dump (and its row in the hidden menu),
 *   - the "scene=" setting in system.ini.
 * The hidden debug menu itself (Invulnerable, Weapon, Stage, Go to that stage) is part of the release: it is
 * unlocked while the game runs by a key combination on the title menu (see unlock in main.c) and is locked
 * again every time the game starts. */
#ifndef DEBUG_H
#define DEBUG_H

#ifndef VB_RELEASE
#define VB_DEBUG 1
#endif

#endif
