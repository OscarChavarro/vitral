#ifndef __DOOM_BSP_LEAF__
#define __DOOM_BSP_LEAF__

/**
A record of the SSECTORS lump: a convex leaf of the BSP, bounded by
consecutive line segments of the SEGS lump.
*/
class DoomBspLeaf
{
  private:
    long lineSegmentCount;
    long firstLineSegment;

  public:
    // Only used by ArrayList
    DoomBspLeaf();

    DoomBspLeaf(long inLineSegmentCount, long inFirstLineSegment);

    long getLineSegmentCount() const;
    long getFirstLineSegment() const;
};

inline DoomBspLeaf::DoomBspLeaf()
    : lineSegmentCount(), firstLineSegment()
{
}

inline DoomBspLeaf::DoomBspLeaf(long inLineSegmentCount, long inFirstLineSegment)
    : lineSegmentCount(inLineSegmentCount), firstLineSegment(inFirstLineSegment)
{
}

inline long DoomBspLeaf::getLineSegmentCount() const
{
    return lineSegmentCount;
}

/**
Index in DoomMap::getLineSegments()
*/
inline long DoomBspLeaf::getFirstLineSegment() const
{
    return firstLineSegment;
}

#endif
