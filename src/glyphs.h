/*
    glyphs.h — pure value→(char, color) mapping for the GTK frontend.

    The terminal frontend's render loop (cmatrix.c, default mode) maps core
    cell values to glyphs and colors; this is that mapping as a pure function
    so tests/test-glyphs.c can pin it without GTK or a terminal.

    Contract (upstream render semantics, bold=0, non-rainbow):
      val == -1            -> ' '  green  (unseen cell)
      val == ' '           -> ' '  green  (space marker)
      val == 0             -> '&'  white  (bright head)
      val == 1             -> '|'  green  (segment marker)
      is_head              -> char(val) white
      otherwise            -> char(val) green
*/
#ifndef CMATRIX_GTK_GLYPHS_H
#define CMATRIX_GTK_GLYPHS_H

#include <stdbool.h>

typedef enum { CM_COLOR_GREEN = 0, CM_COLOR_WHITE = 1 } cm_color;

typedef struct {
    char ch;
    cm_color color;
} cm_glyph;

cm_glyph cm_glyph_of(int val, bool is_head);

#endif
