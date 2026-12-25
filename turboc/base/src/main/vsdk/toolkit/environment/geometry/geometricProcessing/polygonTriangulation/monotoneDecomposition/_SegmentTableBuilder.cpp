#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/monotoneDecomposition/_Construct.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/monotoneDecomposition/_SegmentTableBuilder.h"
int _SegmentTableBuilder::prepareSegments(double *verticesRef,
                                          int numberOfVertices,
                                          int *contourSizesRef,
                                          int numberOfContours) {
    int contourCount;
    int i;
    int j;
    int numPoints;
    int first;
    int last;

    _Construct::prepareStorage(numberOfVertices);

    for (contourCount = 0, i = 1; contourCount < numberOfContours;
         contourCount++) {
        numPoints = contourSizesRef[contourCount];
        first = i;
        last = first + numPoints - 1;
        for (j = 0; j < numPoints; j++, i++) {
            _Construct::segmentAt(i).getStartPoint().setX(verticesRef[2 * (i - 1)]);
            _Construct::segmentAt(i).getStartPoint().setY(verticesRef[2 * (i - 1) + 1]);
            if (i == last) {
                _Construct::segmentAt(i).setNextSegmentIndex(first);
                _Construct::segmentAt(i).setPreviousSegmentIndex(i - 1);
                _Construct::segmentAt(i - 1).setEndPoint(_Construct::segmentAt(i).getStartPoint());
            } else if (i == first) {
                    _Construct::segmentAt(i).setNextSegmentIndex(i + 1);
                    _Construct::segmentAt(i).setPreviousSegmentIndex(last);
                    _Construct::segmentAt(last).setEndPoint(_Construct::segmentAt(i).getStartPoint());
            } else {
                    _Construct::segmentAt(i).setPreviousSegmentIndex(i - 1);
                    _Construct::segmentAt(i).setNextSegmentIndex(i + 1);
                    _Construct::segmentAt(i - 1).setEndPoint(_Construct::segmentAt(i).getStartPoint());
            }
            _Construct::segmentAt(i).setInserted(FALSE);
        }
    }

    return i - 1;
}
