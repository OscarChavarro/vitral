package vsdk.toolkit.environment.geometry.volume;

import java.util.ArrayList;
import java.util.List;
import java.util.Random;
import java.util.function.Supplier;

import org.junit.jupiter.params.ParameterizedTest;
import org.junit.jupiter.params.provider.EnumSource;

import vsdk.toolkit.mathCore.linealAlgebra.Vector2Dd;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.element.GeometryContainment;
import vsdk.toolkit.environment.geometry.element.Ray;
import vsdk.toolkit.environment.geometry.element.RayBoundary;
import vsdk.toolkit.environment.geometry.element.RayCrossingQuery;
import vsdk.toolkit.environment.geometry.element.RayCrossingSupport;
import vsdk.toolkit.environment.geometry.element.RayFirstHitStatus;
import vsdk.toolkit.environment.geometry.element.RayHit;
import vsdk.toolkit.environment.geometry.element.RaySolidClassification;
import vsdk.toolkit.environment.geometry.element.RaySolidQueryStatus;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.within;

/**
The different queries of a solid have to agree: the first hit, the list of
crossings, the classification of a ray, the detail of a hit and the
containment of a point are implemented by different code.
*/
class SolidQueryConsistencyTest
{
    private static final double EPSILON = 1e-7;
    private static final double TOLERANCE = 1e-9;

    enum Case
    {
        BOX(() -> new Box(1, 2, 3)),
        BOX_WITH_CORNERS(() -> new Box(new Vector3Dd(0.2, -1, 0.5), new Vector3Dd(1.2, 1, 2))),
        SPHERE(() -> new Sphere(1.3)),
        TUBE(() -> new Tube(0.5, 1, 2)),
        FULL_TUBE(() -> new Tube(0, 1, 2)),
        REGULAR_PRISM(() -> new Prism(5, 1.2, 2)),
        CONCAVE_PRISM(SolidQueryConsistencyTest::createConcavePrism),
        ELLIPSOID(() -> new QuadricSurface(new Vector3Dd(1, 2, 3),
            new Vector3Dd(0.2, 0.1, 0.3), new Vector3Dd(0.1, 0, 0), -1)),
        HEIGHT_FIELD(HeightFieldTestFactory::createHills),
        HALF_SPACE(() -> new PlanarHalfSpace(1, 2, 2, -0.5));

        private final Supplier<Solid> factory;

        Case(Supplier<Solid> factory)
        {
            this.factory = factory;
        }

        Solid create()
        {
            return factory.get();
        }

        /** Center and half size of the region where the rays are aimed. */
        double[] region()
        {
            return this == HEIGHT_FIELD ? new double[] { 8, 3, 8, 7.5, 3.5, 7.5 } :
                new double[] { 0.3, 0.3, 0.6, 1.4, 1.4, 1.6 };
        }
    }

    private static Solid createConcavePrism()
    {
        ArrayList<Vector2Dd> base = new ArrayList<>();
        base.add(new Vector2Dd(0, 0));
        base.add(new Vector2Dd(2, 0));
        base.add(new Vector2Dd(2, 2));
        base.add(new Vector2Dd(1, 0.7));
        base.add(new Vector2Dd(0, 2));
        return new Prism(base, 1.5);
    }

    private static Vector3Dd randomPoint(Random random, double[] region, double scale)
    {
        return new Vector3Dd(
            region[0] + scale*region[3]*(2*random.nextDouble() - 1),
            region[1] + scale*region[4]*(2*random.nextDouble() - 1),
            region[2] + scale*region[5]*(2*random.nextDouble() - 1));
    }

    private static List<Ray> createRays(Case solidCase)
    {
        Random random = new Random(11);
        List<Ray> rays = new ArrayList<>();
        for ( int i = 0; i < 1500; i++ ) {
            Vector3Dd origin = randomPoint(random, solidCase.region(), i % 3 == 0 ? 0.6 : 3);
            Vector3Dd target = randomPoint(random, solidCase.region(), 1);
            rays.add(new Ray(origin, target.subtract(origin)));
        }
        return rays;
    }

    @ParameterizedTest
    @EnumSource(Case.class)
    void given_randomRays_when_queried_then_allTheAnswersAgree(Case solidCase)
    {
        // 1. Arrange
        Solid solid = solidCase.create();
        RayCrossingQuery everything = new RayCrossingQuery(0, Double.POSITIVE_INFINITY);
        int hits = 0;

        for ( Ray ray : createRays(solidCase) ) {
            String description = ray.getOrigin() + " " + ray.getDirection();
            RayHit hit = new RayHit();
            RayHit distanceHit = new RayHit(RayHit.DETAIL_NONE, false);
            RayHit queryHit = new RayHit();
            RayBoundary boundary = new RayBoundary();
            List<Double> crossings = new ArrayList<>();

            // Action
            boolean hasHit = solid.doIntersectionFirstHit(ray, hit);
            boolean hasDistance = solid.doIntersectionFirstHit(ray, distanceHit);
            boolean hasAny = solid.doIntersectionFirstHit(ray, null);
            RayFirstHitStatus status =
                solid.queryFirstHit(ray, everything, queryHit, boundary);
            RayCrossingSupport support = solid.emitRayCrossings(ray, everything,
                crossing -> crossings.add(crossing.getT()));

            // Assert
            assertThat(hasDistance).as(description).isEqualTo(hasHit);
            assertThat(hasAny).as(description).isEqualTo(hasHit);
            assertThat(status).as(description).isEqualTo(
                hasHit ? RayFirstHitStatus.Hit : RayFirstHitStatus.Miss);
            assertThat(support).as(description).isEqualTo(RayCrossingSupport.Supported);
            assertThat(crossings).as(description).isSorted();
            assertThat(crossings.isEmpty()).as(description).isEqualTo(!hasHit);
            if ( !hasHit ) {
                continue;
            }
            hits++;
            double t = hit.getRay().getT();
            assertThat(distanceHit.getHitDistance()).as(description).isCloseTo(t, within(EPSILON));
            assertThat(boundary.getT()).as(description).isCloseTo(t, within(EPSILON));
            assertThat(crossings.get(0)).as(description).isCloseTo(t, within(EPSILON));
            assertThat(hit.getNormal().length()).as(description).isCloseTo(1, within(EPSILON));
            assertThat(queryHit.getNormal().subtract(hit.getNormal()).length())
                .as(description).isLessThan(EPSILON);
            assertThat(hit.getPoint().subtract(ray.getOrigin().add(
                ray.getDirection().multiply(t))).length()).as(description).isLessThan(EPSILON);

            // A hit goes in or out of the solid according to its origin
            GeometryContainment origin = solid.classifyPoint(ray.getOrigin(), TOLERANCE);
            if ( origin == GeometryContainment.Inside || origin == GeometryContainment.Outside ) {
                double cosine = hit.getNormal().dotProduct(ray.getDirection());
                assertThat(origin == GeometryContainment.Inside ? cosine : -cosine)
                    .as(description).isGreaterThan(-EPSILON);
            }
        }
        assertThat(hits).isGreaterThan(300);
    }

    @ParameterizedTest
    @EnumSource(Case.class)
    void given_randomRays_when_classified_then_theSegmentsAgreeWithTheirMiddlePoints(
        Case solidCase)
    {
        // 1. Arrange
        Solid solid = solidCase.create();
        double end = 40;
        int insideSegments = 0;

        for ( Ray ray : createRays(solidCase) ) {
            RaySolidClassification result = new RaySolidClassification();

            // Action
            RaySolidQueryStatus status =
                solid.classifyRay(ray, new RayCrossingQuery(0, end), result);

            // Assert
            assertThat(status).isEqualTo(RaySolidQueryStatus.Supported);
            assertThat(result.getInsideSegments()).hasSize(result.getBoundaries().size() + 1);
            double start = 0;
            for ( int i = 0; i < result.getInsideSegments().size(); i++ ) {
                double next = i < result.getBoundaries().size() ? result.getBoundaries().get(i).getT() : end;
                assertThat(next).isGreaterThanOrEqualTo(start);
                if ( next - start > 1e-3 ) {
                    Vector3Dd middle = ray.getOrigin().add(
                        ray.getDirection().multiply((start + next)/2));
                    GeometryContainment containment = solid.classifyPoint(middle, TOLERANCE);
                    if ( containment == GeometryContainment.Inside ||
                         containment == GeometryContainment.Outside ) {
                        assertThat(result.getInsideSegments().get(i))
                            .as("%s at %s", ray.getOrigin(), middle)
                            .isEqualTo(containment == GeometryContainment.Inside);
                    }
                }
                if ( result.getInsideSegments().get(i) ) {
                    insideSegments++;
                }
                start = next;
            }
        }
        assertThat(insideSegments).isGreaterThan(300);
    }

    @ParameterizedTest
    @EnumSource(value = Case.class, mode = EnumSource.Mode.EXCLUDE, names = "SPHERE")
    void given_theBoundariesOfARay_when_theirDetailIsAsked_then_theNormalsAlternate(
        Case solidCase)
    {
        // 1. Arrange
        Solid solid = solidCase.create();
        int details = 0;

        for ( Ray ray : createRays(solidCase) ) {
            RaySolidClassification result = new RaySolidClassification();
            solid.classifyRay(ray, new RayCrossingQuery(0, 40), result);
            for ( int i = 0; i < result.getBoundaries().size(); i++ ) {
                RayHit detail = new RayHit();

                // Action
                RayFirstHitStatus status =
                    solid.querySurfaceDetail(ray, result.getBoundaries().get(i), detail);

                // Assert
                if ( status != RayFirstHitStatus.Hit ) {
                    assertThat(status).isEqualTo(RayFirstHitStatus.Indeterminate);
                    continue;
                }
                details++;
                double cosine = detail.getNormal().dotProduct(ray.getDirection());
                assertThat(result.getInsideSegments().get(i) ? cosine : -cosine)
                    .as("%s %s", ray.getOrigin(), ray.getDirection()).isGreaterThan(-EPSILON);
            }
        }
        assertThat(details).isGreaterThan(300);
    }

    @ParameterizedTest
    @EnumSource(Case.class)
    void given_anInterval_when_queried_then_onlyItsCrossingsAreReturned(Case solidCase)
    {
        // 1. Arrange
        Solid solid = solidCase.create();
        Ray ray = null;
        List<Double> all = new ArrayList<>();
        for ( Ray candidate : createRays(solidCase) ) {
            all.clear();
            solid.emitRayCrossings(candidate,
                new RayCrossingQuery(0, Double.POSITIVE_INFINITY), c -> all.add(c.getT()));
            if ( !all.isEmpty() && all.get(0) > 1 ) {
                ray = candidate;
                break;
            }
        }
        double first = all.get(0);

        // Action
        RayFirstHitStatus before = solid.queryFirstHit(ray,
            new RayCrossingQuery(0, first - 0.5), new RayHit(), new RayBoundary());
        RayFirstHitStatus around = solid.queryFirstHit(ray,
            new RayCrossingQuery(first - 0.5, first + 1e-4), new RayHit(), new RayBoundary());
        List<Double> later = new ArrayList<>();
        solid.emitRayCrossings(ray, new RayCrossingQuery(first + 1e-6,
            Double.POSITIVE_INFINITY), c -> later.add(c.getT()));

        // Assert
        assertThat(before).isEqualTo(RayFirstHitStatus.Miss);
        assertThat(around).isEqualTo(RayFirstHitStatus.Hit);
        assertThat(later).isEqualTo(all.subList(1, all.size()));
    }

    @ParameterizedTest
    @EnumSource(Case.class)
    void given_invalidInput_when_queried_then_itIsRejectedWithoutResults(Case solidCase)
    {
        // 1. Arrange
        Solid solid = solidCase.create();
        Vector3Dd origin = new Vector3Dd(5, 0.1, 0.2);
        Vector3Dd direction = new Vector3Dd(-1, 0, 0);
        RayCrossingQuery valid = new RayCrossingQuery(0, 100);
        Ray validRay = new Ray(origin, direction);
        Ray[] rays = {
            new Ray(new Vector3Dd(Double.NaN, 0, 0), direction),
            new Ray(new Vector3Dd(0, Double.POSITIVE_INFINITY, 0), direction),
            new Ray(origin, new Vector3Dd(0, 0, 0)),
            validRay, validRay, validRay };
        RayCrossingQuery[] queries = { valid, valid, valid,
            new RayCrossingQuery(5, 1), new RayCrossingQuery(Double.NaN, 1),
            new RayCrossingQuery(0, Double.NaN) };

        for ( int i = 0; i < rays.length; i++ ) {
            List<Double> crossings = new ArrayList<>();
            RaySolidClassification classification = new RaySolidClassification();

            // Action
            RayCrossingSupport support = solid.emitRayCrossings(rays[i], queries[i],
                c -> crossings.add(c.getT()));
            RaySolidQueryStatus status = solid.classifyRay(rays[i], queries[i], classification);
            RayFirstHitStatus firstHit =
                solid.queryFirstHit(rays[i], queries[i], new RayHit(), new RayBoundary());

            // Assert
            assertThat(support).as("input %d", i).isEqualTo(RayCrossingSupport.InvalidInput);
            assertThat(status).as("input %d", i).isEqualTo(RaySolidQueryStatus.InvalidInput);
            assertThat(firstHit).as("input %d", i).isEqualTo(RayFirstHitStatus.InvalidInput);
            assertThat(crossings).isEmpty();
            assertThat(classification.getInsideSegments()).isEmpty();
        }
    }

    @ParameterizedTest
    @EnumSource(Case.class)
    void given_invalidPoints_when_classified_then_theyAreRejected(Case solidCase)
    {
        // 1. Arrange
        Solid solid = solidCase.create();
        Vector3Dd point = new Vector3Dd(0.1, 0.1, 0.1);

        // Action
        GeometryContainment notFinite =
            solid.classifyPoint(new Vector3Dd(Double.NaN, 0, 0), TOLERANCE);
        GeometryContainment negativeTolerance = solid.classifyPoint(point, -1);
        GeometryContainment notANumber = solid.classifyPoint(point, Double.NaN);

        // Assert
        assertThat(notFinite).isEqualTo(GeometryContainment.InvalidInput);
        assertThat(negativeTolerance).isEqualTo(GeometryContainment.InvalidInput);
        assertThat(notANumber).isEqualTo(GeometryContainment.InvalidInput);
    }

    @ParameterizedTest
    @EnumSource(value = Case.class,
        names = { "BOX", "BOX_WITH_CORNERS", "SPHERE", "ELLIPSOID", "HEIGHT_FIELD", "HALF_SPACE" })
    void given_randomBoxes_when_certified_then_theirPointsAgree(Case solidCase)
    {
        // 1. Arrange
        Solid solid = solidCase.create();
        Random random = new Random(5);
        int inside = 0;
        int outside = 0;

        for ( int i = 0; i < 1500; i++ ) {
            Vector3Dd center = randomPoint(random, solidCase.region(), 1.5);
            double size = 0.3*random.nextDouble();
            Vector3Dd halfWidths = new Vector3Dd(size, size/2, size/3);

            // Action
            GeometryContainment box = solid.classifyBoxCertified(center, halfWidths);
            GeometryContainment point = solid.classifyPointCertified(center, 0);

            // Assert
            if ( box != GeometryContainment.Inside && box != GeometryContainment.Outside ) {
                continue;
            }
            if ( box == GeometryContainment.Inside ) {
                inside++;
            }
            else {
                outside++;
            }
            assertThat(point).isIn(box, GeometryContainment.Indeterminate);
            for ( int corner = 0; corner < 8; corner++ ) {
                Vector3Dd p = center.add(new Vector3Dd(
                    (corner & 1) == 0 ? size : -size,
                    (corner & 2) == 0 ? size/2 : -size/2,
                    (corner & 4) == 0 ? size/3 : -size/3));
                assertThat(solid.classifyPoint(p, 0)).as("%s", p)
                    .isIn(box, GeometryContainment.Boundary, GeometryContainment.Indeterminate);
            }
        }
        assertThat(inside).isGreaterThan(solidCase == Case.HEIGHT_FIELD ? -1 : 10);
        assertThat(outside).isGreaterThan(20);
    }
}
