#ifndef __VSDK_WAD_LUMP__
#define __VSDK_WAD_LUMP__

#include "java/lang/String.h"

/**
An entry of the directory of a WAD file: the name of a lump and where its
bytes are in the file.
*/
class WadLump
{
  private:
    // Up to 8 characters, without the null characters of the file
    String name;
    // Bytes from the start of the file
    long position;
    long size;

  public:
    // Only used by ArrayList
    WadLump();
    WadLump(const String &inName, long inPosition, long inSize);

    const String &getName() const;
    long getPosition() const;
    long getSize() const;
};

inline WadLump::WadLump()
    : name(), position(0), size(0)
{
}

inline WadLump::WadLump(const String &inName, long inPosition, long inSize)
    : name(inName), position(inPosition), size(inSize)
{
}

inline const String &WadLump::getName() const
{
    return name;
}

inline long WadLump::getPosition() const
{
    return position;
}

inline long WadLump::getSize() const
{
    return size;
}

#endif
