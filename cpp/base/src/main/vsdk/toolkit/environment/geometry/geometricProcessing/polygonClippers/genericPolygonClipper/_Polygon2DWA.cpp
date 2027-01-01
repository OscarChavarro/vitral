#include <cmath>

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonClippers/genericPolygonClipper/_Polygon2DWA.h"
const double _Polygon2DWA::MERGE_FRACTION = 0.0001;
const double _Polygon2DWA::COLLINEARITY_FRACTION = 0.000001;

_Polygon2DWA::_Polygon2DWA()
    : currentLoopRef(0), mergeDistance(MERGE_FRACTION), collinearityDistance(COLLINEARITY_FRACTION) { nextLoop(); }

_Polygon2DWA::_Polygon2DWA(const Polygon2D& polyToCopy, bool copyClean, double scale)
    : currentLoopRef(0), mergeDistance(MERGE_FRACTION * scale), collinearityDistance(COLLINEARITY_FRACTION * scale)
{
    bool oneOrMoreLoops = false;
    for (long int i = 0; i < polyToCopy.getLoops().size(); ++i) {
        /// BORROW: element of a list; valid in this function; never deleted here.
        _Polygon2DContour* contourToCopyRef = polyToCopy.getLoops().get(i);
        oneOrMoreLoops = true;
        nextLoop();
        if (contourToCopyRef->getVertices().size() == 0) {
            if (copyClean) {
                loops.remove(loops.size() - 1);
                delete currentLoopRef;
                currentLoopRef = 0;
            }
            continue;
        }
        if (contourToCopyRef->getVertices().size() == 1) {
            Vertex2D prevV = contourToCopyRef->getVertices().get(0);
            addVertex(prevV.getX(), prevV.getY(), prevV.getColor().r(), prevV.getColor().g(), prevV.getColor().b());
        }
        else {
            Vertex2D prevV = contourToCopyRef->getVertices().get(contourToCopyRef->getVertices().size()-1);
            Vertex2D prevPV = contourToCopyRef->getVertices().get(contourToCopyRef->getVertices().size()-2);
            bool removeLast = false;
            bool isFirst = true;
            for (long int j = 0; j < contourToCopyRef->getVertices().size(); ++j) {
                Vertex2D v = contourToCopyRef->getVertices().get(j);
                if (copyClean) {
                    if (std::fabs(prevV.getX()-v.getX()) > mergeDistance || std::fabs(prevV.getY()-v.getY()) > mergeDistance) {
                        addVertex(v.getX(), v.getY(), v.getColor().r(), v.getColor().g(), v.getColor().b());
                        if (areCollinearAndOposite2DVectors(prevPV, prevV, v)) {
                            if (isFirst) removeLast = true;
                            else if (currentLoopRef->getVertices().size() >= 2) {
                                currentLoopRef->removeVertex(currentLoopRef->getVertices().size()-2);
                            }
                        }
                        else prevPV = prevV;
                        prevV = v;
                    }
                    isFirst = false;
                }
                else addVertex(v.getX(), v.getY(), v.getColor().r(), v.getColor().g(), v.getColor().b());
            }
            if (removeLast && currentLoopRef->getVertices().size() > 0) {
                currentLoopRef->removeVertex(currentLoopRef->getVertices().size()-1);
            }
            if (!copyClean && currentLoopRef->getVertices().size() == 0) {
                Vertex2D p = contourToCopyRef->getVertices().get(0);
                addVertex(p.getX(), p.getY(), p.getColor().r(), p.getColor().g(), p.getColor().b());
            }
        }
        if (copyClean) {
            double area = 0.0;
            /// BORROW: result of `_CircularDoubleLinkedList::getHead`; valid in this function;
            /// never deleted here.
            _DoubleLinkedListNode<_VertexNode2D>* headRef = currentLoopRef->getVertices().getHead();
            if (headRef) {
                /// BORROW: `headRef`, result of `_DoubleLinkedListNode::getNext`; valid in this
                /// function; never deleted here.
                _DoubleLinkedListNode<_VertexNode2D>* nodeRef = headRef;
                do {
                    area += (nodeRef->getData().getX() - headRef->getData().getX()) * (nodeRef->getNext()->getData().getY() - headRef->getData().getY()) -
                        (nodeRef->getData().getY() - headRef->getData().getY()) * (nodeRef->getNext()->getData().getX() - headRef->getData().getX());
                    nodeRef = nodeRef->getNext();
                } while (nodeRef != headRef);
            }
            if (currentLoopRef->getVertices().size() < 3 || area == 0.0) {
                loops.remove(loops.size() - 1);
                delete currentLoopRef;
                currentLoopRef = 0;
            }
        }
    }
    if (!oneOrMoreLoops) nextLoop();
}

_Polygon2DWA::~_Polygon2DWA()
{
    for (long int i = 0; i < loops.size(); ++i) delete loops.get(i);
}

/**
Tells if a vertex is between two others and on the line through them. The test
is a distance and not an angle: in a contour with many small edges, as a
circle, the angles are small but the vertices are needed.
*/
bool _Polygon2DWA::areCollinearAndOposite2DVectors(const Vertex2D& vEndA, const Vertex2D& vStartAB, const Vertex2D& vEndB)
{
    double ax = vEndA.getX() - vStartAB.getX();
    double ay = vEndA.getY() - vStartAB.getY();
    double bx = vEndB.getX() - vStartAB.getX();
    double by = vEndB.getY() - vStartAB.getY();
    double length = std::sqrt((bx - ax)*(bx - ax) + (by - ay)*(by - ay));
    return ax*bx + ay*by < 0 && std::fabs(ax*by - ay*bx) <= collinearityDistance*length;
}

void _Polygon2DWA::addVertex(double x, double y, double r, double g, double b) { currentLoopRef->addVertex(x,y,r,g,b); }
void _Polygon2DWA::addVertex(double x, double y) { currentLoopRef->addVertex(x,y); }
void _Polygon2DWA::nextLoop() { currentLoopRef = new _Polygon2DContourWA(); loops.add(currentLoopRef); }
