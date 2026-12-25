package vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.monotoneDecomposition;

public final class _SegmentTableBuilder {
    private _SegmentTableBuilder() {}

    /// BORROW: `verticesRef`, `contourSizesRef`: valid during the call.
    public static int prepareSegments(double[] verticesRef, int numberOfVertices, int[] contourSizesRef, int numberOfContours) {
        _Construct.prepareStorage(numberOfVertices);

        int i = 1;
        for (int contourCount = 0; contourCount < numberOfContours; contourCount++) {
            int numPoints = contourSizesRef[contourCount];
            int first = i;
            int last = first + numPoints - 1;
            for (int j = 0; j < numPoints; j++, i++) {
                _Construct.segmentAt(i).getStartPoint().setX(verticesRef[2 * (i - 1)]);
                _Construct.segmentAt(i).getStartPoint().setY(verticesRef[2 * (i - 1) + 1]);
                if (i == last) {
                    _Construct.segmentAt(i).setNextSegmentIndex(first);
                    _Construct.segmentAt(i).setPreviousSegmentIndex(i - 1);
                    _Construct.segmentAt(i - 1).getEndPoint().set(_Construct.segmentAt(i).getStartPoint());
                }
                else if (i == first) {
                    _Construct.segmentAt(i).setNextSegmentIndex(i + 1);
                    _Construct.segmentAt(i).setPreviousSegmentIndex(last);
                    _Construct.segmentAt(last).getEndPoint().set(_Construct.segmentAt(i).getStartPoint());
                }
                else {
                    _Construct.segmentAt(i).setPreviousSegmentIndex(i - 1);
                    _Construct.segmentAt(i).setNextSegmentIndex(i + 1);
                    _Construct.segmentAt(i - 1).getEndPoint().set(_Construct.segmentAt(i).getStartPoint());
                }
                _Construct.segmentAt(i).setInserted(false);
            }
        }
        return i - 1;
    }
}
