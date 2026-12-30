#include "java/lang/Double.h"
#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/common/dataStructures/BinaryTreeNode.h"
#include "vsdk/toolkit/environment/geometry/element/GeometryBounds.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"
#include "vsdk/toolkit/environment/geometry/element/RayHit.h"
#include "vsdk/toolkit/environment/geometry/element/Vertex2D.h"
#include "vsdk/toolkit/environment/geometry/surface/polygon/Polygon2D.h"
#include "vsdk/toolkit/environment/geometry/surface/polygon/_Polygon2DContour.h"
#include <cmath>

Polygon2D::Polygon2D() : currentLoopRef(nullptr), headNode(nullptr) { nextLoop(); }

Polygon2D::~Polygon2D()
{
    for (long int i = 0; i < loops.size(); i++) delete loops.get(i);
    setHeadNode(nullptr);
}

void Polygon2D::addVertex(double x, double y, double r, double g, double b) { currentLoopRef->addVertex(x,y,r,g,b); }
void Polygon2D::addVertex(double x, double y) { currentLoopRef->addVertex(x,y); }
void Polygon2D::pushVertex(double x, double y) { currentLoopRef->pushVertex(x,y); }

void Polygon2D::nextLoop()
{
    currentLoopRef = new _Polygon2DContour();
    loops.add(currentLoopRef);
}

void Polygon2D::eraseLastLoop()
{
    if (loops.size() <= 1) return;
    /// BORROW: element of `loops`; valid in this function; never deleted here.
    _Polygon2DContour* lastRef = loops.get(loops.size() - 1);
    for (long int i = 0; i < loops.size(); ) {
        if (loops.get(i)->getExteriorContour() == lastRef) {
            delete loops.get(i);
            loops.remove(i);
        }
        else i++;
    }
    if (loops.size() > 1) {
        delete loops.get(loops.size() - 1);
        loops.remove(loops.size() - 1);
        currentLoopRef = loops.get(loops.size() - 1);
    }
    classifyContourHoles();
}

void Polygon2D::invert()
{
    for (long int i = 0; i < loops.size(); i++) {
        java::ArrayList<Vertex2D>& verts = loops.get(i)->getVertices();
        long int _n = verts.size();
        for (long int _i = 0; _i < _n / 2; _i++) {
            auto _tmp = verts.get(_i); verts.get(_i) = verts.get(_n - 1 - _i); verts.get(_n - 1 - _i) = _tmp;
        }
    }
}

void Polygon2D::getBounds(GeometryBounds& result) const
{
    double minX = 0, minY = 0, minZ = 0, maxX = 0, maxY = 0, maxZ = 0;
    bool first = true;
    for (long int i = 0; i < loops.size(); i++) {
        for (long int j = 0; j < loops.get(i)->getVertices().size(); j++) {
            const Vertex2D& v = loops.get(i)->getVertices().get(j);
            const double x = v.getX(), y = v.getY(), z = 0;
            if (!java::Double::isFinite(x) || !java::Double::isFinite(y) || !java::Double::isFinite(z)) {
                result.setIndeterminate(); return;
            }
            if (first) {
                minX = maxX = x; minY = maxY = y; minZ = maxZ = z;
                first = false;
            }
            minX = java::Math::min(minX, x); minY = java::Math::min(minY, y); minZ = java::Math::min(minZ, z);
            maxX = java::Math::max(maxX, x); maxY = java::Math::max(maxY, y); maxZ = java::Math::max(maxZ, z);
        }
    }
    if (first) result.setEmpty();
    else result.setFinite(Vector3Dd(minX, minY, minZ), Vector3Dd(maxX, maxY, maxZ));
}

double* Polygon2D::getMinMax() const
{
    /// OWN: returned to the caller.
    double* minMax = new double[6];
    double minX = 1e308, minY = 1e308;
    double maxX = -1e308, maxY = -1e308;

    for (long int i = 0; i < loops.size(); i++) {
        for (long int j = 0; j < loops.get(i)->getVertices().size(); j++) {
            const Vertex2D& v = loops.get(i)->getVertices().get(j);
            if (v.getX() > maxX) maxX = v.getX();
            if (v.getX() < minX) minX = v.getX();
            if (v.getY() > maxY) maxY = v.getY();
            if (v.getY() < minY) minY = v.getY();
        }
    }

    minMax[0]=minX; minMax[1]=minY; minMax[2]=0;
    minMax[3]=maxX; minMax[4]=maxY; minMax[5]=0;
    return minMax;
}

/// BORROW: `loopRef`: valid during the call; never deleted here.
static bool pointInLoop(const _Polygon2DContour* loopRef, double x, double y)
{
    bool inside = false;
    java::ArrayList<Vertex2D>& v = const_cast<_Polygon2DContour*>(loopRef)->getVertices();
    long int n = v.size();
    if (n < 3) return false;
    for (long int i = 0, j = n - 1; i < n; j = i++) {
        bool inter = ((v.get(i).getY() > y) != (v.get(j).getY() > y)) &&
                     (x < (v.get(j).getX() - v.get(i).getX()) * (y - v.get(i).getY()) / ((v.get(j).getY() - v.get(i).getY()) + 1e-30) + v.get(i).getX());
        if (inter) inside = !inside;
    }
    return inside;
}

Ray* Polygon2D::doIntersectionFirstHit(const Ray& inOut_ray) const
{
    RayHit hit;
    if (doIntersectionFirstHit(inOut_ray, &hit) && hit.getRay() != nullptr) {
        return new Ray(*hit.getRay());
    }
    return nullptr;
}

bool Polygon2D::doIntersectionFirstHit(const Ray& inRay, RayHit* outHitRef) const
{
    if (std::abs(inRay.getDirection().z()) < VSDK::EPSILON) return false;
    double t = -inRay.getOrigin().z() / inRay.getDirection().z();
    if (t < 0) return false;

    Vector3Dd p = inRay.getOrigin().add(inRay.getDirection().multiply(t));
    bool inside = false;
    for (long int i = 0; i < loops.size(); i++) {
        if (pointInLoop(loops.get(i), p.x(), p.y())) {
            if (loops.get(i)->getExteriorContour() == nullptr) inside = true;
            else inside = false;
        }
    }
    if (!inside) return false;

    if (outHitRef != nullptr) {
        if (outHitRef->shouldStoreRay() || outHitRef->needsAnySurfaceData()) outHitRef->setRay(inRay.withT(t));
        else outHitRef->setHitDistance(t);
        if (outHitRef->needsPoint()) outHitRef->setPoint(p);
        if (outHitRef->needsNormal()) outHitRef->setNormal(Vector3Dd(0,0,1));
    }
    return true;
}

void Polygon2D::doExtraInformation(const Ray& inRay, double intT, RayHit* outDataRef) const
{
    if (outDataRef == nullptr) return;
    outDataRef->setPoint(inRay.getOrigin().add(inRay.getDirection().multiply(intT)));
    outDataRef->setNormal(Vector3Dd(0,0,1));
}

BinaryTreeNode<_Polygon2DContour*>* Polygon2D::getHeadNode() { return headNode; }

bool Polygon2D::isPointOnSegment(const Vertex2D& p, const Vertex2D& a, const Vertex2D& b)
{
    double cross = (p.getY()-a.getY())*(b.getX()-a.getX()) - (p.getX()-a.getX())*(b.getY()-a.getY());
    if (std::fabs(cross) > 1e-12) return false;
    double dot = (p.getX()-a.getX())*(b.getX()-a.getX()) + (p.getY()-a.getY())*(b.getY()-a.getY());
    if (dot < 0) return false;
    double len2 = (b.getX()-a.getX())*(b.getX()-a.getX()) + (b.getY()-a.getY())*(b.getY()-a.getY());
    return dot <= len2;
}

signed char Polygon2D::isPointInsideContour(const Vertex2D& point, const java::ArrayList<Vertex2D>& polygon)
{
    bool inside = false;
    long int n = polygon.size();
    if (n < 3) return -1;
    for (long int i = 0, j = n - 1; i < n; j = i++) {
        Vertex2D vi = polygon.get(i);
        Vertex2D vj = polygon.get(j);
        if (isPointOnSegment(point, vj, vi)) return 0;
        bool intersect = ((vi.getY() > point.getY()) != (vj.getY() > point.getY())) &&
                         (point.getX() < (vj.getX() - vi.getX()) * (point.getY() - vi.getY()) / ((vj.getY() - vi.getY()) + 1e-30) + vi.getX());
        if (intersect) inside = !inside;
    }
    return inside ? 1 : -1;
}

bool Polygon2D::isContourInsideContour(const java::ArrayList<Vertex2D>& contour, const java::ArrayList<Vertex2D>& mainPolygon)
{
    for (long int i = 0; i < contour.size(); ++i) {
        signed char r = isPointInsideContour(contour.get(i), mainPolygon);
        if (r == 1) return true;
        if (r == -1) return false;
    }
    return false;
}

/// OWN: `node`: deleted by the callee.
static void deleteTree(BinaryTreeNode<_Polygon2DContour*>* node)
{
    while (node != nullptr) {
        /// BORROW: result of `BinaryTreeNode::getSibling`; valid in this function; never deleted
        /// here.
        BinaryTreeNode<_Polygon2DContour*>* siblingRef = node->getSibling();
        deleteTree(node->getChild());
        delete node;
        node = siblingRef;
    }
}

void Polygon2D::setHeadNode(BinaryTreeNode<_Polygon2DContour*>* node)
{
    if (node != headNode) deleteTree(headNode);
    headNode = node;
}

BinaryTreeNode<_Polygon2DContour*>* Polygon2D::findContainingContourNode(
    _Polygon2DContour* contourRef, BinaryTreeNode<_Polygon2DContour*>* nodeRef, int& level)
{
    level = 0;
    /// BORROW: result of `BinaryTreeNode::getSibling`, result of `BinaryTreeNode::getChild`; valid
    /// in this function; never deleted here.
    BinaryTreeNode<_Polygon2DContour*>* childRef = nodeRef->getChild();
    while (childRef != nullptr) {
        if (isContourInsideContour(contourRef->getVertices(), childRef->getData()->getVertices())) {
            nodeRef = childRef;
            ++level;
            childRef = nodeRef->getChild();
        }
        else childRef = childRef->getSibling();
    }
    return nodeRef;
}

void Polygon2D::insertListInBinaryTree(
    const java::ArrayList<_Polygon2DContour*>& list, BinaryTreeNode<_Polygon2DContour*>* rootRef)
{
    int level;
    /// ARENA: node of the tree `headNode`; deleted with the tree.
    BinaryTreeNode<_Polygon2DContour*>* containerRef = findContainingContourNode(list.get(0), rootRef, level);

    for (long int i = 0; i < list.size(); ++i) {
        /// BORROW: element of `list`; valid in this function; never deleted here.
        _Polygon2DContour* contourRef = list.get(i);
        /// OWN: handed to `siblingRef`, handed to `childRef`.
        BinaryTreeNode<_Polygon2DContour*>* node = new BinaryTreeNode<_Polygon2DContour*>(contourRef);
        ++level;
        // The contours of the even levels are the holes
        if (level % 2 == 0) contourRef->setExteriorContour(containerRef->getData());
        // Indicates that the contour is in the binary tree
        contourRef->setFleetingFlag(true);
        /// BORROW: result of `BinaryTreeNode::getSibling`, result of `BinaryTreeNode::getChild`;
        /// valid in this function; never deleted here.
        BinaryTreeNode<_Polygon2DContour*>* lastRef = containerRef->getChild();
        if (lastRef == nullptr) containerRef->setChild(node);
        else {
            while (lastRef->getSibling() != nullptr) lastRef = lastRef->getSibling();
            lastRef->setSibling(node);
        }
        containerRef = node;
    }
}

void Polygon2D::classifyContourHoles()
{
    for (long int i = 0; i < loops.size(); ++i) {
        loops.get(i)->setFleetingFlag(false);
        // The contour could be a hole in a previous classification
        loops.get(i)->setExteriorContour(nullptr);
    }
    // The head node contains no data
    setHeadNode(new BinaryTreeNode<_Polygon2DContour*>(nullptr));
    for (long int i = 0; i < loops.size(); ++i) {
        /// BORROW: element of `loops`; valid in this function; never deleted here.
        _Polygon2DContour* contourRef = loops.get(i);
        // Already in the tree, with one of the contours it contains
        if (contourRef->isFleetingFlag()) continue;
        java::ArrayList<_Polygon2DContour*> containers;
        containers.add(contourRef);
        for (long int j = i + 1; j < loops.size(); ++j) {
            /// BORROW: element of `loops`; valid in this function; never deleted here.
            _Polygon2DContour* otherRef = loops.get(j);
            if (!otherRef->isFleetingFlag() && isContourInsideContour(contourRef->getVertices(), otherRef->getVertices())) {
                containers.add(otherRef);
            }
        }
        // From the outer one to the inner one
        containers.sort([](_Polygon2DContour* const& aRef, _Polygon2DContour* const& bRef) -> int {
            return bRef->compareTo(aRef);
        });
        insertListInBinaryTree(containers, headNode);
    }
}
