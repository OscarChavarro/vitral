#include "java/util/ArrayList.txx"

#include "support/GeometryDifference.h"
#include "support/SolidInCsg.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/environment/geometry/volume/Sphere.h"
#include "vsdk/toolkit/environment/scene/csg/CsgBody.h"

void
SolidInCsg::check(const char *name, Geometry *geometry, int flags, double allowedFraction)
{
    const CsgBodyEvaluator evaluators[2] = {
        CsgBodyEvaluator::ROTH, CsgBodyEvaluator::CROSSING_MEMBERSHIP};
    const CsgOperation operations[4] = {CsgOperation::UNION, CsgOperation::INTERSECTION,
        CsgOperation::DIFFERENCE, CsgOperation::DIFFERENCE};
    for (int i = 0; i < 8; i++) {
        SimpleBody *solid = new SimpleBody();
        solid->setGeometryReference(geometry);
        const Matrix4x4d forward = Matrix4x4d().translation(0.1, -0.2, -0.3)
            .multiply(Matrix4x4d().axisRotation(0.5, 0.0, 0.6, 0.8))
            .multiply(Matrix4x4d().scale(1.0, 1.2, 0.9));
        solid->setAffinePlacement(forward, forward.inverse());
        SimpleBody *sphere = new SimpleBody();
        sphere->setGeometry(new Sphere(0.8));
        sphere->setPosition(Vector3Dd(0.4, 0.3, 0.5));

        CsgBody *body = new CsgBody(operations[i % 4], evaluators[i / 4]);
        const bool isSubtracted = i % 4 == 3;
        body->addLeaf(0, isSubtracted ? sphere : solid);
        body->addLeaf(0, isSubtracted ? solid : sphere);
        GeometryDifference::checkBody(name, body, flags, allowedFraction);
    }
    delete geometry;
}
