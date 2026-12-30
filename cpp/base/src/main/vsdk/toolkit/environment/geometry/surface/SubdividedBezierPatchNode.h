#ifndef __SUBDIVIDED_BEZIER_PATCH_NODE__
#define __SUBDIVIDED_BEZIER_PATCH_NODE__

#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"

// Node of the bounding sphere tree of an adaptively subdivided Bezier patch:
// a leaf holds the four corners of a flat piece, an interior node the indices
// of its two or four children in the tree's node list.
class SubdividedBezierPatchNode {
private:
    bool leaf;
    Vector3Dd center;
    double radiusSquared;
    Vector3Dd corners[4];
    long children[4];
    int childCount;

public:
    SubdividedBezierPatchNode() : leaf(true), center(), radiusSquared(0), childCount(0)
    {
        for (int i = 0; i < 4; i++) children[i] = -1;
    }

    bool isLeaf() const { return leaf; }
    void setLeaf(bool value) { leaf = value; }
    const Vector3Dd &getCenter() const { return center; }
    void setCenter(const Vector3Dd &value) { center = value; }
    double getRadiusSquared() const { return radiusSquared; }
    void setRadiusSquared(double value) { radiusSquared = value; }
    /// BORROW (return): array `corners`; never deleted by the caller.
    const Vector3Dd *getCorners() const { return corners; }
    /// BORROW (return): array `corners`; never deleted by the caller.
    Vector3Dd *getCorners() { return corners; }
    /// BORROW (return): array `children`; never deleted by the caller.
    const long *getChildren() const { return children; }
    /// BORROW (return): array `children`; never deleted by the caller.
    long *getChildren() { return children; }
    int getChildCount() const { return childCount; }
    void setChildCount(int value) { childCount = value; }
};
#endif
