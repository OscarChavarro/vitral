#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/render/doom/DoomBspTreeLayout.h"

#include <float.h>

#include "java/lang/Math.h"
#include "vsdk/toolkit/common/color/PastelColors.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomBspNode.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomBspTree.h"

const double DoomBspTreeLayout::NODE_WIDTH = 44.0;
const double DoomBspTreeLayout::NODE_HEIGHT = 22.0;
const double DoomBspTreeLayout::LEAF_WIDTH = 34.0;
const double DoomBspTreeLayout::LEAF_HEIGHT = 16.0;
const double DoomBspTreeLayout::LEVEL_HEIGHT = 48.0;
const double DoomBspTreeLayout::GAP = 6.0;

DoomBspTreeLayout::DoomBspTreeLayout(const DoomBspTree &tree)
    : elements(), leaves(), parents(), depths(), boxOfNode(), centers(), rightBoxes(), leftBoxes()
{
    long i;
    long box;

    for (i = 0; i < tree.getNumberOfNodes(); i++)
    {
        boxOfNode.add(NO_BOX);
    }
    if (tree.getRoot() == DoomBspTree::NO_NODE)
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

void DoomBspTreeLayout::addBoxes(const DoomBspTree &tree)
{
    long box;
    long side;

    add(tree.getRoot(), FALSE, NO_BOX, 0);
    for (box = 0; box < elements.size(); box++)
    {
        rightBoxes.add(NO_BOX);
        leftBoxes.add(NO_BOX);
        if (leaves.get(box))
        {
            continue;
        }
        const DoomBspNode &node = tree.getNode(elements.get(box));
        for (side = 1; side >= 0; side--)
        {
            const long child = node.getChild(side);
            const BOOLEAN leaf = DoomBspNode::isLeaf(child);
            const long index = DoomBspNode::indexOf(child);
            if (!leaf && (index >= tree.getNumberOfNodes() || boxOfNode.get(index) != NO_BOX))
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
            add(index, leaf, box, depths.get(box) + 1);
        }
    }
}

void DoomBspTreeLayout::add(long index, BOOLEAN leaf, long parent, long depth)
{
    if (!leaf)
    {
        boxOfNode.set(index, elements.size());
    }
    elements.add(index);
    leaves.add(leaf);
    parents.add(parent);
    depths.add(depth);
}

void DoomBspTreeLayout::contourOf(long box, ArrayList<double> *offsetsRef, ArrayList<double> *outLeftsRef,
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

void DoomBspTreeLayout::withTop(const ArrayList<double> &belowLefts, const ArrayList<double> &belowRights,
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

long DoomBspTreeLayout::getNumberOfBoxes() const
{
    return elements.size();
}

long DoomBspTreeLayout::getElement(long box) const
{
    return elements.get(box);
}

BOOLEAN DoomBspTreeLayout::isLeaf(long box) const
{
    return leaves.get(box);
}

long DoomBspTreeLayout::getParent(long box) const
{
    return parents.get(box);
}

long DoomBspTreeLayout::getDepth(long box) const
{
    return depths.get(box);
}

long DoomBspTreeLayout::getBoxOfNode(long node) const
{
    if (node >= 0 && node < boxOfNode.size())
    {
        return boxOfNode.get(node);
    }
    return NO_BOX;
}

long DoomBspTreeLayout::getBoxOfLeaf(long leaf) const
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

long DoomBspTreeLayout::getChildBox(long box, long side) const
{
    return side == 0 ? rightBoxes.get(box) : leftBoxes.get(box);
}

double DoomBspTreeLayout::getX(long box) const
{
    return centers.get(box);
}

double DoomBspTreeLayout::getY(long box) const
{
    return depths.get(box) * LEVEL_HEIGHT;
}

double DoomBspTreeLayout::getWidth(long box) const
{
    return leaves.get(box) ? LEAF_WIDTH : NODE_WIDTH;
}

double DoomBspTreeLayout::getHeight(long box) const
{
    return leaves.get(box) ? LEAF_HEIGHT : NODE_HEIGHT;
}

ColorRgb DoomBspTreeLayout::getColor(long box) const
{
    return colorOf(box);
}

BOOLEAN DoomBspTreeLayout::getChildColor(long node, long side, ColorRgb *outColorRef) const
{
    const long box = getBoxOfNode(node);

    if (box == NO_BOX || getChildBox(box, side) == NO_BOX)
    {
        return FALSE;
    }
    *outColorRef = getColor(getChildBox(box, side));
    return TRUE;
}

long DoomBspTreeLayout::pickNode(double x, double y) const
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

long DoomBspTreeLayout::pickBox(double x, double y) const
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

void DoomBspTreeLayout::calculateBounds(double *outBoundsRef) const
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

ColorRgb DoomBspTreeLayout::colorOf(long order)
{
    return PastelColors::colorOf(0.0, order);
}
