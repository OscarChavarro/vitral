#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/common/dataStructures/BinaryTreeNode.h"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"
#include "vsdk/toolkit/environment/geometry/element/RayHit.h"
#include "vsdk/toolkit/environment/geometry/element/Vertex2D.h"
#include "vsdk/toolkit/environment/geometry/surface/polygon/Polygon2D.h"
#include "vsdk/toolkit/environment/geometry/surface/polygon/_Polygon2DContour.h"
#include <cmath>

Polygon2D::Polygon2D() : currentLoop(nullptr), headNode(nullptr) { nextLoop(); }

Polygon2D::~Polygon2D()
{
    for (long int i = 0; i < loops.size(); i++) delete loops.get(i);
    setHeadNode(nullptr);
}

void Polygon2D::addVertex(double x, double y, double r, double g, double b) { currentLoop->addVertex(x,y,r,g,b); }
void Polygon2D::addVertex(double x, double y) { currentLoop->addVertex(x,y); }
void Polygon2D::pushVertex(double x, double y) { currentLoop->pushVertex(x,y); }

void Polygon2D::nextLoop()
{
    currentLoop = new _Polygon2DContour();
    loops.add(currentLoop);
}

void Polygon2D::eraseLastLoop()
{
    if (loops.size() <= 1) return;
    _Polygon2DContour* last = loops.get(loops.size() - 1);
    for (long int i = 0; i < loops.size(); ) {
        if (loops.get(i)->getExteriorContour() == last) {
            delete loops.get(i);
            loops.remove(i);
        }
        else i++;
    }
    if (loops.size() > 1) {
        delete loops.get(loops.size() - 1);
        loops.remove(loops.size() - 1);
        currentLoop = loops.get(loops.size() - 1);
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

double* Polygon2D::getMinMax() const
{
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

static bool pointInLoop(const _Polygon2DContour* loop, double x, double y)
{
    bool inside = false;
    java::ArrayList<Vertex2D>& v = const_cast<_Polygon2DContour*>(loop)->getVertices();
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

bool Polygon2D::doIntersectionFirstHit(const Ray& inRay, RayHit* outHit) const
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

    if (outHit != nullptr) {
        if (outHit->shouldStoreRay() || outHit->needsAnySurfaceData()) outHit->setRay(inRay.withT(t));
        else outHit->setHitDistance(t);
        if (outHit->needsPoint()) outHit->setPoint(p);
        if (outHit->needsNormal()) outHit->setNormal(Vector3Dd(0,0,1));
    }
    return true;
}

void Polygon2D::doExtraInformation(const Ray& inRay, double intT, RayHit* outData) const
{
    if (outData == nullptr) return;
    outData->setPoint(inRay.getOrigin().add(inRay.getDirection().multiply(intT)));
    outData->setNormal(Vector3Dd(0,0,1));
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

static void deleteTree(BinaryTreeNode<_Polygon2DContour*>* node)
{
    while (node != nullptr) {
        BinaryTreeNode<_Polygon2DContour*>* sibling = node->getSibling();
        deleteTree(node->getChild());
        delete node;
        node = sibling;
    }
}

void Polygon2D::setHeadNode(BinaryTreeNode<_Polygon2DContour*>* node)
{
    if (node != headNode) deleteTree(headNode);
    headNode = node;
}

BinaryTreeNode<_Polygon2DContour*>* Polygon2D::findContainingContourNode(
    _Polygon2DContour* contour, BinaryTreeNode<_Polygon2DContour*>* node, int& level)
{
    level = 0;
    BinaryTreeNode<_Polygon2DContour*>* child = node->getChild();
    while (child != nullptr) {
        if (isContourInsideContour(contour->getVertices(), child->getData()->getVertices())) {
            node = child;
            ++level;
            child = node->getChild();
        }
        else child = child->getSibling();
    }
    return node;
}

void Polygon2D::insertListInBinaryTree(
    const java::ArrayList<_Polygon2DContour*>& list, BinaryTreeNode<_Polygon2DContour*>* root)
{
    int level;
    BinaryTreeNode<_Polygon2DContour*>* container = findContainingContourNode(list.get(0), root, level);

    for (long int i = 0; i < list.size(); ++i) {
        _Polygon2DContour* contour = list.get(i);
        BinaryTreeNode<_Polygon2DContour*>* node = new BinaryTreeNode<_Polygon2DContour*>(contour);
        ++level;
        // The contours of the even levels are the holes
        if (level % 2 == 0) contour->setExteriorContour(container->getData());
        // Indicates that the contour is in the binary tree
        contour->setFleetingFlag(true);
        BinaryTreeNode<_Polygon2DContour*>* last = container->getChild();
        if (last == nullptr) container->setChild(node);
        else {
            while (last->getSibling() != nullptr) last = last->getSibling();
            last->setSibling(node);
        }
        container = node;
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
        _Polygon2DContour* contour = loops.get(i);
        // Already in the tree, with one of the contours it contains
        if (contour->isFleetingFlag()) continue;
        java::ArrayList<_Polygon2DContour*> containers;
        containers.add(contour);
        for (long int j = i + 1; j < loops.size(); ++j) {
            _Polygon2DContour* other = loops.get(j);
            if (!other->isFleetingFlag() && isContourInsideContour(contour->getVertices(), other->getVertices())) {
                containers.add(other);
            }
        }
        // From the outer one to the inner one
        containers.sort([](_Polygon2DContour* const& a, _Polygon2DContour* const& b) -> int {
            return b->compareTo(a);
        });
        insertListInBinaryTree(containers, headNode);
    }
}
