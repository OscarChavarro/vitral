#include <cmath>

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/genericPolygonClipper/WeilerAthertonPolygonClipper.h"
const double WeilerAthertonPolygonClipper::CONTACT_FRACTION = 0.0001;

static double clippingScale(const Polygon2D& a, const Polygon2D& b)
{
    bool found = false;
    double minX = 0, minY = 0, maxX = 0, maxY = 0;
    const Polygon2D* polygons[] = {&a, &b};
    for (int p = 0; p < 2; ++p) {
        for (long i = 0; i < polygons[p]->loops.size(); ++i) {
            const _Polygon2DContour* loop = polygons[p]->loops.get(i);
            for (long j = 0; j < loop->vertices.size(); ++j) {
                const Vertex2D& v = loop->vertices.get(j);
                if (!found) { minX = maxX = v.x; minY = maxY = v.y; found = true; }
                else {
                    if (v.x < minX) minX = v.x;
                    if (v.x > maxX) maxX = v.x;
                    if (v.y < minY) minY = v.y;
                    if (v.y > maxY) maxY = v.y;
                }
            }
        }
    }
    return std::sqrt((maxX - minX)*(maxX - minX) + (maxY - minY)*(maxY - minY));
}

WeilerAthertonPolygonClipper::WeilerAthertonPolygonClipper()
    : contactDistance(CONTACT_FRACTION), clipPolyWA(0), subjectPolyWA(0), lastClipAbandoned(false)
{
    coincidentPoints[0] = coincidentPoints[1] = coincidentPoints[2] = coincidentPoints[3] = false;
}

WeilerAthertonPolygonClipper::~WeilerAthertonPolygonClipper()
{
    if (clipPolyWA) delete clipPolyWA;
    if (subjectPolyWA) delete subjectPolyWA;
}

void WeilerAthertonPolygonClipper::unionPolygons(Polygon2D* polygonA, Polygon2D* polygonB, Polygon2D* unionPolyOut)
{
    if (!polygonA || !polygonB || !unionPolyOut) return;
    Polygon2D aMinusB;
    Polygon2D bMinusA;
    Polygon2D intersectionAB;
    Polygon2D temp;

    clipPolygons(polygonB, polygonA, &intersectionAB, &aMinusB);
    clipPolygons(polygonA, polygonB, &temp, &bMinusA);

    resetOutputPolygon(unionPolyOut);
    appendNonEmptyContours(&aMinusB, unionPolyOut);
    appendNonEmptyContours(&bMinusA, unionPolyOut);
    appendNonEmptyContours(&intersectionAB, unionPolyOut);
    topologicalMerger.mergeInPlace(unionPolyOut);
}

void WeilerAthertonPolygonClipper::clipPolygons(Polygon2D* clipPoly, Polygon2D* subjectPoly, Polygon2D* innerPolyOut, Polygon2D* outerPolyOut)
{
    if (!innerPolyOut || !outerPolyOut || !clipPoly || !subjectPoly) return;

    lastClipAbandoned = false;
    if (clipPolyWA) { delete clipPolyWA; clipPolyWA = 0; }
    if (subjectPolyWA) { delete subjectPolyWA; subjectPolyWA = 0; }
    const double scale = clippingScale(*clipPoly, *subjectPoly);
    contactDistance = CONTACT_FRACTION * scale;
    clipPolyWA = new _Polygon2DWA(*clipPoly, true, scale);
    subjectPolyWA = new _Polygon2DWA(*subjectPoly, true, scale);

    resetOutputPolygon(innerPolyOut);
    resetOutputPolygon(outerPolyOut);

    java::ArrayList<_DoubleLinkedListNode<_VertexNode2D>*> intersecVertListOut;
    java::ArrayList<_DoubleLinkedListNode<_VertexNode2D>*> intersecVertListIn;

    bool emptyInnerPolyOut = true;
    bool emptyOuterPolyOut = true;

    for (long int i = 0; i < clipPolyWA->loops.size(); ++i) {
        _Polygon2DContourWA* p2DContClip = clipPolyWA->loops.get(i);
        p2DContClip->isClipped = false;
        _DoubleLinkedListNode<_VertexNode2D>* firstC = p2DContClip->vertices.getHead();
        _DoubleLinkedListNode<_VertexNode2D>* dllnVertNodeC = firstC;
        if (p2DContClip->vertices.size() > 1) {
            long int guardC = 0;
            do {
                if (++guardC > 5000) {
                    lastClipAbandoned = true;
                    return;
                }
                _DoubleLinkedListNode<_VertexNode2D>* dllnVertNodePrevC = previousVertex(dllnVertNodeC);
                _VertexNode2D nodeC = dllnVertNodeC->data;
                _VertexNode2D nodePrevC = dllnVertNodePrevC->data;

                for (long int j = 0; j < subjectPolyWA->loops.size(); ++j) {
                    _Polygon2DContourWA* p2DContSubj = subjectPolyWA->loops.get(j);
                    if (p2DContSubj->vertices.size() > 1) {
                        // A cut before the head is the new head
                        _DoubleLinkedListNode<_VertexNode2D>* firstS = previousVertex(p2DContSubj->vertices.getHead());
                        _DoubleLinkedListNode<_VertexNode2D>* dllnVertNodeS = firstS;
                        long int guardS = 0;
                        do {
                            if (++guardS > 5000) {
                                lastClipAbandoned = true;
                                return;
                            }
                            _DoubleLinkedListNode<_VertexNode2D>* dllnVertNodePrevS = previousVertex(dllnVertNodeS);
                            _VertexNode2D nodeS = dllnVertNodeS->data;
                            _VertexNode2D nodePrevS = dllnVertNodePrevS->data;
                            _VertexNode2D nodeIntersecS;

                            if (intersecLineLine2D(nodePrevC, nodeC, nodePrevS, nodeS, nodeIntersecS, coincidentPoints)) {
                                makeCut(p2DContClip, p2DContSubj, dllnVertNodePrevC, dllnVertNodeC,
                                    dllnVertNodePrevS, dllnVertNodeS, nodeIntersecS,
                                    intersecVertListOut, intersecVertListIn);
                            }
                            dllnVertNodeS = nextVertex(dllnVertNodeS);
                        } while (dllnVertNodeS != firstS);
                    }
                }
                dllnVertNodeC = nextVertex(dllnVertNodeC);
            } while (dllnVertNodeC != firstC);
        }
    }

    // A traversal visits each vertex node at most once (once in each
    // direction): a longer one is caught in a cycle that does not pass
    // again by its start, as some degenerate contacts can produce.
    int traversalLimit = 2 * (countVertexNodes(clipPolyWA) +
        countVertexNodes(subjectPolyWA)) + 4;
    int steps;

    for (long int i = 0; i < intersecVertListOut.size(); ++i) {
        _DoubleLinkedListNode<_VertexNode2D>* dllnNodeS = intersecVertListOut.get(i);
        if ((dllnNodeS->data.flags & 0x01) == 0) {
            if (emptyInnerPolyOut) emptyInnerPolyOut = false;
            else innerPolyOut->nextLoop();

            _DoubleLinkedListNode<_VertexNode2D>* iterator = dllnNodeS;
            steps = 0;
            do {
                if (++steps > traversalLimit) {
                    lastClipAbandoned = true;
                    break;
                }
                iterator->data.flags = (unsigned char)(iterator->data.flags | 0x01);
                innerPolyOut->addVertex(iterator->data.x, iterator->data.y,
                    iterator->data.color.r(), iterator->data.color.g(), iterator->data.color.b());
                iterator = iterator->next;
                iterator->data.flags = (unsigned char)(iterator->data.flags | 0x01);
                if (iterator->data.pairNode != 0) iterator = iterator->data.pairNode;
            } while (iterator != dllnNodeS && iterator->data.pairNode != dllnNodeS);
        }
    }

    for (long int i = 0; i < intersecVertListIn.size(); ++i) {
        _DoubleLinkedListNode<_VertexNode2D>* dllnNodeS = intersecVertListIn.get(i);
        if ((dllnNodeS->data.flags & 0x02) == 0) {
            bool isSubject = true;
            if (emptyOuterPolyOut) emptyOuterPolyOut = false;
            else outerPolyOut->nextLoop();

            _DoubleLinkedListNode<_VertexNode2D>* iterator = dllnNodeS;
            steps = 0;
            do {
                if (++steps > traversalLimit) {
                    lastClipAbandoned = true;
                    break;
                }
                iterator->data.flags = (unsigned char)(iterator->data.flags | 0x02);
                outerPolyOut->addVertex(iterator->data.x, iterator->data.y,
                    iterator->data.color.r(), iterator->data.color.g(), iterator->data.color.b());
                iterator = isSubject ? iterator->next : iterator->previous;
                iterator->data.flags = (unsigned char)(iterator->data.flags | 0x02);
                if (iterator->data.pairNode != 0) {
                    iterator = iterator->data.pairNode;
                    isSubject = !isSubject;
                }
            } while (iterator != dllnNodeS && iterator->data.pairNode != dllnNodeS);
        }
    }

    if (lastClipAbandoned) {
        resetOutputPolygon(innerPolyOut);
        resetOutputPolygon(outerPolyOut);
        return;
    }
    classifyHolesAndContours(getClipPolyWA());
    classifyHolesAndContours(getSubjectPolyWA());

    for (long int i = 0; i < clipPolyWA->loops.size(); ++i) {
        _Polygon2DContourWA* p2DContClip = clipPolyWA->loops.get(i);
        if (!p2DContClip->isClipped) {
            _DoubleLinkedListNode<_VertexNode2D>* head = p2DContClip->vertices.getHead();
            if (!head) continue;
            bool insideAContourNotAHole = false;

            for (long int j = 0; j < subjectPolyWA->loops.size(); ++j) {
                _Polygon2DContourWA* p2DContSubj = subjectPolyWA->loops.get(j);
                if (isContourInside(p2DContClip->vertices, p2DContSubj->vertices, false)) {
                    insideAContourNotAHole = !insideAContourNotAHole;
                }
            }

            if (insideAContourNotAHole) {
                if (emptyInnerPolyOut) emptyInnerPolyOut = false; else innerPolyOut->nextLoop();
                if (emptyOuterPolyOut) emptyOuterPolyOut = false; else outerPolyOut->nextLoop();

                _DoubleLinkedListNode<_VertexNode2D>* dllnNode = head;
                do {
                    innerPolyOut->addVertex(dllnNode->data.x, dllnNode->data.y,
                        dllnNode->data.color.r(), dllnNode->data.color.g(), dllnNode->data.color.b());
                    dllnNode = dllnNode->next;
                } while (dllnNode != head);

                dllnNode = head;
                do {
                    outerPolyOut->addVertex(dllnNode->data.x, dllnNode->data.y,
                        dllnNode->data.color.r(), dllnNode->data.color.g(), dllnNode->data.color.b());
                    dllnNode = dllnNode->previous;
                } while (dllnNode != head);
            }
        }
    }

    for (long int i = 0; i < subjectPolyWA->loops.size(); ++i) {
        _Polygon2DContourWA* p2DContSubj = subjectPolyWA->loops.get(i);
        if (!p2DContSubj->isClipped) {
            _DoubleLinkedListNode<_VertexNode2D>* head = p2DContSubj->vertices.getHead();
            if (!head) continue;
            bool insideAContourNotAHole = false;

            for (long int j = 0; j < clipPolyWA->loops.size(); ++j) {
                _Polygon2DContourWA* p2DContClip = clipPolyWA->loops.get(j);
                if (isContourInside(p2DContSubj->vertices, p2DContClip->vertices, true)) {
                    insideAContourNotAHole = !insideAContourNotAHole;
                }
            }

            if (insideAContourNotAHole) { if (emptyInnerPolyOut) emptyInnerPolyOut = false; else innerPolyOut->nextLoop(); }
            else { if (emptyOuterPolyOut) emptyOuterPolyOut = false; else outerPolyOut->nextLoop(); }

            _DoubleLinkedListNode<_VertexNode2D>* dllnNode = head;
            do {
                if (insideAContourNotAHole) {
                    innerPolyOut->addVertex(dllnNode->data.x, dllnNode->data.y,
                        dllnNode->data.color.r(), dllnNode->data.color.g(), dllnNode->data.color.b());
                }
                else {
                    outerPolyOut->addVertex(dllnNode->data.x, dllnNode->data.y,
                        dllnNode->data.color.r(), dllnNode->data.color.g(), dllnNode->data.color.b());
                }
                dllnNode = dllnNode->next;
            } while (dllnNode != head);
        }
    }
}

void WeilerAthertonPolygonClipper::makeCut(
    _Polygon2DContourWA* p2DContClip, _Polygon2DContourWA* p2DContSubj,
    _DoubleLinkedListNode<_VertexNode2D>* dllnVertNodePrevC, _DoubleLinkedListNode<_VertexNode2D>* dllnVertNodeC,
    _DoubleLinkedListNode<_VertexNode2D>* dllnVertNodePrevS, _DoubleLinkedListNode<_VertexNode2D>* dllnVertNodeS,
    _VertexNode2D& nodeIntersecS,
    java::ArrayList<_DoubleLinkedListNode<_VertexNode2D>*>& intersecVertListOut,
    java::ArrayList<_DoubleLinkedListNode<_VertexNode2D>*>& intersecVertListIn)
{
    bool cutOutOfSubject;

    if (!coincidentPoints[0] && !coincidentPoints[2]) {
        cutOutOfSubject = (crossProduct2D(
            dllnVertNodePrevS->data, dllnVertNodeS->data, dllnVertNodePrevC->data, dllnVertNodeC->data) < 0);
        updatePolygonsAndListsWithCuts(
            p2DContClip, p2DContSubj, dllnVertNodePrevC, dllnVertNodeC, dllnVertNodePrevS, dllnVertNodeS, nodeIntersecS,
            cutOutOfSubject, intersecVertListOut, intersecVertListIn);
        return;
    }

    // Each first point is a contact by itself, unless it is the second point
    // of the other edge (then it is processed with the edge which starts
    // there).
    const bool contactC = coincidentPoints[0] && !areCoincident(dllnVertNodePrevC->data, dllnVertNodeS->data);
    const bool contactS = coincidentPoints[2] && !areCoincident(dllnVertNodePrevS->data, dllnVertNodeC->data);

    if (areCoincident(dllnVertNodePrevC->data, dllnVertNodePrevS->data)) {
        coincidentPoints[0] = true;
        coincidentPoints[2] = true;
        cutAtFirstPoints(
            p2DContClip, p2DContSubj, dllnVertNodePrevC, dllnVertNodeC, dllnVertNodePrevS, dllnVertNodeS,
            nodeIntersecS, intersecVertListOut, intersecVertListIn);
        return;
    }
    if (contactC) {
        coincidentPoints[0] = true;
        coincidentPoints[2] = false;
        cutAtFirstPoints(
            p2DContClip, p2DContSubj, dllnVertNodePrevC, dllnVertNodeC, dllnVertNodePrevS, dllnVertNodeS,
            nodeIntersecS, intersecVertListOut, intersecVertListIn);
    }
    if (contactS) {
        coincidentPoints[0] = false;
        coincidentPoints[2] = true;
        cutAtFirstPoints(
            p2DContClip, p2DContSubj, dllnVertNodePrevC, dllnVertNodeC, dllnVertNodePrevS, dllnVertNodeS,
            nodeIntersecS, intersecVertListOut, intersecVertListIn);
    }
}

bool WeilerAthertonPolygonClipper::areCoincident(const _VertexNode2D& a, const _VertexNode2D& b)
{
    double dx = a.x - b.x;
    double dy = a.y - b.y;
    return dx*dx + dy*dy < contactDistance*contactDistance;
}

/** The vertex of the operand before a node: the cuts of its edge are skipped. */
_DoubleLinkedListNode<_VertexNode2D>* WeilerAthertonPolygonClipper::previousVertex(_DoubleLinkedListNode<_VertexNode2D>* dllnNode)
{
    do {
        dllnNode = dllnNode->previous;
    } while ((dllnNode->data.flags & INSERTED_CUT) != 0);
    return dllnNode;
}

/** The vertex of the operand after a node: the cuts of its edge are skipped. */
_DoubleLinkedListNode<_VertexNode2D>* WeilerAthertonPolygonClipper::nextVertex(_DoubleLinkedListNode<_VertexNode2D>* dllnNode)
{
    do {
        dllnNode = dllnNode->next;
    } while ((dllnNode->data.flags & INSERTED_CUT) != 0);
    return dllnNode;
}

/**
Cuts the contours at the first point of one or both edges, when the clip
contour crosses the subject contour there.

The part of the clip contour over an edge of the subject contour, in any
direction, is outside the subject polygon: an overlap is a contact at each
one of its ends, and the clip contour crosses in one of them when it goes on
inside.
*/
void WeilerAthertonPolygonClipper::cutAtFirstPoints(
    _Polygon2DContourWA* p2DContClip, _Polygon2DContourWA* p2DContSubj,
    _DoubleLinkedListNode<_VertexNode2D>* dllnVertNodePrevC, _DoubleLinkedListNode<_VertexNode2D>* dllnVertNodeC,
    _DoubleLinkedListNode<_VertexNode2D>* dllnVertNodePrevS, _DoubleLinkedListNode<_VertexNode2D>* dllnVertNodeS,
    _VertexNode2D& nodeIntersecS,
    java::ArrayList<_DoubleLinkedListNode<_VertexNode2D>*>& intersecVertListOut,
    java::ArrayList<_DoubleLinkedListNode<_VertexNode2D>*>& intersecVertListIn)
{
    _DoubleLinkedListNode<_VertexNode2D>* contact = dllnVertNodePrevS;
    _DoubleLinkedListNode<_VertexNode2D>* beforeC = dllnVertNodePrevC;
    _DoubleLinkedListNode<_VertexNode2D>* beforeS = dllnVertNodePrevS;

    if (coincidentPoints[0]) {
        contact = dllnVertNodePrevC;
        beforeC = previousVertex(dllnVertNodePrevC);
    }
    if (coincidentPoints[2]) {
        beforeS = previousVertex(dllnVertNodePrevS);
    }
    const bool comesFromInside = isEdgeInside(contact->data, beforeC->data, beforeS->data, dllnVertNodeS->data);
    const bool goesInside = isEdgeInside(contact->data, dllnVertNodeC->data, beforeS->data, dllnVertNodeS->data);
    if (comesFromInside != goesInside) {
        updatePolygonsAndListsWithCuts(
            p2DContClip, p2DContSubj, dllnVertNodePrevC, dllnVertNodeC, dllnVertNodePrevS, dllnVertNodeS, nodeIntersecS,
            comesFromInside, intersecVertListOut, intersecVertListIn);
    }
}

/**
Tells if the part of a clip edge from a contact to its point `end` is inside
the subject polygon, whose contour passes by the contact from `before` to
`after` with its interior at the left. A part over the contour is outside.
*/
bool WeilerAthertonPolygonClipper::isEdgeInside(const _VertexNode2D& contact, const _VertexNode2D& end, const _VertexNode2D& before, const _VertexNode2D& after)
{
    if (areOverlapped(contact, end, before) || areOverlapped(contact, end, after)) return false;
    const bool afterAtLeft = crossProduct2D(contact, after, contact, end) > 0;
    const bool beforeAtLeft = crossProduct2D(contact, end, contact, before) > 0;
    if (crossProduct2D(contact, after, contact, before) > 0) return afterAtLeft && beforeAtLeft;
    return afterAtLeft || beforeAtLeft;
}

/**
Tells if two edges from a contact, with ends `a` and `b`, go one over the
other up to the end of the shortest one. The test is the one of the contacts,
a distance and not an angle: two long edges with a small angle are apart at
their ends, and there is no contact there.
*/
bool WeilerAthertonPolygonClipper::areOverlapped(const _VertexNode2D& contact, const _VertexNode2D& a, const _VertexNode2D& b)
{
    return isPointNearSegment(a, contact, b) || isPointNearSegment(b, contact, a);
}

void WeilerAthertonPolygonClipper::updatePolygonsAndListsWithCuts(
    _Polygon2DContourWA* p2DContClip, _Polygon2DContourWA* p2DContSubj,
    _DoubleLinkedListNode<_VertexNode2D>* dllnVertNodePrevC, _DoubleLinkedListNode<_VertexNode2D>* dllnVertNodeC,
    _DoubleLinkedListNode<_VertexNode2D>* dllnVertNodePrevS, _DoubleLinkedListNode<_VertexNode2D>* dllnVertNodeS,
    _VertexNode2D& nodeIntersecS, bool cutOutOfSubject,
    java::ArrayList<_DoubleLinkedListNode<_VertexNode2D>*>& intersecVertListOut,
    java::ArrayList<_DoubleLinkedListNode<_VertexNode2D>*>& intersecVertListIn)
{
    _DoubleLinkedListNode<_VertexNode2D>* dllnVertNodeCutS;
    _DoubleLinkedListNode<_VertexNode2D>* dllnVertNodeCutC;

    // IMPORTANT: in C++ list stores values, so pairing must be written back
    // to list nodes (local temporaries do not propagate like Java refs).
    if (coincidentPoints[0]) dllnVertNodeCutC = dllnVertNodePrevC;
    else if (coincidentPoints[2]) {
        dllnVertNodeCutC = insertCut(p2DContClip->vertices, dllnVertNodePrevC, dllnVertNodeC, dllnVertNodePrevS->data);
    }
    else dllnVertNodeCutC = insertCut(p2DContClip->vertices, dllnVertNodePrevC, dllnVertNodeC, nodeIntersecS);
    if (coincidentPoints[2]) dllnVertNodeCutS = dllnVertNodePrevS;
    else if (coincidentPoints[0]) {
        dllnVertNodeCutS = insertCut(p2DContSubj->vertices, dllnVertNodePrevS, dllnVertNodeS, dllnVertNodePrevC->data);
    }
    else dllnVertNodeCutS = insertCut(p2DContSubj->vertices, dllnVertNodePrevS, dllnVertNodeS, nodeIntersecS);
    dllnVertNodeCutC->data.pairNode = dllnVertNodeCutS;
    dllnVertNodeCutS->data.pairNode = dllnVertNodeCutC;

    p2DContSubj->isClipped = true;
    p2DContClip->isClipped = true;
    if (cutOutOfSubject) intersecVertListOut.add(dllnVertNodeCutS);
    else intersecVertListIn.add(dllnVertNodeCutS);
}

void WeilerAthertonPolygonClipper::classifyHolesAndContours(_Polygon2DWA* polygon)
{
    for (long int i = 0; i < polygon->loops.size(); ++i) {
        _Polygon2DContourWA* p2DContTest = polygon->loops.get(i);
        p2DContTest->isHole = false;
        for (long int j = 0; j < polygon->loops.size(); ++j) {
            _Polygon2DContourWA* p2DCont = polygon->loops.get(j);
            if (p2DCont != p2DContTest) {
                if (isContourInside(p2DContTest->vertices, p2DCont->vertices, true)) p2DContTest->isHole = !p2DContTest->isHole;
            }
        }
    }
}

/**
Tells if a contour is inside another one, when they do not cross.

They can touch, and the points of a contact can be at any side of the other
contour, so the first vertex which is not there decides, or else the first
middle of an edge (i.e. a square with its vertices on the edges of another
one). `insideWhenOver` is what to answer for a contour which is completely
over the other one.
*/
bool WeilerAthertonPolygonClipper::isContourInside(_CircularDoubleLinkedList<_VertexNode2D>& contour, _CircularDoubleLinkedList<_VertexNode2D>& other, bool insideWhenOver)
{
    _DoubleLinkedListNode<_VertexNode2D>* head = contour.getHead();
    if (!head) return false;
    _DoubleLinkedListNode<_VertexNode2D>* dllnNode = head;
    do {
        if (!isPointNearContour(dllnNode->data, other)) return isPointInPolygon2D(dllnNode->data, other) == 1;
        dllnNode = dllnNode->next;
    } while (dllnNode != head);
    do {
        _VertexNode2D middle;
        middle.x = (dllnNode->data.x + dllnNode->next->data.x) / 2;
        middle.y = (dllnNode->data.y + dllnNode->next->data.y) / 2;
        if (!isPointNearContour(middle, other)) return isPointInPolygon2D(middle, other) == 1;
        dllnNode = dllnNode->next;
    } while (dllnNode != head);
    return insideWhenOver;
}

signed char WeilerAthertonPolygonClipper::isPointInPolygon2D(const _VertexNode2D& point, _CircularDoubleLinkedList<_VertexNode2D>& polygon)
{
    _DoubleLinkedListNode<_VertexNode2D>* dllnNode = polygon.getHead();
    if (!dllnNode) return -1;
    bool isInside = false;
    do {
        double temp = dllnNode->data.y - dllnNode->next->data.y;
        if (std::fabs(temp) < contactDistance) {
            if (std::fabs(point.y - (dllnNode->next->data.y + temp/2)) < contactDistance) {
                if ((dllnNode->next->data.x - point.x) * (point.x - dllnNode->data.x) >= 0) return 0;
            }
        }
        if (((point.y < dllnNode->data.y) != (point.y < dllnNode->next->data.y))) {
            temp = ((dllnNode->next->data.x - dllnNode->data.x) * (point.y - dllnNode->data.y) / (dllnNode->next->data.y - dllnNode->data.y) + dllnNode->data.x);
            if (std::fabs(point.x - temp) < contactDistance) return 0;
            if (point.x < temp) isInside = !isInside;
        }
        dllnNode = dllnNode->next;
    } while (dllnNode != polygon.getHead());
    return isInside ? 1 : -1;
}

bool WeilerAthertonPolygonClipper::isPointNearSegment(const _VertexNode2D& point, const _VertexNode2D& a, const _VertexNode2D& b)
{
    double dx = b.x - a.x;
    double dy = b.y - a.y;
    double length2 = dx*dx + dy*dy;
    double t = 0;

    if (length2 > 0) {
        t = ((point.x - a.x)*dx + (point.y - a.y)*dy) / length2;
        if (t < 0) t = 0;
        if (t > 1) t = 1;
    }
    dx = a.x + t*dx - point.x;
    dy = a.y + t*dy - point.y;
    return dx*dx + dy*dy < contactDistance*contactDistance;
}

/**
Tells if a point is on the boundary of a contour, at less than the distance
used to consider two points as coincident.
*/
bool WeilerAthertonPolygonClipper::isPointNearContour(const _VertexNode2D& point, _CircularDoubleLinkedList<_VertexNode2D>& polygon)
{
    _DoubleLinkedListNode<_VertexNode2D>* dllnNode = polygon.getHead();
    if (!dllnNode) return false;
    do {
        if (isPointNearSegment(point, dllnNode->data, dllnNode->next->data)) return true;
        dllnNode = dllnNode->next;
    } while (dllnNode != polygon.getHead());
    return false;
}

double WeilerAthertonPolygonClipper::crossProduct2D(const _VertexNode2D& a1, const _VertexNode2D& a2, const _VertexNode2D& b1, const _VertexNode2D& b2)
{ return (a2.x-a1.x)*(b2.y-b1.y) - (a2.y-a1.y)*(b2.x-b1.x); }

_DoubleLinkedListNode<_VertexNode2D>* WeilerAthertonPolygonClipper::insertCut(
    _CircularDoubleLinkedList<_VertexNode2D>& linkedList,
    _DoubleLinkedListNode<_VertexNode2D>* dllnVertNode, _DoubleLinkedListNode<_VertexNode2D>* dllnVertNodeNext,
    const _VertexNode2D& nodeIntersec)
{
    _DoubleLinkedListNode<_VertexNode2D>* dllnNode = dllnVertNode->next;
    if (std::fabs(dllnVertNode->data.x - dllnVertNodeNext->data.x) > std::fabs(dllnVertNode->data.y - dllnVertNodeNext->data.y)) {
        int sign = (int)((dllnVertNodeNext->data.x - dllnVertNode->data.x) / std::fabs(dllnVertNodeNext->data.x - dllnVertNode->data.x));
        while (dllnNode->data.x * sign < nodeIntersec.x * sign && dllnNode != dllnVertNodeNext) dllnNode = dllnNode->next;
    }
    else {
        int sign = (int)((dllnVertNodeNext->data.y - dllnVertNode->data.y) / std::fabs(dllnVertNodeNext->data.y - dllnVertNode->data.y));
        while (dllnNode->data.y * sign < nodeIntersec.y * sign && dllnNode != dllnVertNodeNext) dllnNode = dllnNode->next;
    }
    dllnNode = linkedList.insertBefore(nodeIntersec, dllnNode);
    dllnNode->data.flags = INSERTED_CUT;
    return dllnNode;
}

/**
Computes the intersection between two 2D line segments.

A point of a segment at less than the tolerance of the other segment is a
contact, and it is the same for any other segment which has the point. Only
the contacts of `inP0` and `inP2` are considered a clipping event by this
implementation: the ones of the other points are found with the next edge of
their contour.
*/
bool WeilerAthertonPolygonClipper::intersecLineLine2D(
    const _VertexNode2D& inP0, const _VertexNode2D& inP1, const _VertexNode2D& inP2, const _VertexNode2D& inP3,
    _VertexNode2D& outPIntersec, bool outCoincidentPoints[4])
{
    outCoincidentPoints[0] = isPointNearSegment(inP0, inP2, inP3);
    outCoincidentPoints[1] = isPointNearSegment(inP1, inP2, inP3);
    outCoincidentPoints[2] = isPointNearSegment(inP2, inP0, inP1);
    outCoincidentPoints[3] = isPointNearSegment(inP3, inP0, inP1);
    if (outCoincidentPoints[0] || outCoincidentPoints[1] ||
        outCoincidentPoints[2] || outCoincidentPoints[3]) {
        return (outCoincidentPoints[0] && !areCoincident(inP0, inP3)) ||
            (outCoincidentPoints[2] && !areCoincident(inP2, inP1));
    }
    const double side0 = crossProduct2D(inP2, inP3, inP2, inP0);
    const double side1 = crossProduct2D(inP2, inP3, inP2, inP1);
    const double side2 = crossProduct2D(inP0, inP1, inP0, inP2);
    const double side3 = crossProduct2D(inP0, inP1, inP0, inP3);
    if ((side0 < 0) == (side1 < 0) || (side2 < 0) == (side3 < 0)) return false;
    const double t = side0 / (side0 - side1);
    outPIntersec.x = inP0.x + t * (inP1.x - inP0.x);
    outPIntersec.y = inP0.y + t * (inP1.y - inP0.y);
    return true;
}

bool WeilerAthertonPolygonClipper::isLastClipAbandoned() const
{
    return lastClipAbandoned;
}

int WeilerAthertonPolygonClipper::countVertexNodes(_Polygon2DWA* polygon)
{
    int count = 0;
    for (long int i = 0; i < polygon->loops.size(); i++) {
        count += polygon->loops.get(i)->vertices.size();
    }
    return count;
}

_Polygon2DWA* WeilerAthertonPolygonClipper::getClipPolyWA() { return clipPolyWA; }
_Polygon2DWA* WeilerAthertonPolygonClipper::getSubjectPolyWA() { return subjectPolyWA; }

void WeilerAthertonPolygonClipper::resetOutputPolygon(Polygon2D* polygon)
{
    for (long int i = 0; i < polygon->loops.size(); ++i) delete polygon->loops.get(i);
    polygon->loops.clear();
    polygon->nextLoop();
}

void WeilerAthertonPolygonClipper::appendNonEmptyContours(const Polygon2D* source, Polygon2D* target)
{
    bool hasOutputVertices = hasAnyVertex(target);
    for (long int i = 0; i < source->loops.size(); ++i) {
        _Polygon2DContour* contour = source->loops.get(i);
        if (contour->vertices.size() == 0) continue;
        if (hasOutputVertices) target->nextLoop();
        for (long int j = 0; j < contour->vertices.size(); ++j) {
            Vertex2D v = contour->vertices.get(j);
            target->addVertex(v.x, v.y, v.color.r(), v.color.g(), v.color.b());
        }
        hasOutputVertices = true;
    }
}

bool WeilerAthertonPolygonClipper::hasAnyVertex(const Polygon2D* polygon)
{
    for (long int i = 0; i < polygon->loops.size(); ++i) if (polygon->loops.get(i)->vertices.size() > 0) return true;
    return false;
}
