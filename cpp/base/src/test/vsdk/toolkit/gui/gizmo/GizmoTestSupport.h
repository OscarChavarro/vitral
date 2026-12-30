#ifndef __GIZMO_TEST_SUPPORT__
#define __GIZMO_TEST_SUPPORT__

#include <gtest/gtest.h>

#include <initializer_list>
#include <vector>

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/camera/Camera.h"

/*
Helpers of the gizmo tests, for the places where the interface of the C++
port differs from the Java one (output parameters, `java::ArrayList`).
*/

/// Java's `camera.projectPointUsingRayMethod(point)`
inline Vector3Dd projectToPixel(Camera& camera, const Vector3Dd& point)
{
    Vector3Dd pixel;

    EXPECT_TRUE(camera.projectPointUsingRayMethod(point, &pixel));
    return pixel;
}

/// Java's `a.equals(b)`
inline bool sameColor(const ColorRgb& a, const ColorRgb& b)
{
    return a.r() == b.r() && a.g() == b.g() && a.b() == b.b();
}

template <class T>
std::vector<T> toVector(const java::ArrayList<T>& list)
{
    std::vector<T> result;

    for ( long i = 0; i < list.size(); i++ ) {
        result.push_back(list.get(i));
    }
    return result;
}

#endif
