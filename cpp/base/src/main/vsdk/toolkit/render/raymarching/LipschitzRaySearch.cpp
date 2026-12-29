#include "java/lang/Math.h"
#include "vsdk/toolkit/environment/geometry/element/LipschitzField.h"
#include "vsdk/toolkit/render/raymarching/LipschitzRaySearch.h"

RayRootSearch::Inclusion LipschitzRaySearch::test(double lowT, double highT, bool crosses, double& outMiddleValue)
{
    const double middleT = 0.5 * (lowT + highT);
    const Vector3Dd middle = pointAt(middleT);
    const double radius = 0.5 * (highT - lowT) * speed;
    outMiddleValue = valueAt(middleT);
    if ( !crosses && java::Math::abs(outMiddleValue) > field.lipschitzConstant(middle, radius) * radius ) {
        return Inclusion::NONE; // Equation 8
    }
    // Equation 9, with G = gradient bound * speed^2
    return java::Math::abs(slopeAt(middleT)) > field.gradientLipschitzConstant(middle, radius) * speed * radius ?
        Inclusion::MONOTONIC : Inclusion::UNKNOWN;
}
