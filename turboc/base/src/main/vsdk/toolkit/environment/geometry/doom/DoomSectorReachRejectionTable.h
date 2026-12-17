#ifndef __DOOM_SECTOR_REACH_REJ_TABLE__
#define __DOOM_SECTOR_REACH_REJ_TABLE__

#include "java/util/ArrayList.txx"

/**
The REJECT lump: one bit for each ordered pair of sectors, a matrix of N x N
bits for the N sectors of a map, whose row is the sector where a monster is
(from) and whose column the sector of its target (to). A set bit rejects the
reach: the engine does not even check the line of sight from one sector to
the other (P_CheckSight), so the monster does not see its target there; a
clear bit leaves the decision to that check. The bit of the pair (from, to)
is the bit number from * sectorCount + to, counted from the lowest bit of
the first byte.

The bytes are kept as read. Some maps have a shorter lump than their sectors
need: `covers` tells whether a pair has its bit in the lump, and the engine
decides what the missing bits are.
*/
class DoomSectorReachRejectionTable
{
  private:
    long sectorCount;
    ArrayList<unsigned char> bytes;

  public:
    DoomSectorReachRejectionTable();

    DoomSectorReachRejectionTable(long inSectorCount, const ArrayList<unsigned char> &inBytes);

    long getSectorCount() const;
    const ArrayList<unsigned char> &getBytes() const;
    long getNeededBytes() const;
    BOOLEAN covers(long from, long to) const;
    BOOLEAN isRejected(long from, long to) const;
};

inline DoomSectorReachRejectionTable::DoomSectorReachRejectionTable()
    : sectorCount(), bytes()
{
}

inline DoomSectorReachRejectionTable::DoomSectorReachRejectionTable(long inSectorCount,
                                                                    const ArrayList<unsigned char> &inBytes)
    : sectorCount(inSectorCount), bytes(inBytes)
{
}

inline long DoomSectorReachRejectionTable::getSectorCount() const
{
    return sectorCount;
}

inline const ArrayList<unsigned char> &DoomSectorReachRejectionTable::getBytes() const
{
    return bytes;
}

/**
The number of bytes that all the pairs of sectors need
*/
inline long DoomSectorReachRejectionTable::getNeededBytes() const
{
    return (sectorCount * sectorCount + 7) / 8;
}

inline BOOLEAN DoomSectorReachRejectionTable::covers(long from, long to) const
{
    return (from * sectorCount + to) / 8 < bytes.size();
}

inline BOOLEAN DoomSectorReachRejectionTable::isRejected(long from, long to) const
{
    const long pair = from * sectorCount + to;
    return (bytes.get(pair / 8) & (1 << (pair % 8))) != 0;
}

#endif
