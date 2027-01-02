#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/render/BinaryTreeLayout.h"

#include <float.h>

#include "java/lang/Math.h"
#include "vsdk/toolkit/common/color/PastelColors.h"
#include "vsdk/toolkit/environment/geometry/spatialIndex/bsp/BinarySpacePartitionElement.h"
#include "vsdk/toolkit/render/BinaryTreeSource.h"

const double BinaryTreeLayout::NODE_WIDTH = 44.0;
const double BinaryTreeLayout::NODE_HEIGHT = 22.0;
const double BinaryTreeLayout::LEAF_WIDTH = 34.0;
const double BinaryTreeLayout::LEAF_HEIGHT = 16.0;
const double BinaryTreeLayout::LEVEL_HEIGHT = 48.0;
const double BinaryTreeLayout::GAP = 6.0;

BinaryTreeLayout::BinaryTreeLayout(const BinaryTreeSource &tree)
    : elements(), leaves(), parents(), depths(), boxOfNode(), centers(), rightBoxes(), leftBoxes()
{
    long i;
    long box;

    for (i = 0; i < tree.getNodeCount(); i++)
    {
        boxOfNode.add(NO_BOX);
    }
    if (!exists(tree, tree.getRoot()))
    {
        return;
    }
    addBoxes(tree);
    ArrayList<double> offsets;
    for (box = 0; box < elements.size(); box++)
    {
        offsets.add(0.0);
        centers.add(0.0);
    }
    ArrayList<double> lefts;
    ArrayList<double> rights;
    contourOf(0, &offsets, &lefts, &rights);
    for (box = 1; box < elements.size(); box++)
    {
        centers.set(box, centers.get(parents.get(box)) + offsets.get(box));
    }
}

void BinaryTreeLayout::addBoxes(const BinaryTreeSource &tree)
{
    long box;
    long side;

    add(tree.getRoot(), NO_BOX, 0);
    for (box = 0; box < elements.size(); box++)
    {
        rightBoxes.add(NO_BOX);
        leftBoxes.add(NO_BOX);
        if (leaves.get(box))
        {
            continue;
        }
        for (side = 1; side >= 0; side--)
        {
            const BinarySpacePartitionElement child = tree.getChild((int)elements.get(box), (int)side);
            if (!exists(tree, child) || (child.isNode() && boxOfNode.get(child.getIndex()) != NO_BOX))
            {
                continue;
            }
            if (side == 0)
            {
                rightBoxes.set(box, elements.size());
            }
            else
            {
                leftBoxes.set(box, elements.size());
            }
            add(child, box, depths.get(box) + 1);
        }
    }
}

BOOLEAN BinaryTreeLayout::exists(const BinaryTreeSource &tree, const BinarySpacePartitionElement &element)
{
    return element.isLeaf() || (element.isNode() && element.getIndex() < tree.getNodeCount());
}

void BinaryTreeLayout::add(const BinarySpacePartitionElement &element, long parent, long depth)
{
    if (element.isNode())
    {
        boxOfNode.set(element.getIndex(), elements.size());
    }
    elements.add(element.getIndex());
    leaves.add(element.isLeaf());
    parents.add(parent);
    depths.add(depth);
}

void BinaryTreeLayout::contourOf(long box, ArrayList<double> *offsetsRef, ArrayList<double> *outLeftsRef,
                                 ArrayList<double> *outRightsRef) const
{
    long level;
    const double half = getWidth(box) / 2.0;
    const long left = leftBoxes.get(box);
    const long right = rightBoxes.get(box);

    outLeftsRef->clear();
    outRightsRef->clear();
    if (left == NO_BOX && right == NO_BOX)
    {
        outLeftsRef->add(-half);
        outRightsRef->add(half);
        return;
    }
    ArrayList<double> leftLefts;
    ArrayList<double> leftRights;
    if (left == NO_BOX || right == NO_BOX)
    {
        const long only = left == NO_BOX ? right : left;
        offsetsRef->set(only, 0.0);
        contourOf(only, offsetsRef, &leftLefts, &leftRights);
        withTop(leftLefts, leftRights, half, outLeftsRef, outRightsRef);
        return;
    }
    ArrayList<double> rightLefts;
    ArrayList<double> rightRights;
    contourOf(left, offsetsRef, &leftLefts, &leftRights);
    contourOf(right, offsetsRef, &rightLefts, &rightRights);
    double distance = 0.0;
    const long common = Math::min(leftLefts.size(), rightLefts.size());
    for (level = 0; level < common; level++)
    {
        distance = Math::max(distance, leftRights.get(level) - rightLefts.get(level) + GAP);
    }
    offsetsRef->set(left, -distance / 2.0);
    offsetsRef->set(right, distance / 2.0);

    const long levels = Math::max(leftLefts.size(), rightLefts.size());
    ArrayList<double> mergedLefts;
    ArrayList<double> mergedRights;
    for (level = 0; level < levels; level++)
    {
        const BOOLEAN hasLeft = level < leftLefts.size();
        const BOOLEAN hasRight = level < rightLefts.size();
        mergedLefts.add(hasLeft ? leftLefts.get(level) - distance / 2.0 : rightLefts.get(level) + distance / 2.0);
        mergedRights.add(hasRight ? rightRights.get(level) + distance / 2.0 :
                                    leftRights.get(level) - distance / 2.0);
    }
    withTop(mergedLefts, mergedRights, half, outLeftsRef, outRightsRef);
}

void BinaryTreeLayout::withTop(const ArrayList<double> &belowLefts, const ArrayList<double> &belowRights,
                               double half, ArrayList<double> *outLeftsRef, ArrayList<double> *outRightsRef)
{
    long level;

    outLeftsRef->clear();
    outRightsRef->clear();
    outLeftsRef->add(-half);
    outRightsRef->add(half);
    for (level = 0; level < belowLefts.size(); level++)
    {
        outLeftsRef->add(belowLefts.get(level));
        outRightsRef->add(belowRights.get(level));
    }
}

long BinaryTreeLayout::getNumberOfBoxes() const
{
    return elements.size();
}

long BinaryTreeLayout::getElement(long box) const
{
    return elements.get(box);
}

BOOLEAN BinaryTreeLayout::isLeaf(long box) const
{
    return leaves.get(box);
}

long BinaryTreeLayout::getParent(long box) const
{
    return parents.get(box);
}

long BinaryTreeLayout::getDepth(long box) const
{
    return depths.get(box);
}

long BinaryTreeLayout::getBoxOfNode(long node) const
{
    if (node >= 0 && node < boxOfNode.size())
    {
        return boxOfNode.get(node);
    }
    return NO_BOX;
}

long BinaryTreeLayout::getBoxOfLeaf(long leaf) const
{
    long box;

    for (box = 0; box < elements.size(); box++)
    {
        if (leaves.get(box) && elements.get(box) == leaf)
        {
            return box;
        }
    }
    return NO_BOX;
}

long BinaryTreeLayout::getChildBox(long box, long side) const
{
    return side == 0 ? rightBoxes.get(box) : leftBoxes.get(box);
}

double BinaryTreeLayout::getX(long box) const
{
    return centers.get(box);
}

double BinaryTreeLayout::getY(long box) const
{
    return depths.get(box) * LEVEL_HEIGHT;
}

double BinaryTreeLayout::getWidth(long box) const
{
    return leaves.get(box) ? LEAF_WIDTH : NODE_WIDTH;
}

double BinaryTreeLayout::getHeight(long box) const
{
    return leaves.get(box) ? LEAF_HEIGHT : NODE_HEIGHT;
}

ColorRgb BinaryTreeLayout::getColor(long box) const
{
    return colorOf(box);
}

BOOLEAN BinaryTreeLayout::getChildColor(long node, long side, ColorRgb *outColorRef) const
{
    const long box = getBoxOfNode(node);

    if (box == NO_BOX || getChildBox(box, side) == NO_BOX)
    {
        return FALSE;
    }
    *outColorRef = getColor(getChildBox(box, side));
    return TRUE;
}

long BinaryTreeLayout::pickNode(double x, double y) const
{
    long box;

    for (box = 0; box < elements.size(); box++)
    {
        if (!leaves.get(box) && Math::abs(x - getX(box)) <= NODE_WIDTH / 2.0 &&
            Math::abs(y - getY(box)) <= NODE_HEIGHT / 2.0)
        {
            return elements.get(box);
        }
    }
    return -1;
}

long BinaryTreeLayout::pickBox(double x, double y) const
{
    long box;

    for (box = 0; box < elements.size(); box++)
    {
        if (Math::abs(x - getX(box)) <= getWidth(box) / 2.0 && Math::abs(y - getY(box)) <= getHeight(box) / 2.0)
        {
            return box;
        }
    }
    return NO_BOX;
}

void BinaryTreeLayout::calculateBounds(double *outBoundsRef) const
{
    long box;

    if (elements.size() == 0)
    {
        outBoundsRef[0] = 0.0;
        outBoundsRef[1] = 0.0;
        outBoundsRef[2] = 0.0;
        outBoundsRef[3] = 0.0;
        return;
    }
    outBoundsRef[0] = DBL_MAX;
    outBoundsRef[1] = DBL_MAX;
    outBoundsRef[2] = -DBL_MAX;
    outBoundsRef[3] = -DBL_MAX;
    for (box = 0; box < elements.size(); box++)
    {
        outBoundsRef[0] = Math::min(outBoundsRef[0], getX(box) - getWidth(box) / 2.0);
        outBoundsRef[1] = Math::min(outBoundsRef[1], getY(box) - getHeight(box) / 2.0);
        outBoundsRef[2] = Math::max(outBoundsRef[2], getX(box) + getWidth(box) / 2.0);
        outBoundsRef[3] = Math::max(outBoundsRef[3], getY(box) + getHeight(box) / 2.0);
    }
}

ColorRgb BinaryTreeLayout::colorOf(long order)
{
    return PastelColors::colorOf(0.0, order);
}
