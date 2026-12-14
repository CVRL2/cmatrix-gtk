/*
    cmatrix-core.c — copied VERBATIM from the cmatrix-audit repo
    (~/.zcode/workspace/default/cmatrix-audit/src/tree-patched/, commit
    602a3c1, 2026-12-13). That repo is the source of truth: the terminal
    frontend and this GTK frontend both link this one simulation core.
    Changes belong there first, then get copied here.
*/

#include <stdlib.h>

#include "cmatrix-core.h"

/* var_init allocated through nmalloc/c_die; the core is curses-free, so an
   exhausted heap just exits — there is no way to keep simulating. */
static void *cm_malloc(size_t howmuch) {
    void *r = malloc(howmuch);

    if (r == NULL) {
        exit(1);
    }

    return r;
}

/* Initialize the matrix and column arrays. Parametrized rows/cols instead
   of LINES/COLS so the core never reads the curses globals and a resize
   can re-run it against fresh dimensions. */
void cm_state_init(cm_state *s, int rows, int cols) {
    int i, j;

    /* The step function reads dimensions from the state, so init owns this
       invariant — cmatrix.c's wrapper happens to set it too, but the core
       must not depend on the caller remembering (caught by test-core). */
    s->rows = rows;
    s->cols = cols;

    if (s->matrix != NULL) {
        free(s->matrix[0]);
        free(s->matrix);
    }

    s->matrix = cm_malloc(sizeof(cmatrix *) * (rows + 1));
    s->matrix[0] = cm_malloc(sizeof(cmatrix) * (rows + 1) * cols);
    for (i = 1; i <= rows; i++) {
        s->matrix[i] = s->matrix[i - 1] + cols;
    }

    if (s->length != NULL) {
        free(s->length);
    }
    s->length = cm_malloc(cols * sizeof(int));

    if (s->spaces != NULL) {
        free(s->spaces);
    }
    s->spaces = cm_malloc(cols * sizeof(int));

    if (s->updates != NULL) {
        free(s->updates);
    }
    s->updates = cm_malloc(cols * sizeof(int));

    /* Make the matrix */
    for (i = 0; i <= rows; i++) {
        for (j = 0; j <= cols - 1; j += 2) {
            s->matrix[i][j].val = -1;
        }
    }

    for (j = 0; j <= cols - 1; j += 2) {
        /* Set up spaces[] array of how many spaces to skip */
        s->spaces[j] = (int) rand() % rows + 1;

        /* And length of the stream */
        s->length[j] = (int) rand() % (rows - 3) + 3;

        /* Sentinel value for creation of new objects */
        s->matrix[1][j].val = ' ';

        /* And set updates[] array for update speed. */
        s->updates[j] = (int) rand() % 3 + 1;
    }
}

/* One simulation step for column j. The bodies are copied unchanged from
   cmatrix.c's main loop; only the storage access went through cm_state.
   The count/updates/asynch/pause guard is the one that stood at the top of
   the per-column body — render (still in cmatrix.c) runs whether or not
   this guard fires, so it lives inside the step, not around the call. */
void cm_step_column(cm_state *s, int j, int oldstyle, int asynch, int count,
                    int pause, int randmin, int randnum, int highnum) {
    int i, y, z, random, firstcoldone = 0;

    if (!((count > s->updates[j] || asynch == 0) && pause == 0)) {
        return;
    }

    /* I dont like old-style scrolling, yuck */
    if (oldstyle) {
        for (i = s->rows - 1; i >= 1; i--) {
            s->matrix[i][j].val = s->matrix[i - 1][j].val;
        }
        random = (int) rand() % (randnum + 8) + randmin;

        if (s->matrix[1][j].val == 0) {
            s->matrix[0][j].val = 1;
        } else if (s->matrix[1][j].val == ' '
                   || s->matrix[1][j].val == -1) {
            if (s->spaces[j] > 0) {
                s->matrix[0][j].val = ' ';
                s->spaces[j]--;
            } else {

                /* Random number to determine whether head of next collumn
                   of chars has a white 'head' on it. */

                if (((int) rand() % 3) == 1) {
                    s->matrix[0][j].val = 0;
                } else {
                    s->matrix[0][j].val = (int) rand() % randnum + randmin;
                }
                s->spaces[j] = (int) rand() % s->rows + 1;
            }
        } else if (random > highnum && s->matrix[1][j].val != 1) {
            s->matrix[0][j].val = ' ';
        } else {
            s->matrix[0][j].val = (int) rand() % randnum + randmin;
        }

    } else { /* New style scrolling (default) */
        if (s->matrix[0][j].val == -1 && s->matrix[1][j].val == ' '
            && s->spaces[j] > 0) {
            s->matrix[0][j].val = -1;
            s->spaces[j]--;
        } else if (s->matrix[0][j].val == -1
            && s->matrix[1][j].val == ' ') {
            s->length[j] = (int) rand() % (s->rows - 3) + 3;
            s->matrix[0][j].val = (int) rand() % randnum + randmin;

            s->spaces[j] = (int) rand() % s->rows + 1;
        }
        i = 0;
        y = 0;
        firstcoldone = 0;
        while (i <= s->rows) {

            /* Skip over spaces */
            while (i <= s->rows && (s->matrix[i][j].val == ' ' ||
                   s->matrix[i][j].val == -1)) {
                i++;
            }

            if (i > s->rows) {
                break;
            }

            /* Go to the head of this collumn */
            z = i;
            y = 0;
            while (i <= s->rows && (s->matrix[i][j].val != ' ' &&
                   s->matrix[i][j].val != -1)) {
                s->matrix[i][j].is_head = false;
                i++;
                y++;
            }

            if (i > s->rows) {
                s->matrix[z][j].val = ' ';
                continue;
            }

            s->matrix[i][j].val = (int) rand() % randnum + randmin;
            s->matrix[i][j].is_head = true;

            /* If we're at the top of the collumn and it's reached its
               full length (about to start moving down), we do this
               to get it moving.  This is also how we keep segments not
               already growing from growing accidentally =>
             */
            if (y > s->length[j] || firstcoldone) {
                s->matrix[z][j].val = ' ';
                s->matrix[0][j].val = -1;
            }
            firstcoldone = 1;
            i++;
        }
    }
}
