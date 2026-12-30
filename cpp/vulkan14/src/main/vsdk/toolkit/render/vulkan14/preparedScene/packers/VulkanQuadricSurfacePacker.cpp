#include "java/lang/Double.h"

#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/volume/QuadricSurface.h"
#include "vsdk/toolkit/render/vulkan14/preparedScene/VulkanGeometryTables.h"
#include "vsdk/toolkit/render/vulkan14/preparedScene/VulkanGeometryType.h"
#include "vsdk/toolkit/render/vulkan14/preparedScene/packers/VulkanQuadricSurfacePacker.h"

/**
Point where the gradient 2 M p + l is zero, or almost: the solution of
(M M + e I) p = -M l / 2, whose small e keeps p close to the origin along the
directions in which the quadric has no center, or has it very far away.
*/
Vector3Dd
VulkanQuadricSurfacePacker::findCenter(const QuadricSurface &quadric)
{
    const Vector3Dd rows[3] = {
        Vector3Dd(quadric.getSquareX(), 0.5 * quadric.getMixedXY(), 0.5 * quadric.getMixedXZ()),
        Vector3Dd(0.5 * quadric.getMixedXY(), quadric.getSquareY(), 0.5 * quadric.getMixedYZ()),
        Vector3Dd(0.5 * quadric.getMixedXZ(), 0.5 * quadric.getMixedYZ(), quadric.getSquareZ())};
    const double trace =
        rows[0].dotProduct(rows[0]) + rows[1].dotProduct(rows[1]) + rows[2].dotProduct(rows[2]);
    if (!(trace > 0.0)) {
        return Vector3Dd(0.0, 0.0, 0.0);
    }
    const double damping = 1.0e-4 * trace;
    const Vector3Dd linear = quadric.linearCoefficients();
    const Vector3Dd right = Vector3Dd(rows[0].dotProduct(linear), rows[1].dotProduct(linear),
        rows[2].dotProduct(linear)).multiply(-0.5);
    Vector3Dd square[3];
    for (int i = 0; i < 3; i++) {
        square[i] = Vector3Dd(rows[i].dotProduct(rows[0]) + (i == 0 ? damping : 0.0),
            rows[i].dotProduct(rows[1]) + (i == 1 ? damping : 0.0),
            rows[i].dotProduct(rows[2]) + (i == 2 ? damping : 0.0));
    }
    // The matrix is symmetric: its rows are its columns (Cramer)
    const Vector3Dd c12 = square[1].crossProduct(square[2]);
    const Vector3Dd c20 = square[2].crossProduct(square[0]);
    const Vector3Dd c01 = square[0].crossProduct(square[1]);
    return Vector3Dd(right.dotProduct(c12), right.dotProduct(c20), right.dotProduct(c01))
        .multiply(1.0 / square[0].dotProduct(c12));
}

bool
VulkanQuadricSurfacePacker::pack(const Geometry &geometry, VulkanGeometryTables &tables) const
{
    const QuadricSurface *quadric = dynamic_cast<const QuadricSurface *>(&geometry);
    if (quadric == nullptr) {
        return false;
    }
    const Vector3Dd center = findCenter(*quadric);
    const Vector3Dd linear = quadric->gradient(center);
    const double constant = quadric->evaluate(center);
    if (!java::Double::isFinite(constant + linear.x() + linear.y() + linear.z())) {
        return false;
    }
    tables.beginGeometry(VulkanGeometryType::QUADRIC);
    tables.addVector(quadric->squareCoefficients());
    tables.addVector(quadric->mixedCoefficients());
    tables.addVector(linear);
    tables.addNumber(constant);
    tables.addVector(center);
    return true;
}
