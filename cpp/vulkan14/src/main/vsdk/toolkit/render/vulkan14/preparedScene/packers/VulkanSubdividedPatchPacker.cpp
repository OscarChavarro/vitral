#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"

#include "vsdk/toolkit/environment/geometry/surface/SubdividedBezierPatch.h"
#include "vsdk/toolkit/render/vulkan14/preparedScene/VulkanGeometryTables.h"
#include "vsdk/toolkit/render/vulkan14/preparedScene/VulkanGeometryType.h"
#include "vsdk/toolkit/render/vulkan14/preparedScene/packers/VulkanBezierNet.h"
#include "vsdk/toolkit/render/vulkan14/preparedScene/packers/VulkanSubdividedPatchPacker.h"
#include "vsdk/toolkit/render/vulkan14/preparedScene/packers/VulkanTriangleMeshPacker.h"

/** Unit normal of a triangle, as `SubdividedBezierPatch::trianglePlane` */
static bool
computePlane(const Vector3Dd &v1, const Vector3Dd &v2, const Vector3Dd &v3, Vector3Dd &outNormal)
{
    const Vector3Dd normal = v1.subtract(v2).crossProduct(v3.subtract(v2));
    const double length = normal.length();
    if (length < SubdividedBezierPatch::DEGENERACY_EPSILON) {
        return false;
    }
    outNormal = Vector3Dd(normal.x() / length, normal.y() / length, normal.z() / length);
    return true;
}

/**
The constant of the interpolation of a smooth patch (`subdividedPatch.glsl`):
(v1 - v2)/(v3 - v2) in the longest coordinate of that edge
*/
static double
computeEdgeTerm(const Vector3Dd &v1, const Vector3Dd &v2, const Vector3Dd &v3)
{
    const Vector3Dd edge = v3.subtract(v2);
    const Vector3Dd side = v1.subtract(v2);
    const double x = java::Math::abs(edge.x());
    const double y = java::Math::abs(edge.y());
    const double z = java::Math::abs(edge.z());
    if (x > y && x > z) {
        return side.x() / edge.x();
    }
    if (!(x > y) && y > z) {
        return side.y() / edge.y();
    }
    return side.z() / edge.z();
}

void
VulkanSubdividedPatchPacker::Triangles::add(
    const Vector3Dd &v1, const Vector3Dd &v2, const Vector3Dd &v3)
{
    Vector3Dd plane;
    if (computePlane(v1, v2, v3, plane)) {
        add({v1, v2, v3}, {plane, plane, plane}, plane);
    }
}

void
VulkanSubdividedPatchPacker::Triangles::add(
    const Vector3Dd (&v)[3], const Vector3Dd (&n)[3], const Vector3Dd &plane)
{
    for (int k = 0; k < 3; k++) {
        positions.add(v[k].x());
        positions.add(v[k].y());
        positions.add(v[k].z());
        normals.add(n[k].x());
        normals.add(n[k].y());
        normals.add(n[k].z());
    }
    data.add(computeEdgeTerm(v[0], v[1], v[2]));
    data.add(plane.x());
    data.add(plane.y());
    data.add(plane.z());
    data.add(0.0);
    data.add(0.0);
}

long int
VulkanSubdividedPatchPacker::Triangles::size() const
{
    return positions.size() / 9;
}

void
VulkanSubdividedPatchPacker::Triangles::write(bool isSmooth, VulkanGeometryTables &tables) const
{
    VulkanTriangleMeshPacker::packTriangles(
        positions, normals, data, tables, isSmooth, VulkanGeometryType::SUBDIVIDED_PATCH);
}

void
VulkanSubdividedPatchPacker::addGrid(const SubdividedBezierPatch &patch, Triangles &triangles)
{
    const int rows = patch.getUSteps();
    const int columns = patch.getVSteps();
    const bool isSmooth = patch.getSubdivision() == BezierPatchSubdivision::SmoothGrid;
    for (int i = 0; i < rows; i++) {
        for (int j = 0; j < columns; j++) {
            // Corners (i, j), (i + 1, j), (i, j + 1) and (i + 1, j + 1)
            Vector3Dd v[4];
            Vector3Dd n[4];
            for (int k = 0; k < 4; k++) {
                const double s = static_cast<double>(i + k % 2) / rows;
                const double t = static_cast<double>(j + k / 2) / columns;
                v[k] = patch.evaluate(s, t);
                if (isSmooth) {
                    n[k] = patch.evaluateNormal(s, t);
                }
            }
            if (!isSmooth) {
                triangles.add(v[0], v[2], v[1]);
                triangles.add(v[1], v[2], v[3]);
                continue;
            }
            Vector3Dd plane;
            if (computePlane(v[0], v[2], v[1], plane)) {
                for (int k = 0; k < 3; k++) {
                    if (n[k].dotProduct(plane) < 0.0) {
                        n[k] = n[k].multiply(-1.0);
                    }
                }
                triangles.add({v[0], v[2], v[1]}, {n[0], n[2], n[1]}, plane);
            }
            if (computePlane(v[1], v[2], v[3], plane)) {
                // PovRay replaces, rather than turns, these normals
                for (int k = 1; k < 4; k++) {
                    if (n[k].dotProduct(plane) > 0.0) {
                        n[k] = n[k - 1].multiply(-1.0);
                    }
                }
                triangles.add({v[1], v[2], v[3]}, {n[1], n[2], n[3]}, plane);
            }
        }
    }
}

/**
Whether the net is nearer than the flatness of the patch to the plane of its
corners, as `SubdividedBezierPatch::isFlatEnough`
*/
static bool
isFlat(const VulkanBezierNet &net, double flatness)
{
    const double epsilon = SubdividedBezierPatch::DEGENERACY_EPSILON;
    const Vector3Dd &a = net.getPoint(0, 0);
    Vector3Dd b = net.getPoint(0, 3);
    const Vector3Dd &c = net.getPoint(3, 0);
    if (a.subtract(b).length() < epsilon) {
        b = net.getPoint(3, 3);
    }
    Vector3Dd plane;
    if (a.subtract(b).length() < epsilon || b.subtract(c).length() < epsilon ||
        !computePlane(a, b, c, plane)) {
        return false;
    }
    double distance = 0.0;
    for (int k = 0; k < 16; k++) {
        distance = java::Math::max(distance,
            java::Math::abs(net.getPoint(k / 4, k % 4).subtract(a).dotProduct(plane)));
    }
    return distance < flatness;
}

void
VulkanSubdividedPatchPacker::addPieces(const SubdividedBezierPatch &patch,
    const VulkanBezierNet &net, int depth, Triangles &triangles)
{
    if (triangles.size() > MAXIMUM_TRIANGLES) {
        return;
    }
    const bool splitsV = depth < patch.getUSteps();
    const bool splitsU = depth < patch.getVSteps();
    const bool isLast = !splitsU && !splitsV;
    const bool isPieceFlat = isFlat(net, patch.getFlatness());
    if (isPieceFlat || isLast) {
        const Vector3Dd &c0 = net.getPoint(0, 0);
        const Vector3Dd &c1 = net.getPoint(0, 3);
        const Vector3Dd &c2 = net.getPoint(3, 3);
        const Vector3Dd &c3 = net.getPoint(3, 0);
        triangles.add(c0, c1, c2);
        triangles.add(c0, c2, c3);
    }
    // Without a tree, PovRay tests a flat piece and still subdivides it
    if (isLast ||
        (isPieceFlat && patch.getSubdivision() == BezierPatchSubdivision::AdaptiveTree)) {
        return;
    }
    // As the CPU: the steps in u bound the cuts in v, and the other way round
    VulkanBezierNet halves[2];
    if (splitsV) {
        net.splitV(halves[0], halves[1]);
    }
    else {
        halves[0] = net;
    }
    for (int i = 0; i < (splitsV ? 2 : 1); i++) {
        if (!splitsU) {
            addPieces(patch, halves[i], depth + 1, triangles);
            continue;
        }
        VulkanBezierNet low;
        VulkanBezierNet high;
        halves[i].splitU(low, high);
        // The second half in u goes first
        addPieces(patch, high, depth + 1, triangles);
        addPieces(patch, low, depth + 1, triangles);
    }
}

bool
VulkanSubdividedPatchPacker::pack(const Geometry &geometry, VulkanGeometryTables &tables) const
{
    const SubdividedBezierPatch *patch = dynamic_cast<const SubdividedBezierPatch *>(&geometry);
    if (patch == nullptr) {
        return false;
    }
    const BezierPatchSubdivision subdivision = patch->getSubdivision();
    Triangles triangles;
    if (subdivision == BezierPatchSubdivision::Adaptive ||
        subdivision == BezierPatchSubdivision::AdaptiveTree) {
        VulkanBezierNet net;
        for (int k = 0; k < 16; k++) {
            net.setPoint(k / 4, k % 4, patch->getControlPoint(k / 4, k % 4));
        }
        addPieces(*patch, net, 0, triangles);
    }
    else if (2L * patch->getUSteps() * patch->getVSteps() <= MAXIMUM_TRIANGLES) {
        addGrid(*patch, triangles);
    }
    else {
        return false;
    }
    if (triangles.size() > MAXIMUM_TRIANGLES) {
        return false;
    }
    triangles.write(subdivision == BezierPatchSubdivision::SmoothGrid, tables);
    return true;
}
