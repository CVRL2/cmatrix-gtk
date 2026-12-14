// test-glyphs.c — pin the value→(char,color) contract of the GTK frontend.
// Every case mirrors one arm of cmatrix.c's default-mode render loop.
#include <stdio.h>
#include "glyphs.h"

static int failures = 0;
#define CHECK(cond, msg) do { \
    if (cond) printf("PASS %s\n", msg); \
    else { printf("FAIL %s\n", msg); failures++; } \
} while (0)

int main(void) {
    cm_glyph g;

    g = cm_glyph_of(-1, false);
    CHECK(g.ch == ' ' && g.color == CM_COLOR_GREEN, "val -1 -> blank green");

    g = cm_glyph_of(' ', false);
    CHECK(g.ch == ' ' && g.color == CM_COLOR_GREEN, "val ' ' -> blank green");

    g = cm_glyph_of(0, false);
    CHECK(g.ch == '&' && g.color == CM_COLOR_WHITE, "val 0 -> '&' white");

    g = cm_glyph_of(1, false);
    CHECK(g.ch == '|' && g.color == CM_COLOR_GREEN, "val 1 -> '|' green");

    g = cm_glyph_of('A', true);
    CHECK(g.ch == 'A' && g.color == CM_COLOR_WHITE, "is_head glyph -> white");

    g = cm_glyph_of('A', false);
    CHECK(g.ch == 'A' && g.color == CM_COLOR_GREEN, "plain glyph -> green");

    g = cm_glyph_of('z', true);
    CHECK(g.ch == 'z' && g.color == CM_COLOR_WHITE, "is_head spans the range");

    printf("----\n%d failure(s)\n", failures);
    return failures ? 1 : 0;
}
