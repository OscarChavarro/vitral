#ifndef __VSDK_DOOM_TEST_WADS__
#define __VSDK_DOOM_TEST_WADS__

#include "java/lang/String.h"

/**
The WAD files that the tests read, in the folder etc/wad of the repository, where the user copies them: VITRAL does
not distribute any. They are doom.wad, the IWAD of The Ultimate Doom, and doomShareware.wad, freedoom1.wad of
Freedoom (https://freedoom.github.io/) renamed. A test that does not find its WAD file is skipped, with a message
that says where to copy it.
*/
class DoomTestWads
{
  public:
    static String folder();
    static String pathOf(const char *fileName);
    static String notFound(const char *fileName);
};

/**
The folder of the WAD files of the tests, etc/wad of the repository
*/
inline String DoomTestWads::folder()
{
    String wads(VITRAL_REPOSITORY_ROOT);

    wads += "/etc/wad";
    return wads;
}

/**
The path of a WAD file of the tests
*/
inline String DoomTestWads::pathOf(const char *fileName)
{
    // C++ port note: one String temporary per statement (gcc 2.7.2)
    String path = folder();

    path += "/";
    path += fileName;
    return path;
}

/**
The message of a test skipped because its WAD file is not there
*/
inline String DoomTestWads::notFound(const char *fileName)
{
    String message = pathOf(fileName);

    message += " not found: copy your WAD files (doom.wad of The Ultimate Doom; doomShareware.wad, ";
    message += "which is freedoom1.wad of Freedoom) to the folder ";
    message += folder();
    message += " to run this test";
    return message;
}

#endif
