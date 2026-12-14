/*
    glyphs.c — see glyphs.h for the contract. Every branch here mirrors one
    attron/addch arm of cmatrix.c's default-mode render loop; keep them in
    step if the terminal frontend ever changes.
*/
#include "glyphs.h"

cm_glyph cm_glyph_of(int val, bool is_head) {
    cm_glyph g;

    if (val == 0) {                     /* bright head renders '&' */
        g.ch = '&';
        g.color = CM_COLOR_WHITE;
        return g;
    }
    if (is_head) {                      /* dim head: the glyph itself, white */
        g.ch = (char) val;
        g.color = CM_COLOR_WHITE;
        return g;
    }
    if (val == 1) {                     /* segment marker renders '|' */
        g.ch = '|';
        g.color = CM_COLOR_GREEN;
        return g;
    }
    /* -1, ' ' and plain glyphs all render as themselves in green; a space
       is invisible by definition, so the caller may skip painting it. */
    g.ch = (val == -1) ? ' ' : (char) val;
    g.color = CM_COLOR_GREEN;
    return g;
}
