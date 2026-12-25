#include <cmath>

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/genericPolygonClipper/_Polygon2DWA.h"
const double _Polygon2DWA::MERGE_FRACTION = 0.0001;
const double _Polygon2DWA::COLLINEARITY_FRACTION = 0.000001;

_Polygon2DWA::_Polygon2DWA()
    : currentLoop(0), mergeDistance(MERGE_FRACTION), collinearityDistance(COLLINEARITY_FRACTION) { nextLoop(); }

_Polygon2DWA::_Polygon2DWA(const Polygon2D& polyToCopy, bool copyClean, double scale)
    : currentLoop(0), mergeDistance(MERGE_FRACTION * scale), collinearityDistance(COLLINEARITY_FRACTION * scale)
{
    bool oneOrMoreLoops = false;
    for (long int i = 0; i < polyToCopy.getLoops().size(); ++i) {
        _Polygon2DContour* contourToCopy = polyToCopy.getLoops().get(i);
        oneOrMoreLoops = true;
        nextLoop();
        if (contourToCopy->getVertices().size() == 0) {
            if (copyClean) {
                loops.remove(loops.size() - 1);
                delete currentLoop;
                currentLoop = 0;
            }
            continue;
        }
        if (contourToCopy->getVertices().size() == 1) {
            Vertex2D prevV = contourToCopy->getVertices().get(0);
            addVertex(prevV.getX(), prevV.getY(), prevV.getColor().r(), prevV.getColor().g(), prevV.getColor().b());
        }
        else {
            Vertex2D prevV = contourToCopy->getVertices().get(contourToCopy->getVertices().size()-1);
            Vertex2D prevPV = contourToCopy->getVertices().get(contourToCopy->getVertices().size()-2);
            bool removeLast = false;
            bool isFirst = true;
            for (long int j = 0; j < contourToCopy->getVertices().size(); ++j) {
                Vertex2D v = contourToCopy->getVertices().get(j);
                if (copyClean) {
                    if (std::fabs(prevV.getX()-v.getX()) > mergeDistance || std::fabs(prevV.getY()-v.getY()) > mergeDistance) {
                        addVertex(v.getX(), v.getY(), v.getColor().r(), v.getColor().g(), v.getColor().b());
                        if (areCollinearAndOposite2DVectors(prevPV, prevV, v)) {
                            if (isFirst) removeLast = true;
                            else if (currentLoop->getVertices().size() >= 2) {
                                currentLoop->removeVertex(currentLoop->getVertices().size()-2);
                            }
                        }
                        else prevPV = prevV;
                        prevV = v;
                    }
                    isFirst = false;
                }
                else addVertex(v.getX(), v.getY(), v.getColor().r(), v.getColor().g(), v.getColor().b());
            }
            if (removeLast && currentLoop->getVertices().size() > 0) {
                currentLoop->removeVertex(currentLoop->getVertices().size()-1);
            }
            if (!copyClean && currentLoop->getVertices().size() == 0) {
                Vertex2D p = contourToCopy->getVertices().get(0);
                addVertex(p.getX(), p.getY(), p.getColor().r(), p.getColor().g(), p.getColor().b());
            }
        }
        if (copyClean) {
            double area = 0.0;
            _DoubleLinkedListNode<_VertexNode2D>* head = currentLoop->getVertices().getHead();
            if (head) {
                _DoubleLinkedListNode<_VertexNode2D>* node = head;
                do {
                    area += (node->getData().getX() - head->getData().getX()) * (node->getNext()->getData().getY() - head->getData().getY()) -
                        (node->getData().getY() - head->getData().getY()) * (node->getNext()->getData().getX() - head->getData().getX());
                    node = node->getNext();
                } while (node != head);
            }
            if (currentLoop->getVertices().size() < 3 || area == 0.0) {
                loops.remove(loops.size() - 1);
                delete currentLoop;
                currentLoop = 0;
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

void _Polygon2DWA::addVertex(double x, double y, double r, double g, double b) { currentLoop->addVertex(x,y,r,g,b); }
void _Polygon2DWA::addVertex(double x, double y) { currentLoop->addVertex(x,y); }
void _Polygon2DWA::nextLoop() { currentLoop = new _Polygon2DContourWA(); loops.add(currentLoop); }
