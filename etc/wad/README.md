# WAD files

VITRAL does not distribute any WAD file (the data of the games of the Doom engine). Copy yours to this folder:

- `doom.wad`: the IWAD of The Ultimate Doom (or of Doom 1.9).
- `doomShareware.wad`: `freedoom1.wad` of Freedoom (<https://freedoom.github.io/>), renamed.

The C++ tests of the worlds of the Doom engine (`cpp/base/src/test/vsdk/toolkit/**/doom/`) read them from here, and
each test skips, with a message, when its WAD file is missing. `cpp/testsuite/OpenGL4Examples/DoomExample` shows
`etc/wad/doom.wad` when it is run without a WAD file.

The WAD files of this folder are ignored by git (`.gitignore`): never commit them.
