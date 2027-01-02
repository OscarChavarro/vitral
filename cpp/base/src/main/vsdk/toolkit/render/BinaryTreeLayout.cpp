#include "vsdk/toolkit/render/BinaryTreeLayout.h"

#include "java/lang/Double.h"
#include "java/lang/Math.h"
#include "vsdk/toolkit/common/color/PastelColors.h"
#include "vsdk/toolkit/environment/geometry/spatialIndex/bsp/BinarySpacePartitionElement.h"
#include "vsdk/toolkit/render/BinaryTreeSource.h"

constexpr double BinaryTreeLayout::NODE_WIDTH;
constexpr double BinaryTreeLayout::NODE_HEIGHT;
constexpr double BinaryTreeLayout::LEAF_WIDTH;
constexpr double BinaryTreeLayout::LEAF_HEIGHT;
constexpr double BinaryTreeLayout::LEVEL_HEIGHT;
constexpr double BinaryTreeLayout::GAP;
constexpr int BinaryTreeLayout::NO_BOX;

BinaryTreeLayout::BinaryTreeLayout(const BinaryTreeSource& tree)
    : elements(), leaves(), parents(), depths(), boxOfNode(), centers(),
      rightBoxes(), leftBoxes(), colors()
{
    for ( int i = 0; i < tree.getNodeCount(); i++ ) {
        boxOfNode.add(NO_BOX);
    }
    if ( !exists(tree, tree.getRoot()) ) {
        return;
    }
    addBoxes(tree);
    java::ArrayList<double> offsets;
    for ( int box = 0; box < static_cast<int>(elements.size()); box++ ) {
        offsets.add(0.0);
    }
    java::ArrayList<double> lefts;
    java::ArrayList<double> rights;
    contourOf(0, &offsets, &lefts, &rights);
    for ( int box = 0; box < static_cast<int>(elements.size()); box++ ) {
        centers.add(box == 0 ? 0.0 :
            centers.get(parents.get(box)) + offsets.get(box));
        colors.add(colorOf(box));
    }
}

void BinaryTreeLayout::addBoxes(const BinaryTreeSource& tree)
{
    add(tree.getRoot(), NO_BOX, 0);
    for ( int box = 0; box < static_cast<int>(elements.size()); box++ ) {
        rightBoxes.add(NO_BOX);
        leftBoxes.add(NO_BOX);
        if ( leaves.get(box) ) {
            continue;
        }
        for ( int side = 1; side >= 0; side-- ) {
            const BinarySpacePartitionElement child =
                tree.getChild(elements.get(box), side);
            if ( !exists(tree, child) ||
                 (child.isNode() && boxOfNode.get(child.getIndex()) != NO_BOX) ) {
                continue;
            }
            if ( side == 0 ) {
                rightBoxes.set(box, static_cast<int>(elements.size()));
            }
            else {
                leftBoxes.set(box, static_cast<int>(elements.size()));
            }
            add(child, box, depths.get(box) + 1);
        }
    }
}

bool BinaryTreeLayout::exists(const BinaryTreeSource& tree,
                              const BinarySpacePartitionElement& element)
{
    return element.isLeaf() ||
        (element.isNode() && element.getIndex() < tree.getNodeCount());
}

void BinaryTreeLayout::add(const BinarySpacePartitionElement& element,
                           int parent, int depth)
{
    if ( element.isNode() ) {
        boxOfNode.set(element.getIndex(), static_cast<int>(elements.size()));
    }
    elements.add(element.getIndex());
    leaves.add(element.isLeaf());
    parents.add(parent);
    depths.add(depth);
}

void BinaryTreeLayout::contourOf(int box, java::ArrayList<double>* offsetsRef,
                                 java::ArrayList<double>* outLeftsRef,
                                 java::ArrayList<double>* outRightsRef) const
{
    const double half = getWidth(box) / 2.0;
    const int left = leftBoxes.get(box);
    const int right = rightBoxes.get(box);
    if ( left == NO_BOX && right == NO_BOX ) {
        outLeftsRef->clear();
        outRightsRef->clear();
        outLeftsRef->add(-half);
        outRightsRef->add(half);
        return;
    }
    if ( left == NO_BOX || right == NO_BOX ) {
        const int only = left == NO_BOX ? right : left;
        offsetsRef->set(only, 0.0);
        java::ArrayList<double> lefts;
        java::ArrayList<double> rights;
        contourOf(only, offsetsRef, &lefts, &rights);
        withTop(lefts, rights, half, outLeftsRef, outRightsRef);
        return;
    }
    java::ArrayList<double> leftLefts;
    java::ArrayList<double> leftRights;
    java::ArrayList<double> rightLefts;
    java::ArrayList<double> rightRights;
    contourOf(left, offsetsRef, &leftLefts, &leftRights);
    contourOf(right, offsetsRef, &rightLefts, &rightRights);
    const int leftLevels = static_cast<int>(leftLefts.size());
    const int rightLevels = static_cast<int>(rightLefts.size());
    double distance = 0.0;
    const int common = java::Math::min(leftLevels, rightLevels);
    for ( int level = 0; level < common; level++ ) {
        distance = java::Math::max(distance,
            leftRights.get(level) - rightLefts.get(level) + GAP);
    }
    offsetsRef->set(left, -distance / 2.0);
    offsetsRef->set(right, distance / 2.0);

    const int levels = java::Math::max(leftLevels, rightLevels);
    java::ArrayList<double> mergedLefts;
    java::ArrayList<double> mergedRights;
    for ( int level = 0; level < levels; level++ ) {
        const bool hasLeft = level < leftLevels;
        const bool hasRight = level < rightLevels;
        mergedLefts.add(hasLeft ? leftLefts.get(level) - distance / 2.0 :
            rightLefts.get(level) + distance / 2.0);
        mergedRights.add(hasRight ? rightRights.get(level) + distance / 2.0 :
            leftRights.get(level) - distance / 2.0);
    }
    withTop(mergedLefts, mergedRights, half, outLeftsRef, outRightsRef);
}

void BinaryTreeLayout::withTop(const java::ArrayList<double>& lefts,
                               const java::ArrayList<double>& rights,
                               double half, java::ArrayList<double>* outLeftsRef,
                               java::ArrayList<double>* outRightsRef)
{
    outLeftsRef->clear();
    outRightsRef->clear();
    outLeftsRef->add(-half);
    outRightsRef->add(half);
    for ( int level = 0; level < static_cast<int>(lefts.size()); level++ ) {
        outLeftsRef->add(lefts.get(level));
        outRightsRef->add(rights.get(level));
    }
}

int BinaryTreeLayout::getNumberOfBoxes() const
{
    return static_cast<int>(elements.size());
}

int BinaryTreeLayout::getElement(int box) const
{
    return elements.get(box);
}

bool BinaryTreeLayout::isLeaf(int box) const
{
    return leaves.get(box);
}

int BinaryTreeLayout::getParent(int box) const
{
    return parents.get(box);
}

int BinaryTreeLayout::getDepth(int box) const
{
    return depths.get(box);
}

int BinaryTreeLayout::getBoxOfNode(int node) const
{
    return node >= 0 && node < static_cast<int>(boxOfNode.size()) ?
        boxOfNode.get(node) : NO_BOX;
}

int BinaryTreeLayout::getBoxOfLeaf(int leaf) const
{
    for ( int box = 0; box < static_cast<int>(elements.size()); box++ ) {
        if ( leaves.get(box) && elements.get(box) == leaf ) {
            return box;
        }
    }
    return NO_BOX;
}

int BinaryTreeLayout::getChildBox(int box, int side) const
{
    return side == 0 ? rightBoxes.get(box) : leftBoxes.get(box);
}

double BinaryTreeLayout::getX(int box) const
{
    return centers.get(box);
}

double BinaryTreeLayout::getY(int box) const
{
    return depths.get(box) * LEVEL_HEIGHT;
}

double BinaryTreeLayout::getWidth(int box) const
{
    return leaves.get(box) ? LEAF_WIDTH : NODE_WIDTH;
}

double BinaryTreeLayout::getHeight(int box) const
{
    return leaves.get(box) ? LEAF_HEIGHT : NODE_HEIGHT;
}

const ColorRgb& BinaryTreeLayout::getColor(int box) const
{
    return colors.get(box);
}

const ColorRgb* BinaryTreeLayout::getChildColor(int node, int side) const
{
    const int box = getBoxOfNode(node);
    if ( box == NO_BOX || getChildBox(box, side) == NO_BOX ) {
        return nullptr;
    }
    return &getColor(getChildBox(box, side));
}

int BinaryTreeLayout::pickNode(double x, double y) const
{
    for ( int box = 0; box < static_cast<int>(elements.size()); box++ ) {
        if ( !leaves.get(box) &&
             java::Math::abs(x - getX(box)) <= NODE_WIDTH / 2.0 &&
             java::Math::abs(y - getY(box)) <= NODE_HEIGHT / 2.0 ) {
            return elements.get(box);
        }
    }
    return -1;
}

int BinaryTreeLayout::pickBox(double x, double y) const
{
    for ( int box = 0; box < static_cast<int>(elements.size()); box++ ) {
        if ( java::Math::abs(x - getX(box)) <= getWidth(box) / 2.0 &&
             java::Math::abs(y - getY(box)) <= getHeight(box) / 2.0 ) {
            return box;
        }
    }
    return NO_BOX;
}

void BinaryTreeLayout::calculateBounds(double outBoundsRef[4]) const
{
    if ( elements.isEmpty() ) {
        for ( int i = 0; i < 4; i++ ) {
            outBoundsRef[i] = 0.0;
        }
        return;
    }
    outBoundsRef[0] = java::Double::MAX_VALUE;
    outBoundsRef[1] = java::Double::MAX_VALUE;
    outBoundsRef[2] = -java::Double::MAX_VALUE;
    outBoundsRef[3] = -java::Double::MAX_VALUE;
    for ( int box = 0; box < static_cast<int>(elements.size()); box++ ) {
        outBoundsRef[0] = java::Math::min(outBoundsRef[0],
            getX(box) - getWidth(box) / 2.0);
        outBoundsRef[1] = java::Math::min(outBoundsRef[1],
            getY(box) - getHeight(box) / 2.0);
        outBoundsRef[2] = java::Math::max(outBoundsRef[2],
            getX(box) + getWidth(box) / 2.0);
        outBoundsRef[3] = java::Math::max(outBoundsRef[3],
            getY(box) + getHeight(box) / 2.0);
    }
}

ColorRgb BinaryTreeLayout::colorOf(int order)
{
    return PastelColors::colorOf(0.0, order);
}
