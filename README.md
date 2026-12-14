# CMatrix (native GNOME app)

The Matrix digital rain as a real desktop application: its own window, its
own application identity (`io.github.cvrl2.cmatrix`), no terminal involved.

The simulation is the curses-free core shared with the terminal frontend
(`src/cmatrix-core.c`, copied verbatim from the
[cmatrix-audit](https://github.com/CVRL2/cmatrix) remediation work — that
repo is the source of truth). The GTK4 frontend renders it 1:1 with the
terminal look: green ASCII rain on black, white heads, columns spaced two
cells apart.

## Run

    ./build.sh            # bin/cmatrix-gtk (fails on any gcc warning)
    ./bin/cmatrix-gtk     # q/Escape closes, p pauses, 0-9 sets the pace

The pace is floored at 2 (same session-wedge guard as the terminal app:
unbounded repaint is what wedged a desktop once). `-u N` does the same from
the CLI; `CMATRIX_SEED=N` pins the rain for reproducible captures.

## Install

    ./build.sh --deb      # packaging/cmatrix-gtk_0.1.0_arm64.deb
    sudo apt-get install ./packaging/cmatrix-gtk_0.1.0_arm64.deb

Or run the binary straight out of `bin/` — no install required on a system
with GTK4.

## Keys

| key | action |
|---|---|
| `q` / `Escape` | close |
| `p` | pause / resume |
| `0`–`9` | set pace (floored at 2) |
| `F11` | fullscreen (window default) |

## Tests

    cc -O2 -Wall -Isrc tests/test-glyphs.c src/glyphs.c -o bin/test-glyphs
    ./bin/test-glyphs

Pins the value→(glyph, color) contract against the terminal render loop.
License: GPL-3.0-or-later (same as the cmatrix audit work).
