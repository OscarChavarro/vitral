#ifndef __VSDK_WAD_DIRECTORY__
#define __VSDK_WAD_DIRECTORY__

#include "java/lang/String.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/io/geometry/doom/wad/WadLump.h"

/**
The directory of a WAD file, the archive of the games of the Doom engine: its
type and its lumps, in the order of the file.
*/
class WadDirectory
{
  private:
    // "IWAD" (the data of a game) or "PWAD" (a patch over it)
    String identification;
    ArrayList<WadLump> lumps;

  public:
    WadDirectory();
    WadDirectory(const String &inIdentification, const ArrayList<WadLump> &inLumps);

    const String &getIdentification() const;
    long getLumpCount() const;
    const WadLump &getLump(long index) const;

    /**
    The index of the last lump with the name, case ignored, as the games
    look for a lump: a later lump replaces an earlier one. -1 if none.
    */
    long findLump(const String &name) const;
};

inline WadDirectory::WadDirectory()
    : identification(), lumps()
{
}

inline WadDirectory::WadDirectory(const String &inIdentification, const ArrayList<WadLump> &inLumps)
    : identification(inIdentification), lumps(inLumps)
{
}

inline const String &WadDirectory::getIdentification() const
{
    return identification;
}

inline long WadDirectory::getLumpCount() const
{
    return ((long)(lumps.size()));
}

inline const WadLump &WadDirectory::getLump(long index) const
{
    return lumps.get(index);
}

#endif
