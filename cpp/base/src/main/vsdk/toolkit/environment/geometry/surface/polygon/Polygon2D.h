#ifndef __POLYGON_2_D__
#define __POLYGON_2_D__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/environment/geometry/surface/Surface.h"
class _Polygon2DContour;
class Vertex2D;
class Ray;
class RayHit;
template <class T> class BinaryTreeNode;

class Polygon2D : public Surface
{
private:
    /// OWN: elements deleted in `Polygon2D::eraseLastLoop`, `Polygon2D::~Polygon2D`.
    java::ArrayList<_Polygon2DContour*> loops;

private:
    /// ARENA: contour of `loops`, null when there is none; deleted with this polygon.
    _Polygon2DContour* currentLoopRef;
    /// OWN: root of the tree; deleted in `Polygon2D::setHeadNode` and in the destructor.
    BinaryTreeNode<_Polygon2DContour*>* headNode;

    static bool isPointOnSegment(const Vertex2D& p, const Vertex2D& a, const Vertex2D& b);
    static bool isContourInsideContour(const java::ArrayList<Vertex2D>& contour, const java::ArrayList<Vertex2D>& container);
    /// BORROW: `contourRef`: valid during the call; never deleted here.
    /// ARENA: `nodeRef`: node of the tree of contours; deleted with the tree.
    /// ARENA (return): node of the tree of contours; deleted with the tree.
    static BinaryTreeNode<_Polygon2DContour*>* findContainingContourNode(
        _Polygon2DContour* contourRef, BinaryTreeNode<_Polygon2DContour*>* nodeRef, int& level);
    /// BORROW: `rootRef`: can be returned to the caller; never deleted here.
    static void insertListInBinaryTree(
        const java::ArrayList<_Polygon2DContour*>& list, BinaryTreeNode<_Polygon2DContour*>* rootRef);

public:
    Polygon2D();
    Polygon2D(const Polygon2D&) = delete;
    Polygon2D& operator=(const Polygon2D&) = delete;
    virtual ~Polygon2D();

    void addVertex(double x, double y, double r, double g, double b);
    void addVertex(double x, double y);
    void pushVertex(double x, double y);

    void nextLoop();
    void eraseLastLoop();
    void invert();
    void classifyContourHoles();

    static signed char isPointInsideContour(const Vertex2D& point, const java::ArrayList<Vertex2D>& contour);

    virtual void getBounds(GeometryBounds& result) const;
    /// OWN (return): new object; the caller deletes it.
    virtual double* getMinMax() const;

    using Geometry::doIntersectionFirstHit;
    /// OWN (return): new object; the caller deletes it.
    Ray* doIntersectionFirstHit(const Ray& inOut_ray) const;
    /// BORROW: `outHitRef`: valid during the call; never deleted here.
    virtual bool doIntersectionFirstHit(const Ray& inRay, RayHit* outHitRef) const;
    /// BORROW: `outDataRef`: valid during the call; never deleted here.
    virtual void doExtraInformation(const Ray& inRay, double intT, RayHit* outDataRef) const;

    /// ARENA (return): node of the tree of contours; deleted with the tree.
    BinaryTreeNode<_Polygon2DContour*>* getHeadNode();
    /// OWN: `headNode`: ownership passes to this object; the previous tree is deleted here.
    void setHeadNode(BinaryTreeNode<_Polygon2DContour*>* headNode);

    const java::ArrayList<_Polygon2DContour *> &getLoops() const { return loops; }
    java::ArrayList<_Polygon2DContour *> &getLoops() { return loops; }
};

#endif
