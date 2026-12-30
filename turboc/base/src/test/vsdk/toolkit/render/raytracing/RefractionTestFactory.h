#ifndef __REFRACTION_TEST_FACTORY__
#define __REFRACTION_TEST_FACTORY__

#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/volume/Sphere.h"
#include "vsdk/toolkit/environment/material/SimpleMaterial.h"
#include "vsdk/toolkit/environment/scene/SimpleBody.h"

// Bodies and materials shared by the tests of the refraction.

inline SimpleBody* createSphere(const Vector3Dd& position, const SimpleMaterial& material)
{
    SimpleBody* body = new SimpleBody();
    body->setGeometry(new Sphere(1.0));
    body->setPosition(position);
    body->setRotation(Matrix4x4d());
    body->setRotationInverse(Matrix4x4d());
    body->setMaterial(new SimpleMaterial(material));
    return body;
}

inline SimpleMaterial glass(double kt)
{
    SimpleMaterial m;
    return m.withRefractionCoefficient(kt).withIndexOfRefraction(1.5);
}

#endif
