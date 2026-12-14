/*
    cmatrix-core.h

    P2/C1: pure simulation core for cmatrix. This header is deliberately
    curses-free — the core must never see curses.h, LINES or COLS, so it can
    be unit-tested without a terminal (tests/test-core.c links only
    cmatrix-core.c). The cmatrix typedef moves here so both translation
    units share one definition.

    Storage stays in cmatrix.c's globals (matrix, length, spaces, updates);
    the core only ever touches it through the pointers in cm_state.
*/

#ifndef CMATRIX_CORE_H
#define CMATRIX_CORE_H

#include <stdbool.h>

/* Matrix typedef */
typedef struct cmatrix {
    int val;
    bool is_head;
} cmatrix;

/* View of cmatrix.c's storage. rows/cols mirror LINES/COLS at the time the
   pointers were taken; cm_state_init may repoint the pointers on resize. */
typedef struct {
    cmatrix **matrix;
    int *length;  /* Length of cols in each line */
    int *spaces;  /* Spaces left to fill */
    int *updates; /* Update speed per column */
    int rows;
    int cols;
} cm_state;

/* Lifted from var_init: (re)allocate the matrix and column arrays for
   rows x cols. Re-entrant — frees previous allocations first, so a resize
   can call it again with new dimensions. Consumes the same rand() calls,
   in the same order, as the original var_init. */
void cm_state_init(cm_state *s, int rows, int cols);

/* One simulation step for column j, lifted verbatim from the per-column
   bodies in cmatrix.c's main loop (oldstyle / newstyle). The guard
   `count > updates[j] || asynch == 0`, and pause, are checked here exactly
   as they were inline. The rand() call order inside each body is
   load-bearing: G4 compares pty captures byte-for-byte against p1. */
void cm_step_column(cm_state *s, int j, int oldstyle, int asynch, int count,
                    int pause, int randmin, int randnum, int highnum);

#endif /* CMATRIX_CORE_H */
