#include <math.h>
#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include "vsdk/toolkit/environment/geometry/element/RayHit.h"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"
#include "vsdk/toolkit/environment/geometry/volume/Arrow.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidValidationEngine.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidFace.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidHalfEdge.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidLoop.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidVertex.h"

// Boundary representation of an arrow along +Z: a cylinder from z = 0 and a
// cone on top of it.
static const double PI = 3.14159265358979323846;

// Volume with sign: positive when the faces look outwards.
static double brepVolume(PolyhedralBoundedSolid *solid, double *maximumZ) {
    double sum = 0;
    *maximumZ = -1.0e300;
    for ( long i = 0; i < solid->getPolygonsList().size(); i++ ) {
        _PolyhedralBoundedSolidFace *face = solid->getPolygonsList().get(i);
        for ( long j = 0; j < face->getBoundariesList().size(); j++ ) {
            _PolyhedralBoundedSolidHalfEdge *first = face->getBoundariesList().get(j)->getBoundaryStartHalfEdge();
            _PolyhedralBoundedSolidHalfEdge *he = first;
            do {
                const Vector3Dd a = he->getStartingVertex()->getPosition();
                const Vector3Dd b = he->next()->getStartingVertex()->getPosition();
                sum += first->getStartingVertex()->getPosition().dotProduct(a.crossProduct(b)) / 6.0;
                if ( a.z() > *maximumZ ) *maximumZ = a.z();
                he = he->next();
            } while ( he != first );
        }
    }
    return sum;
}

TEST(ArrowTest, ExportsTheVolumeOfTheArrowWithAnyDivisions) {
    // Base radius, head radius and divisions along the axis
    const double cases[6][3] = {{0.5, 1, 1}, {0.5, 1, 3}, {1, 0.5, 1}, {1, 0.5, 4}, {1, 1, 1}, {1, 1, 3}};
    for ( int i = 0; i < 6; i++ ) {
        // 1. Arrange
        const double base = cases[i][0], head = cases[i][1];
        Arrow arrow(2, 3, base, head);
        const double volume = PI*(2*base*base + head*head);
        double maximumZ;

        // Action
        PolyhedralBoundedSolid *solid = arrow.exportToPolyhedralBoundedSolid(60, (int)cases[i][2]);

        // Assert
        EXPECT_TRUE(PolyhedralBoundedSolidValidationEngine::validateIntermediate(solid, FALSE));
        EXPECT_NEAR(volume, brepVolume(solid, &maximumZ), 0.01*volume);
        EXPECT_NEAR(5.0, maximumZ, 1.0e-9);
        delete solid;
    }
}

TEST(ArrowTest, given_anyCrossingOfARay_when_theExtraInformationIsAsked_then_itIsThatOfItsDistance) {
    // Origin and direction of the ray, distance, point and normal there: both
    // sides of the cylinder and of the head, tip, base and ring
    const double cases[7][13] = {
        {5, 0, 1, -1, 0, 0, 4.5, 0.5, 0, 1, 1, 0, 0},
        {5, 0, 1, -1, 0, 0, 5.5, -0.5, 0, 1, -1, 0, 0},
        {5, 0, 3, -1, 0, 0, 4.5, 0.5, 0, 3, 2, 0, 1},
        {5, 0, 3, -1, 0, 0, 5.5, -0.5, 0, 3, -2, 0, 1},
        {0.25, 0, 9, 0, 0, -1, 5.5, 0.25, 0, 3.5, 2, 0, 1},
        {0.25, 0, 9, 0, 0, -1, 9, 0.25, 0, 0, 0, 0, -1},
        {0.75, 0, 9, 0, 0, -1, 7, 0.75, 0, 2, 0, 0, -1}};
    for ( int i = 0; i < 7; i++ ) {
        // 1. Arrange
        const Arrow arrow(2, 2, 0.5, 1);
        const double *c = cases[i];
        const Ray ray(Vector3Dd(c[0], c[1], c[2]), Vector3Dd(c[3], c[4], c[5]));
        RayHit detail;

        // Action
        arrow.doExtraInformation(ray, c[6], &detail);

        // Assert
        EXPECT_NEAR(0, detail.getPoint().subtract(Vector3Dd(c[7], c[8], c[9])).length(), 1e-9);
        EXPECT_NEAR(0, detail.getNormal().subtract(Vector3Dd(c[10], c[11], c[12]).normalized()).length(), 1e-9);
        EXPECT_NEAR(c[6], detail.getRay()->getT(), 1e-9);
    }
}

TEST(ArrowTest, given_aRayFromInside_when_itReachesBothPartsAtOnce_then_thereIsAHit) {
    // 1. Arrange
    const Arrow arrow(2, 2, 0.5, 1);
    const Ray ray(Vector3Dd(0.25, 0, 1), Vector3Dd(0, 0, 1));
    RayHit hit;

    // Action
    Ray *hitRay = arrow.doIntersectionFirstHit(ray);
    const BOOLEAN found = arrow.doIntersectionFirstHit(ray, &hit);

    // Assert
    ASSERT_TRUE(found);
    ASSERT_TRUE(hitRay != NULL);
    EXPECT_NEAR(1, hitRay->getT(), 1e-9);
    EXPECT_NEAR(1, hit.getRay()->getT(), 1e-9);
    delete hitRay;
}

VITRAL_TEST_MAIN()
