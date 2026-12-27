/* Operating system of the connected host, for the keymap and C code. */
#pragma once

#define HOST_WIN 0
#define HOST_MAC 1
#define HOST_LIN 2
#define HOST_IOS 3  /* same shortcuts as macOS, its own name on the display */
#define HOST_AUTO 4 /* forget the assignment and detect again */
