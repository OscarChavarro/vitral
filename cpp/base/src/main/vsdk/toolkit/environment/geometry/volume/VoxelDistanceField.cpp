#include "java/lang/Double.h"
#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/volume/VoxelCellSurface.h"
#include "vsdk/toolkit/environment/geometry/volume/VoxelDistanceField.h"
#include "vsdk/toolkit/environment/geometry/volume/VoxelVolume.h"

VoxelDistanceField::VoxelDistanceField(const VoxelVolume& volume) : lipschitzConstant(1), empty(true)
{
    size[0] = volume.getXSize() + 2;
    size[1] = volume.getYSize() + 2;
    size[2] = volume.getZSize() + 2;
    long count = 1;
    for ( int axis = 0; axis < 3; axis++ ) {
        spacing[axis] = 2.0 / (size[axis] - 2);
        count *= size[axis];
    }

    // Squared distances from the empty samples to the filled ones, and from the filled to the empty
    java::ArrayList<double> toFilled;
    java::ArrayList<double> toEmpty;
    toFilled.ensureCapacity(count);
    toEmpty.ensureCapacity(count);
    for ( int k = 0; k < size[2]; k++ ) {
        for ( int j = 0; j < size[1]; j++ ) {
            for ( int i = 0; i < size[0]; i++ ) {
                const bool filled = volume.isFilled(i - 1, j - 1, k - 1);
                toFilled.add(filled ? 0 : java::Double::POSITIVE_INFINITY);
                toEmpty.add(filled ? java::Double::POSITIVE_INFINITY : 0);
                empty = empty && !filled;
            }
        }
    }
    if ( empty ) {
        return;
    }
    transform(toFilled);
    transform(toEmpty);

    // The nearest sample of the other kind is on the other side: the surface is half way to it
    const double half = 0.5 * java::Math::min(spacing[0], java::Math::min(spacing[1], spacing[2]));
    samples.ensureCapacity(count);
    for ( long i = 0; i < count; i++ ) {
        const double outside = java::Math::sqrt(toFilled.get(i));
        samples.add((float)(outside > 0 ? outside - half : half - java::Math::sqrt(toEmpty.get(i))));
    }
    lipschitzConstant = computeLipschitzConstant();
}

/**
Minimum of the squares of a line of samples plus the square of the distance to
each one of them
*/
void VoxelDistanceField::minimizeAlong(java::ArrayList<double>& inoutSquares, long first, long stride, int count,
    double spacing, java::ArrayList<double>& line)
{
    for ( int i = 0; i < count; i++ ) {
        line.set(i, inoutSquares.get(first + i * stride));
    }
    for ( int i = 0; i < count; i++ ) {
        double best = line.get(i);
        for ( int offset = 1; offset < count; offset++ ) {
            const double square = offset * spacing * offset * spacing;
            if ( square >= best ) {
                break;
            }
            if ( i >= offset ) {
                best = java::Math::min(best, line.get(i - offset) + square);
            }
            if ( i + offset < count ) {
                best = java::Math::min(best, line.get(i + offset) + square);
            }
        }
        inoutSquares.set(first + i * stride, best);
    }
}

/**
@param inoutSquares 0 in the samples of a set and infinite in the other ones;
it receives the squared distance from each sample to the set
*/
void VoxelDistanceField::transform(java::ArrayList<double>& inoutSquares) const
{
    java::ArrayList<double> line;
    for ( int i = 0; i < java::Math::max(size[0], java::Math::max(size[1], size[2])); i++ ) {
        line.add(0.0);
    }
    const long row = size[0];
    const long slice = row * size[1];
    for ( int k = 0; k < size[2]; k++ ) {
        for ( int j = 0; j < size[1]; j++ ) {
            minimizeAlong(inoutSquares, j * row + k * slice, 1, size[0], spacing[0], line);
        }
        for ( int i = 0; i < size[0]; i++ ) {
            minimizeAlong(inoutSquares, i + k * slice, row, size[1], spacing[1], line);
        }
    }
    for ( long i = 0; i < slice; i++ ) {
        minimizeAlong(inoutSquares, i, slice, size[2], spacing[2], line);
    }
}

/**
In a cell, each component of the gradient is a mean of the slopes of the four
edges along its axis, so it is not greater than the largest one
*/
double VoxelDistanceField::computeLipschitzConstant() const
{
    double largest = 0;
    for ( int k = 0; k + 1 < size[2]; k++ ) {
        for ( int j = 0; j + 1 < size[1]; j++ ) {
            for ( int i = 0; i + 1 < size[0]; i++ ) {
                double slope[3] = {0, 0, 0};
                for ( int a = 0; a < 2; a++ ) {
                    for ( int b = 0; b < 2; b++ ) {
                        slope[0] = java::Math::max(slope[0],
                            java::Math::abs(sampleAt(i + 1, j + a, k + b) - sampleAt(i, j + a, k + b)) / spacing[0]);
                        slope[1] = java::Math::max(slope[1],
                            java::Math::abs(sampleAt(i + a, j + 1, k + b) - sampleAt(i + a, j, k + b)) / spacing[1]);
                        slope[2] = java::Math::max(slope[2],
                            java::Math::abs(sampleAt(i + a, j + b, k + 1) - sampleAt(i + a, j + b, k)) / spacing[2]);
                    }
                }
                largest = java::Math::max(largest, slope[0] * slope[0] + slope[1] * slope[1] + slope[2] * slope[2]);
            }
        }
    }
    return java::Math::sqrt(largest);
}

/** @return the point in units of samples: the center of the first voxel is the sample 1 */
Vector3Dd VoxelDistanceField::toGrid(const Vector3Dd& point) const
{
    return Vector3Dd((point.x() + 1) / spacing[0] + 0.5, (point.y() + 1) / spacing[1] + 0.5,
        (point.z() + 1) / spacing[2] + 0.5);
}

VoxelCellSurface VoxelDistanceField::cellAt(const int index[3]) const
{
    double corners[8];
    for ( int corner = 0; corner < 8; corner++ ) {
        corners[corner] =
            sampleAt(index[0] + (corner & 1), index[1] + ((corner >> 1) & 1), index[2] + (corner >> 2));
    }
    return VoxelCellSurface(corners);
}

bool VoxelDistanceField::hasSurface(int i, int j, int k) const
{
    const int index[3] = {i, j, k};
    return !empty && cellAt(index).hasSurface();
}

VoxelDistanceField::CellPosition VoxelDistanceField::locate(const Vector3Dd& point) const
{
    const Vector3Dd inGrid = toGrid(point);
    const double coordinates[3] = {inGrid.x(), inGrid.y(), inGrid.z()};
    CellPosition cell;
    double outside = 0;
    for ( int axis = 0; axis < 3; axis++ ) {
        const double position = coordinates[axis];
        const double inside = java::Math::max(0.0, java::Math::min((double)(size[axis] - 1), position));
        const double beyond = (position - inside) * spacing[axis];
        outside += beyond * beyond;
        cell.index[axis] = java::Math::min((int)inside, size[axis] - 2);
        cell.fraction[axis] = inside - cell.index[axis];
    }
    cell.outside = java::Math::sqrt(outside);
    return cell;
}

double VoxelDistanceField::fieldAt(const Vector3Dd& point) const
{
    if ( empty ) {
        return java::Double::POSITIVE_INFINITY;
    }
    const CellPosition cell = locate(point);
    double value = 0;
    for ( int c = 0; c < 2; c++ ) {
        for ( int b = 0; b < 2; b++ ) {
            for ( int a = 0; a < 2; a++ ) {
                value += (a == 1 ? cell.fraction[0] : 1 - cell.fraction[0]) *
                    (b == 1 ? cell.fraction[1] : 1 - cell.fraction[1]) *
                    (c == 1 ? cell.fraction[2] : 1 - cell.fraction[2]) *
                    sampleAt(cell.index[0] + a, cell.index[1] + b, cell.index[2] + c);
            }
        }
    }
    return value;
}

Vector3Dd VoxelDistanceField::gradientAt(const Vector3Dd& point) const
{
    if ( empty ) {
        return Vector3Dd(0, 0, 0);
    }
    const CellPosition cell = locate(point);
    double gradient[3] = {0, 0, 0};
    for ( int corner = 0; corner < 8; corner++ ) {
        const int next[3] = {corner & 1, (corner >> 1) & 1, corner >> 2};
        const double sample = sampleAt(cell.index[0] + next[0], cell.index[1] + next[1], cell.index[2] + next[2]);
        for ( int axis = 0; axis < 3; axis++ ) {
            double weight = (next[axis] == 1 ? 1 : -1) / spacing[axis];
            for ( int other = 0; other < 3; other++ ) {
                if ( other != axis ) {
                    weight *= next[other] == 1 ? cell.fraction[other] : 1 - cell.fraction[other];
                }
            }
            gradient[axis] += weight * sample;
        }
    }
    return Vector3Dd(gradient[0], gradient[1], gradient[2]);
}

Vector3Dd VoxelDistanceField::normalAt(const Vector3Dd& point) const
{
    Vector3Dd sum;
    if ( empty ) {
        return sum;
    }
    const Vector3Dd inGrid = toGrid(point);
    const double coordinates[3] = {inGrid.x(), inGrid.y(), inGrid.z()};
    int first[3];
    double weight[3];
    for ( int axis = 0; axis < 3; axis++ ) {
        // The dual cell has its corners at the centers of the cells
        first[axis] = (int)java::Math::floor(coordinates[axis] - 0.5);
        weight[axis] = coordinates[axis] - 0.5 - first[axis];
    }
    for ( int corner = 0; corner < 8; corner++ ) {
        int index[3];
        double factor = 1;
        for ( int axis = 0; axis < 3; axis++ ) {
            const int next = (corner >> axis) & 1;
            index[axis] = java::Math::max(0, java::Math::min(first[axis] + next, size[axis] - 2));
            factor *= next == 1 ? weight[axis] : 1 - weight[axis];
        }
        const Vector3Dd slope = cellAt(index).gradient(inGrid.subtract(Vector3Dd(index[0], index[1], index[2])));
        const Vector3Dd gradient(slope.x() / spacing[0], slope.y() / spacing[1], slope.z() / spacing[2]);
        const double length = gradient.length();
        if ( length > 0 ) {
            sum = sum.add(gradient.multiply(factor / length));
        }
    }
    const double length = sum.length();
    return length > 0 ? sum.multiply(1 / length) : gradientAt(point);
}

double VoxelDistanceField::firstCrossing(const Vector3Dd& origin, const Vector3Dd& direction, double nearT,
    double farT, bool inside, int maximumCells, int& outCells, double& outLastT) const
{
    const double none = java::Double::POSITIVE_INFINITY;
    outCells = 0;
    outLastT = none;
    if ( empty ) {
        return none;
    }
    const Vector3Dd gridOrigin = toGrid(origin);
    const Vector3Dd gridDirection(direction.x() / spacing[0], direction.y() / spacing[1], direction.z() / spacing[2]);
    const double o[3] = {gridOrigin.x(), gridOrigin.y(), gridOrigin.z()};
    const double d[3] = {gridDirection.x(), gridDirection.y(), gridDirection.z()};
    const double jumpScale = 1 / (lipschitzConstant * direction.length());
    // Outside of the samples there is no surface, and their functions have no meaning
    double t = nearT;
    for ( int axis = 0; axis < 3; axis++ ) {
        if ( d[axis] == 0 ) {
            if ( o[axis] < 0 || o[axis] > size[axis] - 1 ) {
                return none;
            }
            continue;
        }
        const double first = -o[axis] / d[axis];
        const double last = (size[axis] - 1 - o[axis]) / d[axis];
        t = java::Math::max(t, java::Math::min(first, last));
        farT = java::Math::min(farT, java::Math::max(first, last));
    }
    bool jumped = true;
    int index[3] = {0, 0, 0};
    while ( t < farT ) {
        if ( jumped ) {
            for ( int axis = 0; axis < 3; axis++ ) {
                index[axis] = (int)java::Math::max(0.0,
                    java::Math::min(java::Math::floor(o[axis] + t * d[axis]), (double)(size[axis] - 2)));
            }
        }
        if ( outCells == maximumCells ) {
            outLastT = t;
            break;
        }
        outCells++;

        int axis = 0;
        double exit = none;
        for ( int i = 0; i < 3; i++ ) {
            const double next = d[i] == 0 ? none : (index[i] + (d[i] > 0 ? 1 : 0) - o[i]) / d[i];
            if ( next < exit ) {
                exit = next;
                axis = i;
            }
        }
        exit = java::Math::max(exit, t);
        const VoxelCellSurface cell = cellAt(index);
        const Vector3Dd position =
            gridOrigin.add(gridDirection.multiply(t)).subtract(Vector3Dd(index[0], index[1], index[2]));
        jumped = false;
        if ( cell.hasSurface() || cell.isInside() != inside ) {
            const double crossing =
                cell.firstCrossing(position, gridDirection, java::Math::min(exit, farT) - t, inside);
            if ( crossing < none ) {
                return t + crossing;
            }
        }
        else {
            const double jump = t + java::Math::abs(cell.evaluate(position)) * jumpScale;
            jumped = jump > exit;
            t = jumped ? jump : t;
        }
        if ( !jumped ) {
            t = exit;
            index[axis] += d[axis] > 0 ? 1 : -1;
            if ( index[axis] < 0 || index[axis] > size[axis] - 2 ) {
                break;
            }
        }
    }
    return none;
}

/**
The field divided by its Lipschitz constant ([HART1996a], theorem 1). Outside
the samples, all the surface is on the other side of the nearest sampled point,
whose own distance is known: both are the sides of a triangle whose angle there
is not acute.
*/
double VoxelDistanceField::signedDistance(const Vector3Dd& point) const
{
    if ( empty ) {
        return java::Double::POSITIVE_INFINITY;
    }
    const double distance = fieldAt(point) / lipschitzConstant;
    const double outside = locate(point).outside;
    return outside > 0 ? java::Math::sqrt(distance * distance + outside * outside) : distance;
}

int VoxelDistanceField::getSizeInBytes() const
{
    return (int)(sizeof(VoxelDistanceField) + samples.size() * sizeof(float));
}
