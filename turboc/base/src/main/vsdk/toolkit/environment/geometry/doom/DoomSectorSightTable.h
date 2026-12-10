#ifndef __DOOM_SECTOR_SIGHT_TABLE__
#define __DOOM_SECTOR_SIGHT_TABLE__

#include "java/util/ArrayList.txx"

/**
The REJECT lump: one bit for each ordered pair of sectors, set when no line
of sight joins them. The bit of the pair (from, to) is the bit number
from * sectorCount + to, counted from the lowest bit of the first byte.

The bytes are kept as read. Some maps have a shorter lump than their sectors
need: `covers` tells whether a pair has its bit in the lump, and the engine
decides what the missing bits are.
*/
class DoomSectorSightTable
{
  private:
    long sectorCount;
    ArrayList<unsigned char> bytes;

  public:
    DoomSectorSightTable();

    DoomSectorSightTable(long inSectorCount, const ArrayList<unsigned char> &inBytes);

    long getSectorCount() const;
    const ArrayList<unsigned char> &getBytes() const;
    long getNeededBytes() const;
    BOOLEAN covers(long from, long to) const;
    BOOLEAN isSightBlocked(long from, long to) const;
};

inline DoomSectorSightTable::DoomSectorSightTable()
    : sectorCount(), bytes()
{
}

inline DoomSectorSightTable::DoomSectorSightTable(long inSectorCount, const ArrayList<unsigned char> &inBytes)
    : sectorCount(inSectorCount), bytes(inBytes)
{
}

inline long DoomSectorSightTable::getSectorCount() const
{
    return sectorCount;
}

inline const ArrayList<unsigned char> &DoomSectorSightTable::getBytes() const
{
    return bytes;
}

/**
The number of bytes that all the pairs of sectors need
*/
inline long DoomSectorSightTable::getNeededBytes() const
{
    return (sectorCount * sectorCount + 7) / 8;
}

inline BOOLEAN DoomSectorSightTable::covers(long from, long to) const
{
    return (from * sectorCount + to) / 8 < bytes.size();
}

inline BOOLEAN DoomSectorSightTable::isSightBlocked(long from, long to) const
{
    const long pair = from * sectorCount + to;
    return (bytes.get(pair / 8) & (1 << (pair % 8))) != 0;
}

#endif
