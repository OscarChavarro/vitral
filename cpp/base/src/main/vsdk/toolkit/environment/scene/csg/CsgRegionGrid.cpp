#include "java/lang/Double.h"
#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/element/GeometryBounds.h"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"
#include "vsdk/toolkit/environment/scene/csg/CsgExpression.h"
#include "vsdk/toolkit/environment/scene/csg/CsgOperandView.h"
#include "vsdk/toolkit/environment/scene/csg/CsgRegionGrid.h"

// Part of the radius of a cell that is added to it: a point that is outside its cell by less, for the rounding of
// its coordinates, is still in the ball where the expression is valid. The rays go beyond a cell by half of it
static const double CELL_MARGIN = 1.0e-3;
// Error of a coordinate in single precision, relative to it, with room for some operations
static const double COORDINATE_ERROR = 1.0e-6;
static const double LARGEST_CONSTANT = 1.0e12;
// Of the far field, C - 1 with the C of [BARB2025], section 3.6
static const double FAR_FIELD_RADII = 1.0;

static double coordinate(const Vector3Dd& v, int axis)
{
    return axis == 0 ? v.x() : axis == 1 ? v.y() : v.z();
}

CsgRegionGrid::CsgRegionGrid()
    : leaves(8), spreads(8), codes(64), cells(64), constants(16), cellSize(0), cellRadius(0), levels(0), convex(false)
{
    for ( int axis = 0; axis < 3; axis++ ) {
        size[axis] = 1;
        minimum[axis] = 0;
    }
}

CsgRegionGrid* CsgRegionGrid::create(const CsgExpression& expression, const GeometryBounds& bounds, int levels)
{
    if ( levels < 1 || bounds.getKind() != GeometryBounds::Kind::Finite ) {
        return nullptr;
    }
    /// OWN: returned to the caller, or deleted in this function.
    CsgRegionGrid* grid = new CsgRegionGrid();
    grid->codes.add(0);
    if ( grid->compile(expression, 0) ) {
        grid->codes.set(0, (int)grid->codes.size() - 1);
        grid->build(bounds, java::Math::min(levels, (int)MAXIMUM_LEVELS));
    }
    if ( grid->levels == 0 ) {
        delete grid;
        return nullptr;
    }
    return grid;
}

int CsgRegionGrid::getNumberOfLeaves() const { return (int)leaves.size(); }

/** Adds the postfix code of an expression; false if some part has no distance */
bool CsgRegionGrid::compile(const CsgExpression& expression, int depth)
{
    const CsgOperation operation = expression.getOperation();
    const int code = operation == CsgOperation::UNION ? (int)UNION :
        operation == CsgOperation::INTERSECTION ? (int)INTERSECTION : (int)DIFFERENCE;
    if ( expression.getOperandCount() == 0 ) {
        return false;
    }
    for ( long int i = 0; i < expression.getOperandCount(); i++ ) {
        const int operandDepth = i == 0 ? depth : depth + 1;
        if ( operandDepth >= MAXIMUM_DEPTH ) {
            return false;
        }
        /// BORROW: result of `CsgExpression::getOperand`; valid in this function; never deleted here.
        const CsgOperandView* operandRef = expression.getOperand(i);
        /// BORROW: result of `CsgOperandView::getChildExpression`; valid in this function; never deleted here.
        const CsgExpression* childRef = operandRef->getChildExpression();
        if ( childRef != nullptr ) {
            if ( !compile(*childRef, operandDepth) ) {
                return false;
            }
        }
        else {
            if ( operandRef->getSignedDistanceQuality() == SignedDistanceQuality::Unsupported ) {
                return false;
            }
            codes.add((int)leaves.size());
            leaves.add(operandRef);
            spreads.add(operandRef->getSignedDistanceSpread());
        }
        if ( i > 0 ) {
            codes.add(code);
        }
    }
    // The root is the last one that ends with this depth. An intersection of convex solids is convex
    if ( depth == 0 ) {
        convex = expression.getOperandCount() == 1 || operation == CsgOperation::INTERSECTION;
        for ( long int i = 0; convex && i < expression.getOperandCount(); i++ ) {
            convex = expression.getOperand(i)->isSignedDistanceConvex();
        }
    }
    return true;
}

void CsgRegionGrid::build(const GeometryBounds& bounds, int wantedLevels)
{
    double longest = 0;
    double largest = 0;
    for ( int axis = 0; axis < 3; axis++ ) {
        const double low = coordinate(bounds.getMinimum(), axis);
        const double high = coordinate(bounds.getMaximum(), axis);
        longest = java::Math::max(longest, high - low);
        largest = java::Math::max(largest, java::Math::max(java::Math::abs(low), java::Math::abs(high)));
    }
    longest *= 1 + CELL_MARGIN;
    if ( !(longest > 0) || !java::Double::isFinite(longest) || !java::Double::isFinite(largest) ) {
        return;
    }
    cellSize = longest / DIVISIONS;
    for ( int axis = 0; axis < 3; axis++ ) {
        const double low = coordinate(bounds.getMinimum(), axis);
        const double high = coordinate(bounds.getMaximum(), axis);
        size[axis] = java::Math::max(1, java::Math::min((int)DIVISIONS,
            (int)java::Math::ceil((high - low) * (1 + 0.5 * CELL_MARGIN) / cellSize)));
        minimum[axis] = 0.5 * (low + high) - 0.5 * size[axis] * cellSize;
    }
    const double halfDiagonal = 0.5 * java::Math::sqrt(3.0) * (1 + CELL_MARGIN);

    // The first cells are the parts of one with the size of the whole box
    for ( int level = 1; level <= wantedLevels; level++ ) {
        const double newSize = level == 1 ? cellSize : cellSize / DIVISIONS;
        if ( 0.5 * CELL_MARGIN * halfDiagonal * newSize < COORDINATE_ERROR * largest ) {
            break;
        }
        cellRadius = halfDiagonal * newSize;
        if ( level == 1 ) {
            int lastCode = 0;
            for ( int z = 0; z < size[2]; z++ ) {
                for ( int y = 0; y < size[1]; y++ ) {
                    for ( int x = 0; x < size[0]; x++ ) {
                        const Vector3Dd center(minimum[0] + (x + 0.5) * cellSize, minimum[1] + (y + 0.5) * cellSize,
                            minimum[2] + (z + 0.5) * cellSize);
                        cells.add(pruneCell(0, center, lastCode));
                    }
                }
            }
        }
        else {
            divide();
        }
        levels = level;
    }
}

/** The next level of the hierarchy, [BARB2025] section 3.5 */
void CsgRegionGrid::divide()
{
    java::ArrayList<int> parents(cells);
    const int parentSize[3] = {size[0], size[1], size[2]};
    cells.clear();
    cellSize /= DIVISIONS;
    for ( int axis = 0; axis < 3; axis++ ) {
        size[axis] *= DIVISIONS;
    }
    int lastCode = 0;
    for ( int z = 0; z < size[2]; z++ ) {
        for ( int y = 0; y < size[1]; y++ ) {
            for ( int x = 0; x < size[0]; x++ ) {
                const int parent = parents.get(x / DIVISIONS +
                    parentSize[0] * (y / DIVISIONS + parentSize[1] * (z / DIVISIONS)));
                const Vector3Dd center(minimum[0] + (x + 0.5) * cellSize, minimum[1] + (y + 0.5) * cellSize,
                    minimum[2] + (z + 0.5) * cellSize);
                cells.add(parent < 0 ? parent : pruneCell(parent, center, lastCode));
            }
        }
    }
}

/**
Limits of the distance of a leaf in the ball around a cell. The largest bound of
the distance changes by no more than the distance between two points; the value
may be smaller than it, by up to the spread, but has its side.
*/
CsgRegionGrid::Range CsgRegionGrid::rangeInCell(int leaf, const Vector3Dd& center) const
{
    const double value = leaves.get(leaf)->signedDistance(center);
    const double spread = spreads.get(leaf);
    const double magnitude = java::Math::abs(value);
    const double nearest = magnitude > cellRadius ? (magnitude - cellRadius) / spread : magnitude - cellRadius;
    const double farthest = spread * magnitude + cellRadius;
    Range range;
    range.low = value < 0 ? -farthest : nearest;
    range.high = value < 0 ? -nearest : farthest;
    range.start = 0;
    return range;
}

/**
Procedures 1 and 2 of [BARB2025]. The ranges are compared without equality: when
two operands may give the value, both stay.
@param code place of an expression that is valid in the cell
@param inoutLastCode place of the last expression that was added: neighbor cells often have the same one
@return the value for the cell in `cells`
*/
int CsgRegionGrid::pruneCell(int code, const Vector3Dd& center, int& inoutLastCode)
{
    Range stack[MAXIMUM_DEPTH];
    int depth = 0;
    java::ArrayList<int> output;
    const int codeSize = codes.get(code);
    for ( int i = 1; i <= codeSize; i++ ) {
        const int operation = codes.get(code + i);
        if ( operation >= 0 ) {
            stack[depth] = rangeInCell(operation, center);
            stack[depth++].start = (int)output.size();
            output.add(operation);
            continue;
        }
        if ( operation == COMPLEMENT ) {
            Range& top = stack[depth - 1];
            const double low = top.low;
            top.low = -top.high;
            top.high = -low;
            output.add(operation);
            continue;
        }
        Range right = stack[--depth];
        Range& left = stack[depth - 1];
        if ( operation == DIFFERENCE ) {
            const double low = right.low;
            right.low = -right.high;
            right.high = -low;
        }
        const bool isUnion = operation == UNION;
        if ( isUnion ? right.low > left.high : right.high < left.low ) {
            while ( output.size() > right.start ) {
                output.remove(output.size() - 1);
            }
            continue;
        }
        if ( isUnion ? left.low > right.high : left.high < right.low ) {
            const int removed = right.start - left.start;
            for ( long int k = right.start; k < output.size(); k++ ) {
                output.set(k - removed, output.get(k));
            }
            for ( int k = 0; k < removed; k++ ) {
                output.remove(output.size() - 1);
            }
            if ( operation == DIFFERENCE ) {
                output.add(COMPLEMENT);
            }
            left.low = right.low;
            left.high = right.high;
            continue;
        }
        output.add(operation);
        left.low = isUnion ? java::Math::min(left.low, right.low) : java::Math::max(left.low, right.low);
        left.high = isUnion ? java::Math::min(left.high, right.high) : java::Math::max(left.high, right.high);
    }

    // [BARB2025], section 3.6
    if ( !convex && (stack[0].low > FAR_FIELD_RADII * cellRadius || stack[0].high < -FAR_FIELD_RADII * cellRadius) ) {
        constants.add(stack[0].low > 0 ? java::Math::min(stack[0].low, LARGEST_CONSTANT) :
            java::Math::max(stack[0].high, -LARGEST_CONSTANT));
        return -(int)constants.size();
    }
    if ( output.size() == codeSize ) {
        return code;
    }
    bool isLast = codes.get(inoutLastCode) == output.size();
    for ( long int i = 0; isLast && i < output.size(); i++ ) {
        isLast = codes.get(inoutLastCode + 1 + i) == output.get(i);
    }
    if ( !isLast ) {
        inoutLastCode = (int)codes.size();
        codes.add((int)output.size());
        for ( long int i = 0; i < output.size(); i++ ) {
            codes.add(output.get(i));
        }
    }
    return inoutLastCode;
}

int CsgRegionGrid::cellAt(const Vector3Dd& point) const
{
    int cell[3];
    for ( int axis = 0; axis < 3; axis++ ) {
        const double position = (coordinate(point, axis) - minimum[axis]) / cellSize;
        if ( !(position >= 0 && position < size[axis]) ) {
            return -1;
        }
        cell[axis] = (int)position;
    }
    return cell[0] + size[0] * (cell[1] + size[1] * cell[2]);
}

double CsgRegionGrid::evaluate(int code, const Vector3Dd& point) const
{
    double stack[MAXIMUM_DEPTH];
    int depth = 0;
    const int last = code + codes.get(code);
    for ( int i = code + 1; i <= last; i++ ) {
        const int operation = codes.get(i);
        if ( operation >= 0 ) {
            stack[depth++] = leaves.get(operation)->signedDistance(point);
        }
        else if ( operation == COMPLEMENT ) {
            stack[depth - 1] = -stack[depth - 1];
        }
        else {
            depth--;
            stack[depth - 1] = operation == UNION ? java::Math::min(stack[depth - 1], stack[depth]) :
                java::Math::max(stack[depth - 1], operation == DIFFERENCE ? -stack[depth] : stack[depth]);
        }
    }
    return stack[0];
}

double CsgRegionGrid::evaluateAdvance(int code, const Ray& ray, double t, double length) const
{
    double stack[MAXIMUM_DEPTH];
    int depth = 0;
    const int last = code + codes.get(code);
    for ( int i = code + 1; i <= last; i++ ) {
        const int operation = codes.get(i);
        if ( operation >= 0 ) {
            stack[depth++] = leaves.get(operation)->signedAdvance(ray, t, length);
        }
        else if ( operation == COMPLEMENT ) {
            stack[depth - 1] = -stack[depth - 1];
        }
        else {
            depth--;
            stack[depth - 1] = operation == UNION ? java::Math::min(stack[depth - 1], stack[depth]) :
                java::Math::max(stack[depth - 1], operation == DIFFERENCE ? -stack[depth] : stack[depth]);
        }
    }
    return stack[0];
}

double CsgRegionGrid::distanceToBox(const Vector3Dd& point) const
{
    double sum = 0;
    for ( int axis = 0; axis < 3; axis++ ) {
        const double p = coordinate(point, axis);
        const double beyond = java::Math::max(0.0, java::Math::max(minimum[axis] - p,
            p - (minimum[axis] + size[axis] * cellSize)));
        sum += beyond * beyond;
    }
    return java::Math::sqrt(sum);
}

double CsgRegionGrid::signedDistance(const Vector3Dd& point) const
{
    const int cell = cellAt(point);
    if ( cell < 0 ) {
        // The solid is in the box
        const double distance = convex ? 0 : distanceToBox(point);
        return distance > cellRadius ? distance : evaluate(0, point);
    }
    const int content = cells.get(cell);
    return content < 0 ? constants.get(-1 - content) : evaluate(content, point);
}

/** @return how far, in units of t, a ray outside the box is from it, or infinity if it does not reach it */
double CsgRegionGrid::distanceAlongRayToBox(const Ray& ray, double t) const
{
    double low = t;
    double high = java::Double::POSITIVE_INFINITY;
    for ( int axis = 0; axis < 3; axis++ ) {
        const double o = coordinate(ray.getOrigin(), axis);
        const double d = coordinate(ray.getDirection(), axis);
        const double maximum = minimum[axis] + size[axis] * cellSize;
        if ( d == 0 ) {
            if ( o < minimum[axis] || o > maximum ) {
                return java::Double::POSITIVE_INFINITY;
            }
            continue;
        }
        const double a = (minimum[axis] - o) / d;
        const double b = (maximum - o) / d;
        low = java::Math::max(low, java::Math::min(a, b));
        high = java::Math::min(high, java::Math::max(a, b));
    }
    return low <= high ? low - t : java::Double::POSITIVE_INFINITY;
}

double CsgRegionGrid::distanceToCellExit(const Ray& ray, double t, int cell) const
{
    const int index[3] = {cell % size[0], cell / size[0] % size[1], cell / (size[0] * size[1])};
    double exit = java::Double::POSITIVE_INFINITY;
    for ( int axis = 0; axis < 3; axis++ ) {
        const double d = coordinate(ray.getDirection(), axis);
        if ( d != 0 ) {
            const double side = minimum[axis] + (index[axis] + (d > 0 ? 1 : 0)) * cellSize;
            exit = java::Math::min(exit, (side - coordinate(ray.getOrigin(), axis)) / d - t);
        }
    }
    return java::Math::max(0.0, exit);
}

double CsgRegionGrid::signedAdvance(const Ray& ray, double t, double length) const
{
    const double beyond = 0.5 * CELL_MARGIN * cellRadius / ray.getDirection().length();
    const int maximumVisits = 2 * (size[0] + size[1] + size[2]);
    double advanced = 0;
    double side = 0;
    for ( int visit = 0; visit < maximumVisits; visit++ ) {
        const double position = t + advanced;
        const double rest = length - advanced;
        const int cell = cellAt(ray.getOrigin().add(ray.getDirection().multiply(position)));
        const int content = cell < 0 ? 0 : cells.get(cell);
        double limit;
        double value;
        if ( cell < 0 ) {
            // A ray that is in the border of the box, by its rounding, enters or leaves it
            limit = java::Math::min(rest, distanceAlongRayToBox(ray, position) + beyond);
            value = limit;
        }
        else {
            limit = java::Math::min(rest, distanceToCellExit(ray, position, cell) + beyond);
            value = content >= 0 ? evaluateAdvance(content, ray, position, limit) :
                constants.get(-1 - content) < 0 ? -limit : limit;
        }
        if ( visit > 0 && value * side <= 0 ) {
            break; // The surface is between both cells
        }
        side = value;
        advanced += java::Math::abs(value);
        if ( java::Math::abs(value) < limit || advanced >= length ) {
            break;
        }
    }
    advanced = java::Math::min(advanced, length);
    return side < 0 ? -advanced : advanced;
}

int CsgRegionGrid::countLeaves(int cell) const
{
    const int content = cells.get(cell);
    int count = 0;
    for ( int i = 1; content >= 0 && i <= codes.get(content); i++ ) {
        count += codes.get(content + i) >= 0 ? 1 : 0;
    }
    return count;
}

double CsgRegionGrid::getMeanLeaves() const
{
    double sum = 0;
    int near = 0;
    for ( long int i = 0; i < cells.size(); i++ ) {
        if ( cells.get(i) >= 0 ) {
            sum += countLeaves((int)i);
            near++;
        }
    }
    return near > 0 ? sum / near : 0;
}
