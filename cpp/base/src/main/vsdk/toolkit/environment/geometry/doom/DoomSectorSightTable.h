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
    int sectorCount;
    java::ArrayList<unsigned char> bytes;

  public:
    DoomSectorSightTable();

    DoomSectorSightTable(int inSectorCount, const java::ArrayList<unsigned char> &inBytes);

    int getSectorCount() const;
    const java::ArrayList<unsigned char> &getBytes() const;
    int getNeededBytes() const;
    bool covers(int from, int to) const;
    bool isSightBlocked(int from, int to) const;
};

inline DoomSectorSightTable::DoomSectorSightTable()
    : sectorCount(), bytes()
{
}

inline DoomSectorSightTable::DoomSectorSightTable(int inSectorCount, const java::ArrayList<unsigned char> &inBytes)
    : sectorCount(inSectorCount), bytes(inBytes)
{
}

inline int DoomSectorSightTable::getSectorCount() const
{
    return sectorCount;
}

inline const java::ArrayList<unsigned char> &DoomSectorSightTable::getBytes() const
{
    return bytes;
}

/**
The number of bytes that all the pairs of sectors need
*/
inline int DoomSectorSightTable::getNeededBytes() const
{
    return (sectorCount * sectorCount + 7) / 8;
}

inline bool DoomSectorSightTable::covers(int from, int to) const
{
    return (from * sectorCount + to) / 8 < bytes.size();
}

inline bool DoomSectorSightTable::isSightBlocked(int from, int to) const
{
    const int pair = from * sectorCount + to;
    return (bytes.get(pair / 8) & (1 << (pair % 8))) != 0;
}

#endif
