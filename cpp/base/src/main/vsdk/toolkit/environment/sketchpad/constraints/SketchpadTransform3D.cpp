#include <cmath>

#include "vsdk/toolkit/environment/sketchpad/constraints/SketchpadTransform3D.h"
#include "vsdk/toolkit/environment/sketchpad/model/SketchpadEntity.h"

SketchpadTransform3D::SketchpadTransform3D()
{
    for ( int i = 0; i < 9; i++ ) {
        linearPart[i] = i % 4 == 0 ? 1.0 : 0.0;
    }
    translation[0] = translation[1] = translation[2] = 0.0;
}

SketchpadTransform3D::SketchpadTransform3D(const SketchpadEntity &instance)
{
    const double rx = instance.getValue(3);
    const double ry = instance.getValue(4);
    const double rz = instance.getValue(5);
    const double angleSquared = rx * rx + ry * ry + rz * rz;
    const double angle = std::sqrt(angleSquared);
    // Rodrigues: I + a K + b K^2, with the limits of a and b at 0
    const double a = angle < 1e-6 ? 1.0 - angleSquared / 6.0 : std::sin(angle) / angle;
    const double b = angle < 1e-6 ? 0.5 - angleSquared / 24.0 : (1.0 - std::cos(angle)) / angleSquared;
    const double scale = std::exp(instance.getValue(6));
    linearPart[0] = scale * (1.0 - b * (ry * ry + rz * rz));
    linearPart[1] = scale * (b * rx * ry - a * rz);
    linearPart[2] = scale * (b * rx * rz + a * ry);
    linearPart[3] = scale * (b * rx * ry + a * rz);
    linearPart[4] = scale * (1.0 - b * (rx * rx + rz * rz));
    linearPart[5] = scale * (b * ry * rz - a * rx);
    linearPart[6] = scale * (b * rx * rz - a * ry);
    linearPart[7] = scale * (b * ry * rz + a * rx);
    linearPart[8] = scale * (1.0 - b * (rx * rx + ry * ry));
    for ( int i = 0; i < 3; i++ ) {
        translation[i] = instance.getValue(i);
    }
}

Vector3Dd
SketchpadTransform3D::transform(double x, double y, double z) const
{
    return Vector3Dd(linearPart[0] * x + linearPart[1] * y + linearPart[2] * z + translation[0],
        linearPart[3] * x + linearPart[4] * y + linearPart[5] * z + translation[1],
        linearPart[6] * x + linearPart[7] * y + linearPart[8] * z + translation[2]);
}

SketchpadTransform3D
SketchpadTransform3D::compose(const SketchpadTransform3D &inner) const
{
    SketchpadTransform3D result;
    for ( int i = 0; i < 3; i++ ) {
        for ( int j = 0; j < 3; j++ ) {
            result.linearPart[3 * i + j] = linearPart[3 * i] * inner.linearPart[j] +
                linearPart[3 * i + 1] * inner.linearPart[3 + j] +
                linearPart[3 * i + 2] * inner.linearPart[6 + j];
        }
    }
    const Vector3Dd moved = transform(inner.translation[0], inner.translation[1], inner.translation[2]);
    result.translation[0] = moved.x();
    result.translation[1] = moved.y();
    result.translation[2] = moved.z();
    return result;
}
