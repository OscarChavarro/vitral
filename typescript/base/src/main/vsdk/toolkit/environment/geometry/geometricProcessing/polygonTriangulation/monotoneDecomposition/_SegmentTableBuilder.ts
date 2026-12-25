import { _Construct } from "./_Construct.js";
export class _SegmentTableBuilder {
    private constructor() {}
    /// BORROW: `verticesRef`, `sizesRef`: valid during the call
    public static prepareSegments(
        verticesRef: ArrayLike<number>,
        count: number,
        sizesRef: ArrayLike<number>,
        contours: number,
    ): number {
        _Construct.prepareStorage(count);
        let index = 1;
        for (let contour = 0; contour < contours; contour++) {
            const first = index,
                last = first + sizesRef[contour]! - 1;
            for (; index <= last; index++) {
                /// BORROW: result of `_Construct.segmentAt`; valid in this function
                const segmentRef = _Construct.segmentAt(index);
                segmentRef.getStartPoint().setX(verticesRef[2 * (index - 1)]!);
                segmentRef.getStartPoint().setY(verticesRef[2 * (index - 1) + 1]!);
                segmentRef.setNextSegmentIndex(index === last ? first : index + 1);
                segmentRef.setPreviousSegmentIndex(index === first ? last : index - 1);
                _Construct
                    .segmentAt(index === first ? last : index - 1)
                    .getEndPoint()
                    .set(segmentRef.getStartPoint());
                segmentRef.setInserted(false);
            }
        }
        return index - 1;
    }
}
