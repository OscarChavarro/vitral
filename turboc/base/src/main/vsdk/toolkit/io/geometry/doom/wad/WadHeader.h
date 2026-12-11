#ifndef __VSDK_WAD_HEADER__
#define __VSDK_WAD_HEADER__

#include "java/lang/String.h"

/**
The header of a WAD file: its type, how many lumps its directory has and
where the directory is in the file.
*/
class WadHeader
{
  private:
    // "IWAD" (the data of a game) or "PWAD" (a patch over it)
    String identification;
    long lumpCount;
    // Bytes from the start of the file
    long directoryPosition;

  public:
    WadHeader();
    WadHeader(const String &inIdentification, long inLumpCount, long inDirectoryPosition);

    const String &getIdentification() const;
    long getLumpCount() const;
    long getDirectoryPosition() const;
};

inline WadHeader::WadHeader()
    : identification(), lumpCount(0), directoryPosition(0)
{
}

inline WadHeader::WadHeader(const String &inIdentification, long inLumpCount, long inDirectoryPosition)
    : identification(inIdentification), lumpCount(inLumpCount), directoryPosition(inDirectoryPosition)
{
}

inline const String &WadHeader::getIdentification() const
{
    return identification;
}

inline long WadHeader::getLumpCount() const
{
    return lumpCount;
}

inline long WadHeader::getDirectoryPosition() const
{
    return directoryPosition;
}

#endif
