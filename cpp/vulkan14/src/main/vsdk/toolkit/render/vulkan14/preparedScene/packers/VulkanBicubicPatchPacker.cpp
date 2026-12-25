#include "java/lang/Double.h"
#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/BinnedSahHierarchy.h"
#include "vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/TriangleAccelerationStructure.h"
#include "vsdk/toolkit/environment/geometry/surface/ParametricBiCubicPatch.h"
#include "vsdk/toolkit/render/vulkan14/preparedScene/VulkanGeometryTables.h"
#include "vsdk/toolkit/render/vulkan14/preparedScene/VulkanGeometryType.h"
#include "vsdk/toolkit/render/vulkan14/preparedScene/packers/VulkanBezierNet.h"
#include "vsdk/toolkit/render/vulkan14/preparedScene/packers/VulkanBicubicPatchPacker.h"

// The subdivision of `_ParametricBiCubicPatchIntersector`: the grid that it
// builds gives the silhouette of the patch, so it is the same one here
static const double RELATIVE_FLATNESS = 1.0e-3;
static const int MINIMUM_DEPTH = 2;
static const int MAXIMUM_DEPTH = 7;

/**
Distance of the net to the bilinear patch of its corners, plus the one of that
patch to the two triangles of the corners
*/
static double
computeFlatness(const VulkanBezierNet &net)
{
    const Vector3Dd &p00 = net.getPoint(0, 0);
    const Vector3Dd &p01 = net.getPoint(0, 3);
    const Vector3Dd &p10 = net.getPoint(3, 0);
    const Vector3Dd &p11 = net.getPoint(3, 3);
    double distance = 0.0;
    for (int i = 0; i < 4; i++) {
        const double a = i / 3.0;
        for (int j = 0; j < 4; j++) {
            const double b = j / 3.0;
            const Vector3Dd bilinear = p00.multiply((1.0 - a) * (1.0 - b))
                .add(p01.multiply((1.0 - a) * b))
                .add(p10.multiply(a * (1.0 - b)))
                .add(p11.multiply(a * b));
            distance =
                java::Math::max(distance, net.getPoint(i, j).subtract(bilinear).length());
        }
    }
    return distance + p00.subtract(p01).subtract(p10).add(p11).multiply(0.25).length();
}

static int
computeDepth(const VulkanBezierNet &net, int depth, double tolerance)
{
    if (depth >= MAXIMUM_DEPTH || computeFlatness(net) < tolerance) {
        return depth;
    }
    VulkanBezierNet halves[2];
    net.splitU(halves[0], halves[1]);
    int deepest = depth;
    for (int i = 0; i < 2 && deepest < MAXIMUM_DEPTH; i++) {
        VulkanBezierNet quarters[2];
        halves[i].splitV(quarters[0], quarters[1]);
        for (int j = 0; j < 2 && deepest < MAXIMUM_DEPTH; j++) {
            deepest = java::Math::max(deepest, computeDepth(quarters[j], depth + 1, tolerance));
        }
    }
    return deepest;
}

/** Radius of the sphere around the mean of the control points */
static double
computeRadius(const VulkanBezierNet &net)
{
    Vector3Dd center(0.0, 0.0, 0.0);
    for (int k = 0; k < 16; k++) {
        center = center.add(net.getPoint(k / 4, k % 4));
    }
    center = center.multiply(1.0 / 16.0);
    double radius = 0.0;
    for (int k = 0; k < 16; k++) {
        radius = java::Math::max(radius, net.getPoint(k / 4, k % 4).subtract(center).length());
    }
    return radius;
}

/**
Points and boxes of the cells of a piece of the grid
@param row, column first cell of the piece, of size x size cells
@param cells of a side of the whole grid
*/
static void
collectCells(const VulkanBezierNet &net, int row, int column, int size, int cells,
    java::ArrayList<Vector3Dd> &points, java::ArrayList<double> &boxes)
{
    if (size > 1) {
        const int half = size / 2;
        VulkanBezierNet halves[2];
        net.splitU(halves[0], halves[1]);
        for (int i = 0; i < 2; i++) {
            VulkanBezierNet quarters[2];
            halves[i].splitV(quarters[0], quarters[1]);
            for (int j = 0; j < 2; j++) {
                collectCells(quarters[j], row + i * half, column + j * half, half, cells, points,
                    boxes);
            }
        }
        return;
    }
    for (int k = 0; k < 4; k++) {
        const int i = k / 2;
        const int j = k % 2;
        points.set(static_cast<long int>(row + i) * (cells + 1) + column + j,
            net.getPoint(3 * i, 3 * j));
    }
    // The net holds the triangles and the surface
    double minimum[3];
    double maximum[3];
    for (int a = 0; a < 3; a++) {
        minimum[a] = java::Double::MAX_VALUE;
        maximum[a] = -java::Double::MAX_VALUE;
    }
    for (int k = 0; k < 16; k++) {
        const Vector3Dd &point = net.getPoint(k / 4, k % 4);
        const double p[3] = {point.x(), point.y(), point.z()};
        for (int a = 0; a < 3; a++) {
            minimum[a] = java::Math::min(minimum[a], p[a]);
            maximum[a] = java::Math::max(maximum[a], p[a]);
        }
    }
    TriangleAccelerationStructure::padBox(minimum, maximum);
    const long int box = 6L * (static_cast<long int>(row) * cells + column);
    for (int a = 0; a < 3; a++) {
        boxes.set(box + a, minimum[a]);
        boxes.set(box + 3 + a, maximum[a]);
    }
}

bool
VulkanBicubicPatchPacker::pack(const Geometry &geometry, VulkanGeometryTables &tables) const
{
    const ParametricBiCubicPatch *patch = dynamic_cast<const ParametricBiCubicPatch *>(&geometry);
    if (patch == nullptr) {
        return false;
    }
    VulkanBezierNet net;
    for (int k = 0; k < 16; k++) {
        Vector3Dd point;
        if (!patch->getBezierControlPoint(k / 4, k % 4, point)) {
            return false;
        }
        net.setPoint(k / 4, k % 4, point);
    }
    const double tolerance = java::Math::max(
        RELATIVE_FLATNESS * computeRadius(net), VSDK::EPSILON * VSDK::EPSILON);
    const int cells = 1 << java::Math::max(MINIMUM_DEPTH, computeDepth(net, 0, tolerance));

    java::ArrayList<Vector3Dd> points;
    java::ArrayList<double> boxes;
    for (long int i = 0; i < static_cast<long int>(cells + 1) * (cells + 1); i++) {
        points.add(Vector3Dd());
    }
    for (long int i = 0; i < 6L * cells * cells; i++) {
        boxes.add(0.0);
    }
    collectCells(net, 0, 0, cells, cells, points, boxes);

    const int record = tables.beginGeometry(VulkanGeometryType::BICUBIC_PATCH);
    for (int k = 0; k < 16; k++) {
        tables.addVector(net.getPoint(k / 4, k % 4));
    }
    for (long int i = 0; i < points.size(); i++) {
        tables.addVector(points.get(i));
    }
    BinnedSahHierarchy hierarchy;
    hierarchy.build(boxes, 2);
    tables.addInteger(cells);
    const java::ArrayList<int> &order = hierarchy.getPrimitiveOrder();
    for (long int i = 0; i < order.size(); i++) {
        tables.addInteger(order.get(i));
    }
    tables.setHierarchy(record, tables.addHierarchy(hierarchy, 0));
    return true;
}
