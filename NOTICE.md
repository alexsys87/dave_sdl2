# Notice

This is a native C11 + SDL2 port of **Dangerous Dave in the Haunted Mansion**
(Softdisk, 1991, developed by id Software). The game itself, its graphics, sounds,
levels and executable are the property of Softdisk / id Software. No rights in the
original game are claimed.

The port is based on the recovered Borland C++ 2.0 / TASM source published at
https://github.com/abedegno/dangerous-dave-haunted-mansion (GPL-2.0; build tools MIT).
That source builds on the id library released by Flat Rock Software under GPL-2.0
with Hovertank 3-D.

The `src/` files derived from that source remain under GPL-2.0 (see `LICENSE`).
Embedded game data in `src/generated/assets.c` is included only so the built
executable is self-contained; it is not relicensed.
