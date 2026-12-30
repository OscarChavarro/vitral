package vsdk.toolkit.environment.geometry.volume;

import java.util.ArrayList;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.mathCore.linealAlgebra.Matrix4x4d;
import vsdk.toolkit.mathCore.linealAlgebra.Vector2Dd;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.common.memoryManagement.ArrayAllocator;
import vsdk.toolkit.common.memoryManagement.HeapArrayAllocator;
import vsdk.toolkit.environment.geometry.Geometry;
import vsdk.toolkit.environment.geometry.element.GeometryBounds;
import vsdk.toolkit.environment.geometry.element.GeometryContainment;
import vsdk.toolkit.environment.geometry.element.Ray;
import vsdk.toolkit.environment.geometry.element.RayBoundary;
import vsdk.toolkit.environment.geometry.element.RayCrossingKind;
import vsdk.toolkit.environment.geometry.element.RayCrossingQuery;
import vsdk.toolkit.environment.geometry.element.RayCrossingSupport;
import vsdk.toolkit.environment.geometry.element.RayCrossingTestCollector;
import vsdk.toolkit.environment.geometry.element.RayFirstHitStatus;
import vsdk.toolkit.environment.geometry.element.RayHit;
import vsdk.toolkit.environment.geometry.element.RayInstanceStep;
import vsdk.toolkit.environment.geometry.element.RaySolidClassification;
import vsdk.toolkit.environment.geometry.element.RaySolidQueryStatus;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolid;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolidValidationEngine;
import vsdk.toolkit.environment.scene.SimpleBody;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.assertThatThrownBy;
import static org.assertj.core.api.Assertions.within;

/**
What every solid answers to the same questions: where a point is, its limits,
its copies, the queries it does not support, and the detail of a boundary.
*/
class SolidContractTest
{
    private static final double INFINITE = Double.POSITIVE_INFINITY;

    private static ArrayList<Vector2Dd> createBase(double x[], double y[], int n)
    {
        ArrayList<Vector2Dd> base = new ArrayList<Vector2Dd>();
        for ( int i = 0; i < n; i++ ) {
            base.add(new Vector2Dd(x[i], y[i]));
        }
        return base;
    }

    private static Prism createSquarePrism()
    {
        double[] x = { 0, 2, 2, 0 };
        double[] y = { 0, 0, 2, 2 };
        return new Prism(createBase(x, y, 4), 3);
    }

    // The semiaxes are 1, 2 and 1
    private static QuadricSurface createEllipsoid()
    {
        return new QuadricSurface(new Vector3Dd(1, 0.25, 1), new Vector3Dd(0, 0, 0), new Vector3Dd(0, 0, 0), -1);
    }

    private static QuadricSurface createCylinder()
    {
        return new QuadricSurface(new Vector3Dd(1, 1, 0), new Vector3Dd(0, 0, 0), new Vector3Dd(0, 0, 0), -1);
    }

    // A sphere of radius Math.sqrt(4 (1 - Math.sqrt(0.5)))
    private static BlobSolid createBlob()
    {
        BlobSolid blob = new BlobSolid(0.5, false);
        blob.addComponent(new BlobComponent(new Vector3Dd(0, 0, 0), 2.0, 1.0));
        return blob;
    }

    private static final double BLOB_RADIUS = Math.sqrt(4.0 * (1.0 - Math.sqrt(0.5)));

    private static void expectPlaces(Geometry solid, Vector3Dd inside, Vector3Dd outside,
        Vector3Dd boundary, double tolerance)
    {
        Vector3Dd notANumber = new Vector3Dd(Double.NaN, 0, 0);

        assertThat(solid.doContainmentTest(inside, tolerance)).isEqualTo(Geometry.INSIDE);
        assertThat(solid.doContainmentTest(outside, tolerance)).isEqualTo(Geometry.OUTSIDE);
        assertThat(solid.doContainmentTest(boundary, tolerance)).isEqualTo(Geometry.LIMIT);
        assertThat(solid.classifyPoint(inside, tolerance)).isEqualTo(GeometryContainment.Inside);
        assertThat(solid.classifyPoint(outside, tolerance)).isEqualTo(GeometryContainment.Outside);
        assertThat(solid.classifyPoint(boundary, tolerance)).isEqualTo(GeometryContainment.Boundary);
        assertThat(solid.classifyPoint(notANumber, tolerance)).isNotEqualTo(GeometryContainment.Inside);
        assertThat(solid.classifyPoint(notANumber, tolerance)).isNotEqualTo(GeometryContainment.Boundary);
        assertThat(solid.classifyPoint(inside, -1)).isEqualTo(GeometryContainment.InvalidInput);
    }

    @Test
    void given_points_when_classified_then_bothContainmentQueriesAgree()
    {
        // 1. Arrange
        Box box = new Box(2, 4, 6);
        Sphere sphere = new Sphere(1);
        Tube tube = new Tube(0.5, 1, 2);
        Prism prism = createSquarePrism();
        Cone cone = new Cone(1, 0.5, 2);
        QuadricSurface ellipsoid = createEllipsoid();
        PlanarHalfSpace halfSpace = new PlanarHalfSpace(0, 0, 1, -1);
        HeightFieldSolid field = HeightFieldTestFactory.createPlane();
        BlobSolid blob = createBlob();

        // Action / Assert
        expectPlaces(box, new Vector3Dd(0, 0, 0), new Vector3Dd(0, 0, 5), new Vector3Dd(1, 0, 0), 1e-6);
        expectPlaces(sphere, new Vector3Dd(0, 0, 0), new Vector3Dd(0, 2, 0), new Vector3Dd(0, 0, 1), 1e-6);
        expectPlaces(tube, new Vector3Dd(0.75, 0, 1), new Vector3Dd(0, 0, 1), new Vector3Dd(0.5, 0, 1), 1e-6);
        expectPlaces(prism, new Vector3Dd(1, 1, 1), new Vector3Dd(3, 1, 1), new Vector3Dd(2, 1, 1), 1e-6);
        expectPlaces(cone, new Vector3Dd(0, 0, 1), new Vector3Dd(1, 0, 2), new Vector3Dd(0, 0, 2), 1e-6);
        expectPlaces(ellipsoid, new Vector3Dd(0, 1.5, 0), new Vector3Dd(0, 3, 0), new Vector3Dd(1, 0, 0), 1e-6);
        expectPlaces(halfSpace, new Vector3Dd(0, 0, 0), new Vector3Dd(0, 0, 2), new Vector3Dd(5, 5, 1), 1e-6);
        expectPlaces(field, new Vector3Dd(2, 1, 2), new Vector3Dd(2, 4, 2), new Vector3Dd(1, 0.5, 2), 0);
        expectPlaces(blob, new Vector3Dd(0, 0, 0), new Vector3Dd(3, 0, 0), new Vector3Dd(BLOB_RADIUS, 0, 0), 1e-6);
    }

    private static void expectLimits(Geometry solid, Vector3Dd minimum, Vector3Dd maximum)
    {
        double[] mm = solid.getMinMax();
        assertThat(mm[0]).isCloseTo(minimum.x(), within(1e-9));
        assertThat(mm[1]).isCloseTo(minimum.y(), within(1e-9));
        assertThat(mm[2]).isCloseTo(minimum.z(), within(1e-9));
        assertThat(mm[3]).isCloseTo(maximum.x(), within(1e-9));
        assertThat(mm[4]).isCloseTo(maximum.y(), within(1e-9));
        assertThat(mm[5]).isCloseTo(maximum.z(), within(1e-9));
    }

    private static void expectBounds(Geometry solid, Vector3Dd minimum, Vector3Dd maximum)
    {
        GeometryBounds bounds = new GeometryBounds();
        solid.getBounds(bounds);
        assertThat(bounds.getKind()).isEqualTo(GeometryBounds.Kind.Finite);
        assertThat(bounds.getMinimum().subtract(minimum).length()).isCloseTo(0, within(1e-9));
        assertThat(bounds.getMaximum().subtract(maximum).length()).isCloseTo(0, within(1e-9));
        expectLimits(solid, minimum, maximum);
    }

    private static void expectNoLimits(Geometry solid)
    {
        double[] mm = solid.getMinMax();
        for ( int i = 0; i < 3; i++ ) {
            assertThat(mm[i]).isLessThanOrEqualTo(-1e308);
            assertThat(mm[i + 3]).isGreaterThanOrEqualTo(1e308);
        }
    }

    @Test
    void given_solids_when_limitsAreAsked_then_areTheOnesOfTheirSizes()
    {
        // 1. Arrange
        Tube tube = new Tube(0.5, 1, 2);
        Tube washer = new Tube(0.5, 1, 0);
        Prism prism = createSquarePrism();
        QuadricSurface ellipsoid = createEllipsoid();
        HeightFieldSolid field = HeightFieldTestFactory.createPlane();
        Torus torus = new Torus(2, 0.5);
        VoxelVolume voxels = new VoxelVolume();
        PlanarHalfSpace halfSpace = new PlanarHalfSpace(0, 0, 1, -1);
        QuadricSurface cylinder = createCylinder();
        BlobSolid everywhere = new BlobSolid(-0.1, false);
        everywhere.addComponent(new BlobComponent(new Vector3Dd(0, 0, 0), 1.0, 1.0));
        BlobSolid blob = createBlob();

        // Action / Assert
        expectBounds(tube, new Vector3Dd(-1, -1, 0), new Vector3Dd(1, 1, 2));
        expectBounds(washer, new Vector3Dd(-1, -1, 0), new Vector3Dd(1, 1, 0));
        expectBounds(prism, new Vector3Dd(0, 0, 0), new Vector3Dd(2, 2, 3));
        expectBounds(ellipsoid, new Vector3Dd(-1, -2, -1), new Vector3Dd(1, 2, 1));
        expectBounds(field, new Vector3Dd(1, 0, 1), new Vector3Dd(3, 3.25, 3));
        expectLimits(torus, new Vector3Dd(-2.5, -2.5, -0.5), new Vector3Dd(2.5, 2.5, 0.5));
        expectLimits(voxels, new Vector3Dd(-1, -1, -1), new Vector3Dd(1, 1, 1));
        expectNoLimits(halfSpace);
        expectNoLimits(cylinder);
        expectNoLimits(everywhere);
        double[] mm = blob.getMinMax();
        assertThat(mm[0]).isLessThanOrEqualTo(-BLOB_RADIUS);
        assertThat(mm[5]).isGreaterThanOrEqualTo(BLOB_RADIUS);
    }

    private static void expectSameHits(Geometry a, Geometry b, Vector3Dd center)
    {
        int hits = 0;
        for ( int i = 0; i < 60; i++ ) {
            Vector3Dd origin = center.add(new Vector3Dd(9 * Math.cos(0.7 * i), 9 * Math.sin(0.7 * i),
                9 * Math.sin(1.3 * i)));
            Vector3Dd target = center.add(new Vector3Dd(0.6 * Math.sin(2.1 * i), 0.6 * Math.cos(1.7 * i),
                0.5 * Math.sin(0.9 * i)));
            Ray ray = new Ray(origin, target.subtract(origin));
            RayHit hitA = new RayHit(RayHit.DETAIL_POINT, false);
            RayHit hitB = new RayHit(RayHit.DETAIL_POINT, false);
            boolean isHitA = a.doIntersectionFirstHit(ray, hitA);
            boolean isHitB = b.doIntersectionFirstHit(ray, hitB);
            assertThat(isHitB).isEqualTo(isHitA);
            if ( isHitA && isHitB ) {
                assertThat(hitB.getHitDistance()).isEqualTo(hitA.getHitDistance());
                hits++;
            }
        }
        assertThat(hits).isGreaterThan(10);
    }

    @Test
    void given_solids_when_copied_then_theCopyIsEqualAndIndependent()
    {
        // 1. Arrange
        Tube tube = new Tube(0.25, 1, 2);
        Prism prism = createSquarePrism();
        QuadricSurface ellipsoid = createEllipsoid();
        HeightFieldSolid field = HeightFieldTestFactory.createPlane();
        BlobSolid blob = createBlob();

        // Action
        Geometry tubeCopy = tube.copyGeometry();
        Geometry prismCopy = prism.copyGeometry();
        Geometry ellipsoidCopy = ellipsoid.copyGeometry();
        Geometry fieldCopy = field.copyGeometry();
        Geometry blobCopy = blob.copyGeometry();

        // Assert
        expectSameHits(tube, tubeCopy, new Vector3Dd(0, 0, 1));
        expectSameHits(prism, prismCopy, new Vector3Dd(1, 1, 1));
        expectSameHits(ellipsoid, ellipsoidCopy, new Vector3Dd(0, 0, 0));
        expectSameHits(field, fieldCopy, new Vector3Dd(2, 1, 2));
        expectSameHits(blob, blobCopy, new Vector3Dd(0, 0, 0));

        // Action
        tube.setHeight(8);
        prism.setHeight(9);
        ellipsoid.setSquareX(0.0625);
        field.setHeight(2, 2, 4.5);
        blob.setThreshold(0.9);

        // Assert
        expectLimits(tubeCopy, new Vector3Dd(-1, -1, 0), new Vector3Dd(1, 1, 2));
        expectLimits(prismCopy, new Vector3Dd(0, 0, 0), new Vector3Dd(2, 2, 3));
        expectLimits(ellipsoidCopy, new Vector3Dd(-1, -2, -1), new Vector3Dd(1, 2, 1));
        expectLimits(fieldCopy, new Vector3Dd(1, 0, 1), new Vector3Dd(3, 3.25, 3));
        assertThat(blobCopy.classifyPoint(new Vector3Dd(0.9 * BLOB_RADIUS, 0, 0), 0)).isEqualTo(GeometryContainment.Inside);
        assertThat(blob.classifyPoint(new Vector3Dd(0.9 * BLOB_RADIUS, 0, 0), 0)).isEqualTo(GeometryContainment.Outside);
    }

    // The ray hits the solid at the distance t, where the normal is the one given
    private static void expectDetail(Geometry solid, Geometry foreign, Ray ray, double t,
        Vector3Dd normal)
    {
        // 1. Arrange
        RayBoundary boundary = new RayBoundary();
        RayHit hit = new RayHit(RayHit.DETAIL_POINT | RayHit.DETAIL_NORMAL, true);
        RayHit none = new RayHit(RayHit.DETAIL_POINT, false);
        SimpleBody instance = new SimpleBody();

        // Action / Assert
        assertThat(solid.queryFirstHit(ray, new RayCrossingQuery(0, INFINITE), null, boundary)).isEqualTo(RayFirstHitStatus.Hit);
        assertThat(boundary.getT()).isCloseTo(t, within(1e-9));
        assertThat(solid.querySurfaceDetail(ray, boundary, hit)).isEqualTo(RayFirstHitStatus.Hit);
        assertThat(hit.getNormal().subtract(normal).length()).isCloseTo(0, within(1e-9));
        assertThat(hit.getHitDistance()).isCloseTo(t, within(1e-9));

        // Action / Assert: the solid is the exterior of a difference
        boundary.setNormalReversed(true);
        assertThat(solid.querySurfaceDetail(ray, boundary, hit)).isEqualTo(RayFirstHitStatus.Hit);
        assertThat(hit.getNormal().add(normal).length()).isCloseTo(0, within(1e-9));

        // Action / Assert: a boundary of another solid, or inside an instance
        assertThat(solid.querySurfaceDetail(ray, boundary, null)).isEqualTo(RayFirstHitStatus.InvalidInput);
        assertThat(solid.querySurfaceDetail(ray, new RayBoundary(boundary.getT(), foreign), none)).isEqualTo(RayFirstHitStatus.InvalidInput);
        assertThat(solid.querySurfaceDetail(ray, new RayBoundary(Double.NaN, solid), none)).isEqualTo(RayFirstHitStatus.InvalidInput);
        assertThat(boundary.appendInstance(new RayInstanceStep())).isFalse();
        assertThat(boundary.appendInstance(new RayInstanceStep(instance, new Matrix4x4d(), new Matrix4x4d()))).isTrue();
        assertThat(solid.querySurfaceDetail(ray, boundary, none)).isEqualTo(RayFirstHitStatus.Unsupported);
    }

    @Test
    void given_aBoundary_when_itsDetailIsAsked_then_onlyTheOnesOfTheSolidAreAnswered()
    {
        // 1. Arrange
        Sphere foreign = new Sphere(1);
        Tube tube = new Tube(0.5, 1, 2);
        Prism prism = createSquarePrism();
        Cone cone = new Cone(1, 1, 2);
        QuadricSurface ellipsoid = createEllipsoid();
        HeightFieldSolid field = HeightFieldTestFactory.createPlane();
        BlobSolid blob = createBlob();
        PlanarHalfSpace halfSpace = new PlanarHalfSpace(1, 0, 0, -1);
        Ray fromRight = Ray.fromAffine(new Vector3Dd(5, 0, 1), new Vector3Dd(-1, 0, 0));
        Ray towardsCenter = Ray.fromAffine(new Vector3Dd(5, 0, 0), new Vector3Dd(-1, 0, 0));
        Vector3Dd right = new Vector3Dd(1, 0, 0);

        // Action / Assert
        expectDetail(tube, foreign, fromRight, 4, right);
        expectDetail(prism, foreign, Ray.fromAffine(new Vector3Dd(5, 1, 1), new Vector3Dd(-1, 0, 0)), 3, right);
        expectDetail(prism, foreign, Ray.fromAffine(new Vector3Dd(1, 1, 5), new Vector3Dd(0, 0, -1)), 2, new Vector3Dd(0, 0, 1));
        expectDetail(cone, foreign, fromRight, 4, right);
        expectDetail(cone, foreign, Ray.fromAffine(new Vector3Dd(0, 0, 5), new Vector3Dd(0, 0, -1)), 3, new Vector3Dd(0, 0, 1));
        expectDetail(cone, foreign, Ray.fromAffine(new Vector3Dd(0, 0, -5), new Vector3Dd(0, 0, 1)), 5, new Vector3Dd(0, 0, -1));
        expectDetail(ellipsoid, foreign, towardsCenter, 4, right);
        expectDetail(field, foreign, Ray.fromAffine(new Vector3Dd(5, 1, 2), new Vector3Dd(-1, 0, 0)), 2, right);
        expectDetail(blob, foreign, towardsCenter, 5 - BLOB_RADIUS, right);
        RayHit none = new RayHit(RayHit.DETAIL_POINT, false);
        assertThat(tube.querySurfaceDetail(fromRight, new RayBoundary(3.5, tube), none)).isEqualTo(RayFirstHitStatus.Miss);
        assertThat(cone.querySurfaceDetail(fromRight, new RayBoundary(3.5, cone), none)).isEqualTo(RayFirstHitStatus.Miss);
        assertThat(prism.querySurfaceDetail(
            Ray.fromAffine(new Vector3Dd(5, 1, 1), new Vector3Dd(-1, 0, 0)), new RayBoundary(1.5, prism), none)).isEqualTo(RayFirstHitStatus.Miss);
    }

    private static void expectQueryLimits(Geometry solid)
    {
        // 1. Arrange
        Ray ray = Ray.fromAffine(new Vector3Dd(5, 0, 1), new Vector3Dd(-1, 0, 0));
        Ray withoutDirection = Ray.fromAffine(new Vector3Dd(5, 0, 1), new Vector3Dd(0, 0, 0));
        RayCrossingQuery chord = new RayCrossingQuery(0, 10, 1);
        RayCrossingQuery notANumber = new RayCrossingQuery(Double.NaN, 10);
        RayCrossingQuery all = new RayCrossingQuery(0, 10);
        RaySolidClassification classification = new RaySolidClassification();
        RayCrossingTestCollector crossings = new RayCrossingTestCollector();

        // Action / Assert
        assertThat(solid.queryFirstHit(ray, chord, null)).isEqualTo(RayFirstHitStatus.Unsupported);
        assertThat(solid.queryFirstHit(ray, notANumber, null)).isEqualTo(RayFirstHitStatus.InvalidInput);
        assertThat(solid.queryFirstHit(withoutDirection, all, null)).isEqualTo(RayFirstHitStatus.InvalidInput);
        assertThat(solid.emitRayCrossings(ray, chord, crossings)).isEqualTo(RayCrossingSupport.Unsupported);
        assertThat(solid.emitRayCrossings(ray, notANumber, crossings)).isEqualTo(RayCrossingSupport.InvalidInput);
        assertThat(solid.classifyRay(ray, chord, classification)).isEqualTo(RaySolidQueryStatus.Unsupported);
        assertThat(solid.classifyRay(ray, notANumber, classification)).isEqualTo(RaySolidQueryStatus.InvalidInput);
        assertThat(crossings.roots.size()).isEqualTo(0);
    }

    @Test
    void given_queriesWithAMinimumChordOrInvalid_when_asked_then_areNotAnswered()
    {
        // 1. Arrange
        Tube tube = new Tube(0.5, 1, 2);
        Prism prism = createSquarePrism();
        Cone cone = new Cone(1, 0.5, 2);
        QuadricSurface ellipsoid = createEllipsoid();
        HeightFieldSolid field = HeightFieldTestFactory.createPlane();
        BlobSolid blob = createBlob();

        // Action / Assert
        expectQueryLimits(tube);
        expectQueryLimits(prism);
        expectQueryLimits(cone);
        expectQueryLimits(ellipsoid);
        expectQueryLimits(field);
        expectQueryLimits(blob);
    }

    private static void expectInvalid(Geometry solid)
    {
        Ray ray = Ray.fromAffine(new Vector3Dd(5, 0.1, 0.2), new Vector3Dd(-1, 0, 0));
        GeometryBounds bounds = new GeometryBounds();
        RayHit hit = new RayHit(RayHit.DETAIL_POINT, false);
        RaySolidClassification classification = new RaySolidClassification();
        solid.getBounds(bounds);

        assertThat(bounds.getKind()).isEqualTo(GeometryBounds.Kind.Indeterminate);
        assertThat(solid.doIntersectionFirstHit(ray, hit)).isFalse();
        assertThat(solid.queryFirstHit(ray, new RayCrossingQuery(0, 10), null)).isEqualTo(RayFirstHitStatus.InvalidInput);
        assertThat(solid.classifyRay(ray, new RayCrossingQuery(0, 10), classification)).isEqualTo(RaySolidQueryStatus.InvalidInput);
        assertThat(solid.doContainmentTest(new Vector3Dd(0, 0, 0.5), 1e-6)).isEqualTo(Geometry.OUTSIDE);
        assertThat(solid.classifyPoint(new Vector3Dd(0, 0, 0.5), 1e-6)).isEqualTo(GeometryContainment.InvalidInput);
    }

    @Test
    void given_impossibleSizes_when_asked_then_thereIsNoSolid()
    {
        // 1. Arrange
        Tube thick = new Tube(1, 0.5, 2);
        Tube negative = new Tube(0.5, 1, -2);
        Tube notANumber = new Tube(0.5, Double.NaN, 2);
        Cone flat = new Cone(1, 0.5, 0);
        Cone point = new Cone(0, 0, 1);

        // Action / Assert
        expectInvalid(thick);
        expectInvalid(negative);
        expectInvalid(notANumber);
        assertThat(flat.doContainmentTest(new Vector3Dd(0, 0, 0), 1e-6)).isEqualTo(Geometry.OUTSIDE);
        assertThat(flat.classifyPoint(new Vector3Dd(0, 0, 0), 1e-6)).isEqualTo(GeometryContainment.InvalidInput);
        assertThat(point.queryFirstHit(
            Ray.fromAffine(new Vector3Dd(5, 0, 0.5), new Vector3Dd(-1, 0, 0)), new RayCrossingQuery(0, 10), null)).isEqualTo(RayFirstHitStatus.InvalidInput);
    }

    @Test
    void given_basesWhichAreNotAPolygon_when_aPrismIsMade_then_thereIsNoSolid()
    {
        // 1. Arrange
        // A crossing, a repeated vertex, an edge that goes back, vertices over
        // other edges (from each side), and a coordinate which is not a number
        double[] crossX = { 0, 2, 0, 2 };
        double[] crossY = { 0, 2, 2, 0 };
        double[] repeatedX = { 0, 0, 2, 2 };
        double[] repeatedY = { 0, 0, 0, 2 };
        double[] backX = { 0, 4, 2, 2 };
        double[] backY = { 0, 0, 0, 2 };
        double[] touchX = { 0, 4, 4, 2, 0 };
        double[] touchY = { 0, 0, 3, 0, 3 };
        double[] notANumberX = { 0, 2, Double.NaN, 0 };
        double[] notANumberY = { 0, 0, 2, 2 };
        ArrayList<ArrayList<Vector2Dd> > bases = new ArrayList<ArrayList<Vector2Dd> >();
        bases.add(createBase(crossX, crossY, 4));
        bases.add(createBase(repeatedX, repeatedY, 4));
        bases.add(createBase(backX, backY, 4));
        bases.add(createBase(notANumberX, notANumberY, 4));
        for ( int first = 0; first < 5; first++ ) {
            // The same base from each one of its vertices
            ArrayList<Vector2Dd> base = new ArrayList<Vector2Dd>();
            for ( int i = 0; i < 5; i++ ) {
                base.add(new Vector2Dd(touchX[(first + i) % 5], touchY[(first + i) % 5]));
            }
            bases.add(base);
        }

        // Action / Assert
        for ( int i = 0; i < bases.size(); i++ ) {
            Prism prism = new Prism(bases.get(i), 2);
            ArrayList<Integer> triangles = new ArrayList<Integer>();
            assertThat(prism.hasValidParameters()).isFalse();
            assertThat(prism.triangulateBase(triangles)).isEqualTo(0);
            expectInvalid(prism);
        }
    }

    @Test
    void given_aConcavePrism_when_theRayGoesThroughItsReflexVertex_then_thereIsOneInterval()
    {
        // 1. Arrange
        double[] x = { 0, 2, 2, 1, 1, 0 };
        double[] y = { 0, 0, 1, 1, 2, 2 };
        Prism prism = new Prism(createBase(x, y, 6), 1);
        Ray ray = Ray.fromAffine(new Vector3Dd(2, -1, 0.5), new Vector3Dd(-0.5, 1, 0));
        RaySolidClassification classification = new RaySolidClassification();

        // Action
        RaySolidQueryStatus status = prism.classifyRay(ray, new RayCrossingQuery(0, INFINITE), classification);

        // Assert
        assertThat(status).isEqualTo(RaySolidQueryStatus.Supported);
        assertThat(classification.getBoundaries().size()).isEqualTo(2);
        assertThat(classification.getBoundaries().get(0).getT()).isCloseTo(1, within(1e-12));
        assertThat(classification.getBoundaries().get(1).getT()).isCloseTo(3, within(1e-12));
    }

    @Test
    void given_raysWhichDoNotCrossAPrism_when_classified_then_onlyTheOnesOverAWallAreIndeterminate()
    {
        // 1. Arrange
        Prism prism = createSquarePrism();
        RayCrossingQuery all = new RayCrossingQuery(0, INFINITE);
        RaySolidClassification classification = new RaySolidClassification();
        RayCrossingTestCollector crossings = new RayCrossingTestCollector();
        Ray above = Ray.fromAffine(new Vector3Dd(-5, 1, 4), new Vector3Dd(1, 0, 0));
        Ray alongAWall = Ray.fromAffine(new Vector3Dd(2, 1, -5), new Vector3Dd(0, 0, 1));

        // Action / Assert
        assertThat(prism.classifyRay(above, all, classification)).isEqualTo(RaySolidQueryStatus.Supported);
        assertThat(classification.getBoundaries().size()).isEqualTo(0);
        assertThat(prism.classifyRay(alongAWall, all, classification)).isEqualTo(RaySolidQueryStatus.Indeterminate);
        assertThat(prism.emitRayCrossings(alongAWall, all, crossings)).isEqualTo(RayCrossingSupport.Indeterminate);
    }

    @Test
    void given_aWasher_when_theRayCrossesItsPlane_then_itOnlyTouchesTheRing()
    {
        // 1. Arrange
        Tube washer = new Tube(0.5, 1, 0);
        RayCrossingQuery all = new RayCrossingQuery(0, INFINITE);
        Ray down = Ray.fromAffine(new Vector3Dd(0.75, 0, 2), new Vector3Dd(0, 0, -1));
        Ray up = Ray.fromAffine(new Vector3Dd(0.75, 0, -2), new Vector3Dd(0, 0, 1));
        Ray throughTheHole = Ray.fromAffine(new Vector3Dd(0, 0, 2), new Vector3Dd(0, 0, -1));
        Ray parallel = Ray.fromAffine(new Vector3Dd(5, 0, 0), new Vector3Dd(-1, 0, 0));
        RayCrossingTestCollector crossings = new RayCrossingTestCollector();
        RayHit hit = new RayHit(RayHit.DETAIL_NORMAL, false);

        // Action / Assert
        assertThat(washer.emitRayCrossings(throughTheHole, all, crossings)).isEqualTo(RayCrossingSupport.Supported);
        assertThat(washer.emitRayCrossings(parallel, all, crossings)).isEqualTo(RayCrossingSupport.Supported);
        assertThat(crossings.roots.size()).isEqualTo(0);
        assertThat(washer.emitRayCrossings(down, all, crossings)).isEqualTo(RayCrossingSupport.Supported);
        assertThat(crossings.roots.size()).isEqualTo(1);
        assertThat(crossings.roots.get(0)).isCloseTo(2, within(1e-12));
        assertThat(crossings.kinds.get(0)).isEqualTo(RayCrossingKind.Tangent);
        assertThat(washer.doIntersectionFirstHit(down, hit)).isTrue();
        assertThat(hit.getNormal().z()).isCloseTo(1, within(1e-12));
        assertThat(washer.doIntersectionFirstHit(up, hit)).isTrue();
        assertThat(hit.getNormal().z()).isCloseTo(-1, within(1e-12));
    }

    @Test
    void given_raysParallelToTheSideOfACone_when_classified_then_theyCrossItOnce()
    {
        // 1. Arrange
        // The side goes from (1, 0, 0) to the apex (0, 0, 1)
        Cone cone = new Cone(1, 0, 1);
        RayCrossingQuery all = new RayCrossingQuery(0, INFINITE);
        Ray upwards = Ray.fromAffine(new Vector3Dd(-2, 0, -1.5), new Vector3Dd(1, 0, 1));
        Ray downwards = Ray.fromAffine(new Vector3Dd(1, 0, 1.5), new Vector3Dd(-1, 0, -1));
        Ray beside = Ray.fromAffine(new Vector3Dd(-2, 1, -1), new Vector3Dd(1, 0, 1));
        RaySolidClassification classification = new RaySolidClassification();
        RayHit hit = new RayHit(RayHit.DETAIL_POINT | RayHit.DETAIL_NORMAL, false);
        double slant = 1 / Math.sqrt(2.0);

        // Action / Assert
        assertThat(cone.classifyRay(upwards, all, classification)).isEqualTo(RaySolidQueryStatus.Supported);
        assertThat(classification.getBoundaries().size()).isEqualTo(2);
        assertThat(classification.getBoundaries().get(0).getT()).isCloseTo(1.5, within(1e-12));
        assertThat(classification.getBoundaries().get(1).getT()).isCloseTo(2.25, within(1e-12));
        assertThat(cone.classifyRay(downwards, all, classification)).isEqualTo(RaySolidQueryStatus.Supported);
        assertThat(classification.getBoundaries().size()).isEqualTo(2);
        assertThat(classification.getBoundaries().get(0).getT()).isCloseTo(0.75, within(1e-12));
        assertThat(classification.getBoundaries().get(1).getT()).isCloseTo(1.5, within(1e-12));
        assertThat(cone.queryFirstHit(downwards, all, hit)).isEqualTo(RayFirstHitStatus.Hit);
        assertThat(hit.getNormal().subtract(new Vector3Dd(slant, 0, slant)).length()).isCloseTo(0, within(1e-12));
        assertThat(cone.classifyRay(beside, all, classification)).isEqualTo(RaySolidQueryStatus.Supported);
        assertThat(classification.getBoundaries().size()).isEqualTo(0);
    }

    @Test
    void given_aRayThroughTheApexOfACone_when_crossed_then_itOnlyTouchesIt()
    {
        // 1. Arrange
        Cone cone = new Cone(1, 0, 1);
        RayCrossingQuery all = new RayCrossingQuery(0, INFINITE);
        Ray throughTheApex = Ray.fromAffine(new Vector3Dd(-2, 0, 1), new Vector3Dd(1, 0, 0));
        Ray above = Ray.fromAffine(new Vector3Dd(-2, 0, 1.5), new Vector3Dd(1, 0, 0));
        RayCrossingTestCollector crossings = new RayCrossingTestCollector();

        // Action / Assert
        assertThat(cone.emitRayCrossings(above, all, crossings)).isEqualTo(RayCrossingSupport.Supported);
        assertThat(crossings.roots.size()).isEqualTo(0);
        assertThat(cone.emitRayCrossings(throughTheApex, all, crossings)).isEqualTo(RayCrossingSupport.Supported);
        assertThat(crossings.roots.size()).isEqualTo(1);
        assertThat(crossings.roots.get(0)).isCloseTo(2, within(1e-12));
        assertThat(crossings.kinds.get(0)).isEqualTo(RayCrossingKind.Tangent);
    }

    @Test
    void given_aTorus_when_hit_then_theNormalGoesAwayFromTheRing()
    {
        // 1. Arrange
        // Hits on the outer side, over the ring, and on the side of the hole
        Torus torus = new Torus(2, 0.5);
        RayHit hit = new RayHit(RayHit.DETAIL_POINT | RayHit.DETAIL_NORMAL, false);

        // Action / Assert
        assertThat(torus.doIntersectionFirstHit(new Ray(new Vector3Dd(5, 0, 0), new Vector3Dd(-1, 0, 0)), hit)).isTrue();
        assertThat(hit.getNormal().subtract(new Vector3Dd(1, 0, 0)).length()).isCloseTo(0, within(1e-6));
        assertThat(torus.doIntersectionFirstHit(new Ray(new Vector3Dd(0, 2, 5), new Vector3Dd(0, 0, -1)), hit)).isTrue();
        assertThat(hit.getNormal().subtract(new Vector3Dd(0, 0, 1)).length()).isCloseTo(0, within(1e-6));
        assertThat(torus.doIntersectionFirstHit(new Ray(new Vector3Dd(0, 0, 0), new Vector3Dd(1, 0, 0)), hit)).isTrue();
        assertThat(hit.getNormal().subtract(new Vector3Dd(-1, 0, 0)).length()).isCloseTo(0, within(1e-6));
    }

    // Where the ray leaves the solid through its heights, or -1
    private static double leavingHeight(HeightFieldSolid field, Ray ray)
    {
        RaySolidClassification classification = new RaySolidClassification();
        assertThat(field.classifyRay(ray, new RayCrossingQuery(0, INFINITE), classification)).isEqualTo(RaySolidQueryStatus.Supported);
        for ( int i = 0; i < classification.getBoundaries().size(); i++ ) {
            if ( classification.getBoundaries().get(i).getSurfaceIndex() == 0 ) {
                return classification.getBoundaries().get(i).getT();
            }
        }
        return -1;
    }

    @Test
    void given_raysFromBelowTheHills_when_hit_then_theHeightIsTheOneOfThePoint()
    {
        // 1. Arrange
        HeightFieldSolid field = HeightFieldTestFactory.createHills();

        // Action / Assert: vertical and slanted rays, from inside and from below
        for ( int i = 0; i < 200; i++ ) {
            double y = i % 2 == 0 ? 0.25 : -1;
            double slope = i % 5 == 0 ? 0 : 0.3;
            Vector3Dd origin = new Vector3Dd(5 + 0.03 * i, y, 5 + 0.02 * i);
            Vector3Dd direction = new Vector3Dd(slope * Math.cos(0.3 * i), 1, slope * Math.sin(0.3 * i));
            double t = leavingHeight(field, Ray.fromAffine(origin, direction));
            Vector3Dd p = origin.add(direction.multiply(t));
            assertThat(t).isGreaterThan(0);
            assertThat(p.y()).isCloseTo(field.evaluateHeight(p.x(), p.z()), within(1e-9));
        }
    }

    @Test
    void given_heightsOverTheMaximum_when_hit_then_thereIsATopPlane()
    {
        // 1. Arrange
        // The heights go from 1 to 4, and the solid ends at 2
        HeightFieldSolid field = new HeightFieldSolid(5, 5, new Vector3Dd(1, 0, 1), new Vector3Dd(3, 2, 3));
        for ( int z = 0; z < 5; z++ ) {
            for ( int x = 0; x < 5; x++ ) {
                field.setHeight(x, z, 1.0 + 0.5 * x + 0.25 * z);
            }
        }
        Ray ray = Ray.fromAffine(new Vector3Dd(2.5, 9, 2.5), new Vector3Dd(0, -1, 0));
        RayHit hit = new RayHit(RayHit.DETAIL_POINT | RayHit.DETAIL_NORMAL, false);

        // Action / Assert: a field is not valid beyond its samples
        HeightFieldSolid beyond = new HeightFieldSolid(5, 5, new Vector3Dd(1, 0, 1), new Vector3Dd(6, 2, 3));
        assertThat(beyond.isValid()).isFalse();
        assertThat(beyond.exportToPolyhedralBoundedSolid()).isNull();
        field.updateBlocks();
        assertThat(field.isValid()).isTrue();
        assertThat(field.queryFirstHit(ray, new RayCrossingQuery(0, INFINITE), hit)).isEqualTo(RayFirstHitStatus.Hit);
        assertThat(hit.getPoint().y()).isCloseTo(2, within(1e-12));
        assertThat(hit.getNormal().y()).isCloseTo(1, within(1e-12));
        expectLimits(field, new Vector3Dd(1, 0, 1), new Vector3Dd(3, 2, 3));
    }

    @Test
    void given_anAllocator_when_set_then_theValuesAreKept()
    {
        // 1. Arrange
        ArrayAllocator allocator = HeapArrayAllocator.getInstance();
        HeightFieldSolid field = HeightFieldTestFactory.createPlane();
        HeightFieldSolid hills = HeightFieldTestFactory.createHills();
        VoxelVolume voxels = new VoxelVolume();
        int emptySize = voxels.getSizeInBytes();
        assertThat(voxels.init(4, 3, 2)).isTrue();
        voxels.putVoxel(3, 2, 1, (byte)77);

        // Action
        field.setArrayAllocator(allocator);
        voxels.setArrayAllocator(allocator);

        // Assert
        assertThat(field.getArrayAllocator()).isEqualTo(allocator);
        assertThat(voxels.getArrayAllocator()).isEqualTo(allocator);
        assertThat(field.getHeight(3, 2)).isCloseTo(1.0 + 0.5 * 3 + 0.25 * 2, within(1e-6));
        assertThat(voxels.getVoxel(3, 2, 1)).isEqualTo(77);
        assertThat(voxels.getSizeInBytes()).isGreaterThanOrEqualTo(emptySize + 4 * 3 * 2);
        assertThat(hills.getSizeInBytes()).isGreaterThan(field.getSizeInBytes());

        // Action: a new size discards the voxels
        assertThat(voxels.init(5, 5, 5)).isTrue();

        // Assert
        assertThat(voxels.getZSize()).isEqualTo(5);
        assertThat(voxels.getVoxel(3, 2, 1)).isEqualTo(0);
    }

    @Test
    void given_aVoxel_when_hit_then_theExtraInformationIsTheOneOfItsFace()
    {
        // 1. Arrange
        VoxelVolume voxels = new VoxelVolume();
        assertThat(voxels.init(2, 2, 2)).isTrue();
        voxels.setThreshold(10);
        voxels.putVoxel(0, 0, 0, (byte)20);
        Ray ray = new Ray(new Vector3Dd(-5, -0.5, -0.5), new Vector3Dd(1, 0, 0));
        Ray outside = new Ray(new Vector3Dd(-5, 3, -0.5), new Vector3Dd(1, 0, 0));
        Ray diagonal = new Ray(new Vector3Dd(-5, 0, 0), new Vector3Dd(1, 5, 0));
        RayHit hit = new RayHit(RayHit.DETAIL_POINT | RayHit.DETAIL_NORMAL, false);
        RayHit distance = new RayHit(RayHit.DETAIL_NONE, false);

        // Action
        boolean isHit = voxels.doIntersectionFirstHit(ray, distance);
        voxels.doExtraInformation(ray, 4, hit);

        // Assert
        assertThat(voxels.getThreshold()).isEqualTo(10);
        assertThat(isHit).isTrue();
        assertThat(distance.getHitDistance()).isCloseTo(4, within(1e-9));
        assertThat(hit.getPoint().subtract(new Vector3Dd(-1, -0.5, -0.5)).length()).isCloseTo(0, within(1e-9));
        assertThat(hit.getNormal().subtract(new Vector3Dd(-1, 0, 0)).length()).isCloseTo(0, within(1e-9));
        assertThat(voxels.doIntersectionFirstHit(outside, distance)).isFalse();
        assertThat(voxels.doIntersectionFirstHit(diagonal, distance)).isFalse();
    }

    private static void expectExport(PolyhedralBoundedSolid brep, Vector3Dd minimum, Vector3Dd maximum,
        double tolerance)
    {
        assertThat(brep).isNotNull();
        assertThat(PolyhedralBoundedSolidValidationEngine.validateIntermediate(brep, false)).isTrue();
        double[] mm = brep.getMinMax();
        assertThat(mm[0]).isCloseTo(minimum.x(), within(tolerance));
        assertThat(mm[1]).isCloseTo(minimum.y(), within(tolerance));
        assertThat(mm[2]).isCloseTo(minimum.z(), within(tolerance));
        assertThat(mm[3]).isCloseTo(maximum.x(), within(tolerance));
        assertThat(mm[4]).isCloseTo(maximum.y(), within(tolerance));
        assertThat(mm[5]).isCloseTo(maximum.z(), within(tolerance));
    }

    @Test
    void given_solidsWithoutSizes_when_exported_then_theyUseTheDefaultOnes()
    {
        // 1. Arrange
        // The unbounded solids are cut by the cube of half size 3; its grid has
        // cells of 6/16, slightly shifted, and the caps are half a cell inside it
        PlanarHalfSpace halfSpace = new PlanarHalfSpace(0, 0, 1, -1);
        QuadricSurface cylinder = createCylinder();
        QuadricSurface ellipsoid = createEllipsoid();
        BlobSolid blob = createBlob();
        BlobSolid everywhere = new BlobSolid(-0.1, false);
        everywhere.addComponent(new BlobComponent(new Vector3Dd(0, 0, 0), 1.0, 1.0));
        Torus torus = new Torus(2, 0.5);

        // Action / Assert
        expectExport(halfSpace.exportToPolyhedralBoundedSolid(), new Vector3Dd(-2, -2, 0.5), new Vector3Dd(2, 2, 1), 1e-9);
        expectExport(cylinder.exportToPolyhedralBoundedSolid(), new Vector3Dd(-1, -1, -3), new Vector3Dd(1, 1, 3), 0.25);
        expectExport(ellipsoid.exportToPolyhedralBoundedSolid(), new Vector3Dd(-1, -2, -1), new Vector3Dd(1, 2, 1), 0.1);
        expectExport(blob.exportToPolyhedralBoundedSolid(), new Vector3Dd(-BLOB_RADIUS, -BLOB_RADIUS, -BLOB_RADIUS),
            new Vector3Dd(BLOB_RADIUS, BLOB_RADIUS, BLOB_RADIUS), 0.1);
        expectExport(everywhere.exportToPolyhedralBoundedSolid(), new Vector3Dd(-3, -3, -3), new Vector3Dd(3, 3, 3), 0.25);
        expectExport(torus.exportToPolyhedralBoundedSolid(), new Vector3Dd(-2.5, -2.5, -0.5), new Vector3Dd(2.5, 2.5, 0.5), 0.1);
    }

    @Test
    void given_solidsWithoutValidParameters_when_exported_then_thereIsNoBoundary()
    {
        // 1. Arrange
        PlanarHalfSpace withoutNormal = new PlanarHalfSpace(0, 0, 0, 1);
        PlanarHalfSpace halfSpace = new PlanarHalfSpace(0, 0, 1, -1);
        QuadricSurface notANumber = new QuadricSurface(new Vector3Dd(Double.NaN, 1, 1), new Vector3Dd(0, 0, 0), new Vector3Dd(0, 0, 0), -1);
        BlobSolid withoutThreshold = new BlobSolid(Double.NaN, false);
        withoutThreshold.addComponent(new BlobComponent(new Vector3Dd(0, 0, 0), 1.0, 1.0));

        // Action / Assert
        assertThat(withoutNormal.exportToPolyhedralBoundedSolid()).isNull();
        assertThat(halfSpace.exportToPolyhedralBoundedSolid(0, 1)).isNull();
        assertThat(notANumber.exportToPolyhedralBoundedSolid()).isNull();
        assertThat(withoutThreshold.exportToPolyhedralBoundedSolid()).isNull();
        assertThat(withoutNormal.classifyPoint(new Vector3Dd(0, 0, 0), 0)).isEqualTo(GeometryContainment.InvalidInput);
        assertThatThrownBy(() -> withoutNormal.doContainmentTest(new Vector3Dd(0, 0, 0), 0)).isInstanceOf(IllegalStateException.class);
        assertThatThrownBy(() -> notANumber.doContainmentTest(new Vector3Dd(0, 0, 0), 0)).isInstanceOf(IllegalStateException.class);
    }

    @Test
    void given_coefficients_when_changed_then_theSurfaceIsAnotherOne()
    {
        // 1. Arrange
        QuadricSurface quadric = new QuadricSurface(new Vector3Dd(0, 0, 0), new Vector3Dd(0, 0, 0), new Vector3Dd(0, 0, 0), 0);
        PlanarHalfSpace halfSpace = new PlanarHalfSpace(0, 0, 1, 0);

        // Action
        quadric.setSquareX(1);
        quadric.setSquareY(2);
        quadric.setSquareZ(3);
        quadric.setMixedXY(4);
        quadric.setMixedXZ(5);
        quadric.setMixedYZ(6);
        quadric.setLinearX(7);
        quadric.setLinearY(8);
        quadric.setLinearZ(9);
        quadric.setConstant(10);
        halfSpace.setA(1);
        halfSpace.setB(2);
        halfSpace.setC(2);
        halfSpace.setD(-9);

        // Assert: at (1, 2, 3) each coefficient has another factor
        assertThat(quadric.evaluate(new Vector3Dd(1, 2, 3))).isCloseTo(1.0 + 2 * 4 + 3 * 9 + 4 * 2 + 5 * 3 + 6 * 6 + 7 + 8 * 2 + 9 * 3 + 10, within(1e-12));
        assertThat(quadric.getSquareX() + quadric.getSquareY() +
            quadric.getSquareZ() + quadric.getMixedXY() + quadric.getMixedXZ() + quadric.getMixedYZ() +
            quadric.getLinearX() + quadric.getLinearY() + quadric.getLinearZ() + quadric.getConstant()).isCloseTo(1.0 + 2 + 3 + 4 + 5 + 6 + 7 + 8 + 9 + 10, within(1e-12));
        // The plane is at the distance 3 of the origin
        assertThat(halfSpace.classifyPoint(new Vector3Dd(1, 2, 2), 1e-12)).isEqualTo(GeometryContainment.Boundary);
        assertThat(halfSpace.classifyPoint(new Vector3Dd(0, 0, 0), 2.9)).isEqualTo(GeometryContainment.Inside);
        assertThat(halfSpace.classifyPoint(new Vector3Dd(0, 0, 0), 3.1)).isEqualTo(GeometryContainment.Boundary);
    }
}
