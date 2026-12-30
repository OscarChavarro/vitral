#ifndef __INCRMNTL_SGMNT_INSRTR__
#define __INCRMNTL_SGMNT_INSRTR__

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector2Dd.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/monotoneDecomposition/_TriangulationSegment.h"
/**
Step 3.1.1 of [SEID1991].3: adds a segment to T(S) and Q(S).
*/
class _IncrementalSegmentInserter {
  public:
    static int addSegment(int segmentIndex);

  private:
    static void normalizeSegmentForInsertion(_TriangulationSegment &segment, BOOLEAN &isSwapped);
    static void updateLowerNeighbourLinksAfterSplit(int splitTrapIndex,
                                                    int originalUpperTrapIndex);
    static int splitTrapezoidAtEndpoint(int segmentIndex, _TriangulationSegment &segment,
                                        BOOLEAN useFirstEndpoint);
    static int locateOrInsertEndpointTrapezoid(int segmentIndex, _TriangulationSegment &segment,
                                               BOOLEAN useFirstEndpoint,
                                               BOOLEAN endpointAlreadyInserted,
                                               BOOLEAN &wasEndpointInserted);
    static BOOLEAN inserted(int segmentIndex, int whichPoint);
    static int mergeTrapezoids(int segmentIndex, int tfirst, int tlast,
                               int side);
};

#endif
