#ifndef __WLR_ATHRTN_PLYGN_CLPPR__
#define __WLR_ATHRTN_PLYGN_CLPPR__

// First: gcc 2.7.2 fails if _DoubleLinkedListNode is defined before it
#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/genericPolygonClipper/_VertexNode2D.h"
#include "java/util/ArrayList.h"
#include "vsdk/toolkit/environment/geometry/surface/polygon/Polygon2D.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/genericPolygonClipper/PolygonTopologicalMerger.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/genericPolygonClipper/_CircularDoubleLinkedList.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/genericPolygonClipper/_DoubleLinkedListNode.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/genericPolygonClipper/_Polygon2DContourWA.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/genericPolygonClipper/_Polygon2DWA.h"
class WeilerAthertonPolygonClipper {
private:
    // Flag of the nodes which are cuts of an edge, and not vertices of the
    // operand (the flags 0x01 and 0x02 are the ones of the traversals).
    enum { INSERTED_CUT = 0x04 };
    _Polygon2DWA* clipPolyWA;
    _Polygon2DWA* subjectPolyWA;
    BOOLEAN coincidentPoints[4];
    PolygonTopologicalMerger topologicalMerger;
    // True when the last traversal had to be abandoned (see
    // `isLastClipAbandoned`).
    BOOLEAN lastClipAbandoned;

    void makeCut(
        _Polygon2DContourWA* p2DContClip, _Polygon2DContourWA* p2DContSubj,
        _DoubleLinkedListNode<_VertexNode2D>* dllnVertNodePrevC, _DoubleLinkedListNode<_VertexNode2D>* dllnVertNodeC,
        _DoubleLinkedListNode<_VertexNode2D>* dllnVertNodePrevS, _DoubleLinkedListNode<_VertexNode2D>* dllnVertNodeS,
        _VertexNode2D& nodeIntersecS,
        ArrayList<_DoubleLinkedListNode<_VertexNode2D>*>& intersecVertListOut,
        ArrayList<_DoubleLinkedListNode<_VertexNode2D>*>& intersecVertListIn);

    void cutAtFirstPoints(
        _Polygon2DContourWA* p2DContClip, _Polygon2DContourWA* p2DContSubj,
        _DoubleLinkedListNode<_VertexNode2D>* dllnVertNodePrevC, _DoubleLinkedListNode<_VertexNode2D>* dllnVertNodeC,
        _DoubleLinkedListNode<_VertexNode2D>* dllnVertNodePrevS, _DoubleLinkedListNode<_VertexNode2D>* dllnVertNodeS,
        _VertexNode2D& nodeIntersecS,
        ArrayList<_DoubleLinkedListNode<_VertexNode2D>*>& intersecVertListOut,
        ArrayList<_DoubleLinkedListNode<_VertexNode2D>*>& intersecVertListIn);

    void updatePolygonsAndListsWithCuts(
        _Polygon2DContourWA* p2DContClip, _Polygon2DContourWA* p2DContSubj,
        _DoubleLinkedListNode<_VertexNode2D>* dllnVertNodePrevC, _DoubleLinkedListNode<_VertexNode2D>* dllnVertNodeC,
        _DoubleLinkedListNode<_VertexNode2D>* dllnVertNodePrevS, _DoubleLinkedListNode<_VertexNode2D>* dllnVertNodeS,
        _VertexNode2D& nodeIntersecS, BOOLEAN cutOutOfSubject,
        ArrayList<_DoubleLinkedListNode<_VertexNode2D>*>& intersecVertListOut,
        ArrayList<_DoubleLinkedListNode<_VertexNode2D>*>& intersecVertListIn);

    void classifyHolesAndContours(_Polygon2DWA* polygon);
    signed char isPointInPolygon2D(const _VertexNode2D& point, _CircularDoubleLinkedList<_VertexNode2D>& polygon);
    BOOLEAN isPointNearSegment(const _VertexNode2D& point, const _VertexNode2D& a, const _VertexNode2D& b);
    BOOLEAN isPointNearContour(const _VertexNode2D& point, _CircularDoubleLinkedList<_VertexNode2D>& polygon);
    BOOLEAN areCoincident(const _VertexNode2D& a, const _VertexNode2D& b);
    BOOLEAN isEdgeInside(const _VertexNode2D& contact, const _VertexNode2D& end, const _VertexNode2D& before, const _VertexNode2D& after);
    BOOLEAN areOverlapped(const _VertexNode2D& contact, const _VertexNode2D& a, const _VertexNode2D& b);
    BOOLEAN isContourInside(_CircularDoubleLinkedList<_VertexNode2D>& contour, _CircularDoubleLinkedList<_VertexNode2D>& other, BOOLEAN insideWhenOver);
    double crossProduct2D(const _VertexNode2D& a1, const _VertexNode2D& a2, const _VertexNode2D& b1, const _VertexNode2D& b2);
    static _DoubleLinkedListNode<_VertexNode2D>* previousVertex(_DoubleLinkedListNode<_VertexNode2D>* dllnNode);
    static _DoubleLinkedListNode<_VertexNode2D>* nextVertex(_DoubleLinkedListNode<_VertexNode2D>* dllnNode);
    _DoubleLinkedListNode<_VertexNode2D>* insertCut(
        _CircularDoubleLinkedList<_VertexNode2D>& linkedList,
        _DoubleLinkedListNode<_VertexNode2D>* dllnVertNode, _DoubleLinkedListNode<_VertexNode2D>* dllnVertNodeNext,
        const _VertexNode2D& nodeIntersec);
    BOOLEAN intersecLineLine2D(
        const _VertexNode2D& inP0, const _VertexNode2D& inP1, const _VertexNode2D& inP2, const _VertexNode2D& inP3,
        _VertexNode2D& outPIntersec, BOOLEAN outCoincidentPoints[4]);

    static void resetOutputPolygon(Polygon2D* polygon);
    static void appendNonEmptyContours(const Polygon2D* source, Polygon2D* target);
    static BOOLEAN hasAnyVertex(const Polygon2D* polygon);
    static long int countVertexNodes(_Polygon2DWA* polygon);

public:
    WeilerAthertonPolygonClipper();
    ~WeilerAthertonPolygonClipper();
    void unionPolygons(Polygon2D* polygonA, Polygon2D* polygonB, Polygon2D* unionPolyOut);
    void clipPolygons(Polygon2D* clipPoly, Polygon2D* subjectPoly, Polygon2D* innerPolyOut, Polygon2D* outerPolyOut);
    /**
     * @return true if a traversal of the last call to {@code clipPolygons}
     * was caught in a cycle and abandoned, so its output is not complete.
     * This is only possible with degenerate contacts between the contours.
     */
    BOOLEAN isLastClipAbandoned();
    _Polygon2DWA* getClipPolyWA();
    _Polygon2DWA* getSubjectPolyWA();
};

#endif
