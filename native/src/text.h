/* Icons in the game's lines of text: "[action] Drive ..." and every other string with a control in it. */
#ifndef TEXT_H
#define TEXT_H

#include "resolve.h"

/* Hook the game's text. 0 with *why set when this build's text code was not found or could not be hooked. */
int text_install(const TextCode* code, const char** why);

/* The icons to draw from now on; NULL to leave the game's own glyphs in new text. */
void text_set_icons(const InputState* in, IconMode mode);

#endif
