/* Development aids. Everything between #ifdef VB_DEBUG and #endif is for testing and for whoever works on
 * the port, and is left out of a release: build with -DVB_RELEASE (cmake -DVB_RELEASE=ON). That removes
 *   - the stage chooser, the weapon row and the debug dump in the Options menu,
 *   - the "scene=" setting in system.ini,
 *   - the key history and the state dump. */
#ifndef DEBUG_H
#define DEBUG_H

#ifndef VB_RELEASE
#define VB_DEBUG 1
#endif

#endif
