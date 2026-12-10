# WAD files

VITRAL does not distribute any WAD file (the data of the games of the Doom engine). Copy yours to this folder:

- `doom.wad`: the IWAD of The Ultimate Doom (or of Doom 1.9).
- `doomShareware.wad`: `freedoom1.wad` of Freedoom (<https://freedoom.github.io/>), renamed.

The tests of the worlds of the Doom engine of every port (`cpp`, `java` and `turboc` under
`base/src/test/vsdk/toolkit/**/doom/`, `typescript` under `base/src/test` and `fs/src/test`) read them from here, and
each test skips, with a message, when its WAD file is missing. The examples `cpp/testsuite/OpenGL4Examples/DoomExample`,
`java/testsuite/Jogl4Examples/DoomExample` and `turboc/testsuite/OpenGL1Examples/DoomExample` show `etc/wad/doom.wad`
when they are run without a WAD file; the TypeScript one (`WebGLExamples/DoomExample`) asks for the URL of a WAD file.

The WAD files of this folder are ignored by git (`.gitignore`): never commit them.
