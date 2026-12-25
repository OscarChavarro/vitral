#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/monotoneDecomposition/_Construct.h"
int _TriangulationTrapezoidQueryNode::locateEndpoint(Vector2Dd *queryPointRef,
                                                     Vector2Dd *otherPointRef) {
    /// BORROW: `leftChildRef`, `rightChildRef`, this object; valid in this function; never deleted
    /// here.
    _TriangulationTrapezoidQueryNode *nodeRef = this;

    while (nodeRef->queryNodeType != T_SINK) {
        /// BORROW: parameter `queryPointRef`, parameter `otherPointRef`; valid in this function;
        /// never deleted here.
        Vector2Dd *pointRef = queryPointRef;
        BOOLEAN isRight;
        if (nodeRef->queryNodeType == T_Y) {
            if (_Construct::equalTo(queryPointRef, &nodeRef->splitPoint))
                pointRef = otherPointRef;
            isRight = _Construct::greaterThan(pointRef, &nodeRef->splitPoint);
        } else {
            /// BORROW: `segmentAt`; valid in this function; never deleted here.
            _TriangulationSegment *keyRef = &_Construct::segmentAt(nodeRef->segmentIndex);
            if (_Construct::equalTo(queryPointRef, &keyRef->getStartPoint()) ||
                _Construct::equalTo(queryPointRef, &keyRef->getEndPoint()))
                pointRef = otherPointRef;
            isRight = !_Construct::isLeftOf(nodeRef->segmentIndex, pointRef);
        }
        nodeRef = isRight ? nodeRef->rightChildRef : nodeRef->leftChildRef;
    }
    return nodeRef->trapezoidIndex;
}
