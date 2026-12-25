#ifndef __SEGMENT_TABLE_BUILDER__
#define __SEGMENT_TABLE_BUILDER__

class _SegmentTableBuilder {
  public:
    /// BORROW: `verticesRef`, `contourSizesRef`: valid during the call; never deleted here.
    static int prepareSegments(double *verticesRef, int numberOfVertices,
                               int *contourSizesRef, int numberOfContours);
};

#endif
