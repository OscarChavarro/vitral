#include <cstdio>

#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"

#include "model/PolyhedralScene.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/fixtures/SimpleTestGeometryLibrary.h"
#include "vsdk/toolkit/environment/geometry/volume/Box.h"
#include "vsdk/toolkit/environment/geometry/volume/Cone.h"
#include "vsdk/toolkit/environment/geometry/volume/Sphere.h"
#include "vsdk/toolkit/environment/geometry/volume/Torus.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.h"
#include "vsdk/toolkit/environment/scene/SimpleBody.h"

PolyhedralScene::PolyhedralScene()
{
}

PolyhedralScene::~PolyhedralScene()
{
    clear();
}

SimpleBody *
PolyhedralScene::addSolid(PolyhedralBoundedSolid *solid,
    const Vector3Dd &position, const Matrix4x4d &rotation, const Vector3Dd &scale)
{
    if (solid == nullptr) {
        return nullptr;
    }
    SimpleBody *body = new SimpleBody();
    // setGeometry gives the solid to the body: SceneSolid deletes it
    body->setGeometry(solid);
    body->setPosition(position);
    body->setRotation(rotation);
    body->setScale(scale);
    bodies.add(body);
    return body;
}

java::ArrayList<SimpleBody *> &
PolyhedralScene::getBodies()
{
    return bodies;
}

void
PolyhedralScene::clear()
{
    for (long int i = 0; i < bodies.size(); i++) {
        delete bodies.get(i);
    }
    bodies.clear();
}

void
PolyhedralScene::createDefaultScene()
{
    const double degToRad = java::Math::PI / 180.0;
    const Matrix4x4d identity = Matrix4x4d().identity();

    // Ground slab: its far edges are hidden by every object
    Box ground(9.0, 7.0, 0.15);
    addSolid(ground.exportToPolyhedralBoundedSolid(), Vector3Dd(0.0, 0.0, -0.075),
        identity, Vector3Dd(1.0, 1.0, 1.0));

    // [APPE1967] figure 7 test object: two shells, 54 vertices, 84 edges
    PolyhedralBoundedSolid *appel = nullptr;
    try {
        appel = SimpleTestGeometryLibrary::createTestObjectAPPE1967_3();
    }
    catch (...) {
        fprintf(stderr, "APPE1967 test object could not be built; skipped\n");
        appel = nullptr;
    }
    if (appel != nullptr) {
        addSolid(appel, Vector3Dd(-3.2, -2.2, 0.0),
            identity.axisRotation(20.0 * degToRad, 0.0, 0.0, 1.0),
            Vector3Dd(2.4, 2.4, 2.4));
    }

    Box box(1.6, 1.6, 1.6);
    addSolid(box.exportToPolyhedralBoundedSolid(), Vector3Dd(1.6, -2.2, 0.8),
        identity.axisRotation(35.0 * degToRad, 0.0, 0.0, 1.0),
        Vector3Dd(1.0, 1.0, 1.0));

    Sphere sphere(1.15);
    addSolid(sphere.exportToPolyhedralBoundedSolid(16, 10),
        Vector3Dd(1.4, 0.9, 1.15), identity, Vector3Dd(1.0, 1.0, 1.0));

    Cone cone(0.9, 0.0, 2.2);
    addSolid(cone.exportToPolyhedralBoundedSolid(14, 1, true),
        Vector3Dd(-1.2, 2.2, 0.0), identity, Vector3Dd(1.0, 1.0, 1.0));

    // In front, apart from the APPE1967 object (which it used to cross) and
    // from the other solids: the footprints on the ground are at least 0.15
    // apart, and nothing stands between it and the default camera
    Torus torus(0.87, 0.28);
    addSolid(torus.exportToPolyhedralBoundedSolid(18, 8),
        Vector3Dd(3.2, -0.8, 0.28), identity, Vector3Dd(1.0, 1.0, 1.0));
}
