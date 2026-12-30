package vsdk.toolkit.environment.geometry.volume;

import org.junit.jupiter.api.Test;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.Geometry;
import vsdk.toolkit.environment.geometry.element.GeometryContainment;
import vsdk.toolkit.environment.geometry.element.Ray;
import vsdk.toolkit.environment.geometry.element.RayBoundary;
import vsdk.toolkit.environment.geometry.element.RayCrossingKind;
import vsdk.toolkit.environment.geometry.element.RayCrossingQuery;
import vsdk.toolkit.environment.geometry.element.RayCrossingSupport;
import vsdk.toolkit.environment.geometry.element.RayCrossingTestCollector;
import vsdk.toolkit.environment.geometry.element.RayFirstHitStatus;
import vsdk.toolkit.environment.geometry.element.RayHit;
import vsdk.toolkit.environment.geometry.element.RaySolidClassification;
import vsdk.toolkit.environment.geometry.element.RaySolidQueryStatus;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolid;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolidTopologySummary;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolidValidationEngine;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidFace;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidHalfEdge;
import vsdk.toolkit.environment.scene.SimpleBody;
import vsdk.toolkit.environment.scene.csg.CsgBodyOperand;
import vsdk.toolkit.environment.scene.csg.CsgOperation;
import vsdk.toolkit.environment.scene.csg.CsgRayClassification;
import vsdk.toolkit.environment.scene.csg.CsgRothRayClassifier;
import vsdk.toolkit.environment.scene.csg.CsgTree;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.within;

class ConePartsTest
{
    private static Cone frustumWith(int parts)
    {
        // Radius 2 at z = 0, 1 at z = 2: the side is at radius 1.5 at z = 1
        return new Cone(2, 1, 2, (parts & SIDE) != 0, (parts & BOTTOM) != 0, (parts & TOP) != 0);
    }

    private static double firstHit(Geometry geometry, Ray ray)
    {
        RayHit hit = new RayHit();
        return geometry.doIntersectionFirstHit(ray, hit) ? hit.getHitDistance() : -1.0;
    }

    private static double brepVolume(PolyhedralBoundedSolid solid)
    {
        double sum = 0;
        for ( int i = 0; i < solid.getPolygonsList().size(); i++ ) {
            _PolyhedralBoundedSolidFace face = solid.getPolygonsList().get(i);
            for ( int j = 0; j < face.getBoundariesList().size(); j++ ) {
                _PolyhedralBoundedSolidHalfEdge first = face.getBoundariesList().get(j).getBoundaryStartHalfEdge();
                _PolyhedralBoundedSolidHalfEdge he = first;
                do {
                    Vector3Dd a = he.getStartingVertex().getPosition();
                    Vector3Dd b = he.next().getStartingVertex().getPosition();
                    sum += first.getStartingVertex().getPosition().dotProduct(a.crossProduct(b)) / 6.0;
                    he = he.next();
                } while ( he != first );
            }
        }
        return sum;
    }

    private static final double TOLERANCE = 1.0e-9;

    private static final int SIDE = 1;

    private static final int BOTTOM = 2;

    private static final int TOP = 4;

    private static final Ray down = Ray.fromAffine(new Vector3Dd(0.5, 0.25, 5), new Vector3Dd(0, 0, -1));

    private static final Ray across = Ray.fromAffine(new Vector3Dd(5, 0, 1), new Vector3Dd(-1, 0, 0));

    @Test
    void OnlyTheClosedCombinationIsASolid()
    {
        for ( int parts = 0; parts < 8; parts++ ) {
            // 1. Arrange
            Cone cone = frustumWith(parts);

            // Action
            boolean closed = cone.isClosed();

            // Assert
            assertThat(parts == (SIDE | BOTTOM | TOP)).as(String.valueOf("parts " + parts)).isEqualTo(closed);
            assertThat((parts & SIDE) != 0).isEqualTo(cone.hasSide());
            assertThat((parts & BOTTOM) != 0).isEqualTo(cone.hasBottom());
            assertThat((parts & TOP) != 0).isEqualTo(cone.hasTop());
        }
        // A disk of radius 0 is not needed to close the cone
        assertThat(new Cone(1, 0, 2, true, true, false).isClosed()).isTrue();
        assertThat(new Cone(0, 1, 2, true, false, true).isClosed()).isTrue();
        assertThat(new Cone(1, 0, 2, true, false, true).isClosed()).isFalse();
    }

    @Test
    void RaysHitOnlyThePartsThatArePresent()
    {
        for ( int parts = 0; parts < 8; parts++ ) {
            // 1. Arrange
            Cone cone = frustumWith(parts);
            double downExpected = ((parts & TOP) != 0) ? 3.0 : ((parts & BOTTOM) != 0) ? 5.0 : -1.0;
            double acrossExpected = ((parts & SIDE) != 0) ? 3.5 : -1.0;
            RayHit detail = new RayHit(RayHit.DETAIL_POINT | RayHit.DETAIL_NORMAL, false);
            RayBoundary boundary = new RayBoundary();

            // Action
            double downT = firstHit(cone, down);
            double acrossT = firstHit(cone, across);
            RayFirstHitStatus status = cone.queryFirstHit(across, new RayCrossingQuery(0, 100), detail, boundary);
            // From just after the first side hit, the side is hit again at x = -1.5
            RayHit second = new RayHit();
            RayFirstHitStatus secondStatus = cone.queryFirstHit(across, new RayCrossingQuery(3.6, 100), second);

            // Assert
            assertThat(downExpected).as(String.valueOf("parts " + parts)).isCloseTo(downT, within(TOLERANCE));
            assertThat(acrossExpected).as(String.valueOf("parts " + parts)).isCloseTo(acrossT, within(TOLERANCE));
            if ( (parts & SIDE) != 0 ) {
                assertThat(status).isEqualTo(RayFirstHitStatus.Hit);
                assertThat(boundary.getT()).isCloseTo(3.5, within(TOLERANCE));
                assertThat(detail.getPoint().subtract(new Vector3Dd(1.5, 0, 1)).length()).isCloseTo(0.0, within(TOLERANCE));
                // The side leans in by 1/2 per unit of height
                assertThat(detail.getNormal().subtract(new Vector3Dd(2, 0, 1).normalized()).length()).isCloseTo(0.0, within(TOLERANCE));
                assertThat(secondStatus).isEqualTo(RayFirstHitStatus.Hit);
                assertThat(second.getHitDistance()).isCloseTo(6.5, within(TOLERANCE));
            }
            else {
                assertThat(status).isEqualTo(RayFirstHitStatus.Miss);
                assertThat(secondStatus).isEqualTo(RayFirstHitStatus.Miss);
            }
        }
    }

    @Test
    void CrossingsEnterAndLeaveOnlyTheClosedCone()
    {
        for ( int parts = 0; parts < 8; parts++ ) {
            // 1. Arrange
            Cone cone = frustumWith(parts);
            RayCrossingTestCollector acrossCrossings = new RayCrossingTestCollector();
            RayCrossingTestCollector downCrossings = new RayCrossingTestCollector();

            // Action
            RayCrossingSupport support1 = cone.emitRayCrossings(across, new RayCrossingQuery(0, 100), acrossCrossings);
            RayCrossingSupport support2 = cone.emitRayCrossings(down, new RayCrossingQuery(0, 100), downCrossings);

            // Assert
            assertThat(support1).isEqualTo(RayCrossingSupport.Supported);
            assertThat(support2).isEqualTo(RayCrossingSupport.Supported);
            int disks = (((parts & BOTTOM) != 0) ? 1 : 0) + (((parts & TOP) != 0) ? 1 : 0);
            assertThat(((parts & SIDE) != 0) ? 2 : 0).as(String.valueOf("parts " + parts)).isEqualTo(acrossCrossings.roots.size());
            assertThat(disks).as(String.valueOf("parts " + parts)).isEqualTo(downCrossings.roots.size());
            boolean closed = parts == (SIDE | BOTTOM | TOP);
            for ( int i = 0; i < acrossCrossings.roots.size(); i++ ) {
                assertThat(i == 0 ? 3.5 : 6.5).isCloseTo(acrossCrossings.roots.get(i), within(TOLERANCE));
                RayCrossingKind expected = !closed ? RayCrossingKind.Tangent :
                    i == 0 ? RayCrossingKind.Entering : RayCrossingKind.Leaving;
                assertThat(expected).isEqualTo(acrossCrossings.kinds.get(i));
            }
            if ( disks == 2 ) {
                assertThat(downCrossings.roots.get(0)).isCloseTo(3.0, within(TOLERANCE));
                assertThat(downCrossings.roots.get(1)).isCloseTo(5.0, within(TOLERANCE));
            }
        }
    }

    @Test
    void RothClassificationOnlyForTheClosedCone()
    {
        for ( int parts = 0; parts < 8; parts++ ) {
            // 1. Arrange
            Cone cone = frustumWith(parts);
            RaySolidClassification result = new RaySolidClassification();

            // Action
            RaySolidQueryStatus status = cone.classifyRay(across, new RayCrossingQuery(0, 100), result);
            GeometryContainment center = cone.classifyPoint(new Vector3Dd(0, 0, 1), 1e-6);
            int legacyCenter = cone.doContainmentTest(new Vector3Dd(0, 0, 1), 1e-6);
            int legacyOnBottom = cone.doContainmentTest(new Vector3Dd(0.5, 0, 0), 1e-6);
            int legacyOnSide = cone.doContainmentTest(new Vector3Dd(0, 1.5, 1), 1e-6);

            // Assert
            if ( parts == (SIDE | BOTTOM | TOP) ) {
                assertThat(status).isEqualTo(RaySolidQueryStatus.Supported);
                assertThat(result.getBoundaries().size()).isEqualTo(2);
                assertThat(result.getInsideSegments().size()).isEqualTo(3);
                assertThat(result.getBoundaries().get(0).getT()).isCloseTo(3.5, within(TOLERANCE));
                assertThat(result.getBoundaries().get(1).getT()).isCloseTo(6.5, within(TOLERANCE));
                assertThat(result.getInsideSegments().get(0)).isFalse();
                assertThat(result.getInsideSegments().get(1)).isTrue();
                assertThat(result.getInsideSegments().get(2)).isFalse();
                assertThat(center).isEqualTo(GeometryContainment.Inside);
                assertThat(legacyCenter).isEqualTo(Geometry.INSIDE);
            }
            else {
                assertThat(status).as(String.valueOf("parts " + parts)).isEqualTo(RaySolidQueryStatus.Unsupported);
                assertThat(result.getBoundaries().size()).isEqualTo(0);
                assertThat(center).isEqualTo(GeometryContainment.Unsupported);
                // An open cone has no interior, only its surface
                assertThat(legacyCenter).isEqualTo(Geometry.OUTSIDE);
                assertThat(((parts & BOTTOM) != 0) ? Geometry.LIMIT : Geometry.OUTSIDE).isEqualTo(legacyOnBottom);
                assertThat(((parts & SIDE) != 0) ? Geometry.LIMIT : Geometry.OUTSIDE).isEqualTo(legacyOnSide);
            }
        }
    }

    @Test
    void ClassifiesRaysThroughTangentToAndMissingTheClosedCone()
    {
        // 1. Arrange
        Cone cone = new Cone(1, 0, 2);
        // Down the axis from above the apex; along the side line x = 1 - z/2 from outside; far away
        Ray axis = Ray.fromAffine(new Vector3Dd(0, 0, 3), new Vector3Dd(0, 0, -1));
        Ray grazing = Ray.fromAffine(new Vector3Dd(1, -3, 0), new Vector3Dd(0, 1, 0));
        Ray miss = Ray.fromAffine(new Vector3Dd(5, 5, 1), new Vector3Dd(0, 1, 0));
        RaySolidClassification a = new RaySolidClassification();
        RaySolidClassification g = new RaySolidClassification();
        RaySolidClassification m = new RaySolidClassification();

        // Action
        RaySolidQueryStatus s1 = cone.classifyRay(axis, new RayCrossingQuery(0, 10), a);
        RaySolidQueryStatus s2 = cone.classifyRay(grazing, new RayCrossingQuery(0, 10), g);
        RaySolidQueryStatus s3 = cone.classifyRay(miss, new RayCrossingQuery(0, 10), m);
        // Starting inside the cone, below the apex
        RaySolidClassification inside = new RaySolidClassification();
        RaySolidQueryStatus s4 = cone.classifyRay(axis, new RayCrossingQuery(2, 10), inside);

        // Assert
        assertThat(s1).isEqualTo(RaySolidQueryStatus.Supported);
        assertThat(a.getBoundaries().size()).isEqualTo(2);
        assertThat(a.getBoundaries().get(0).getT()).isCloseTo(1.0, within(TOLERANCE));
        assertThat(a.getBoundaries().get(1).getT()).isCloseTo(3.0, within(TOLERANCE));
        // A line touching the rim encloses no interior
        assertThat(s2).isEqualTo(RaySolidQueryStatus.Supported);
        assertThat(g.getBoundaries().size()).isEqualTo(0);
        assertThat(g.getInsideSegments().get(0)).isFalse();
        assertThat(s3).isEqualTo(RaySolidQueryStatus.Supported);
        assertThat(m.getBoundaries().size()).isEqualTo(0);
        assertThat(s4).isEqualTo(RaySolidQueryStatus.Supported);
        assertThat(inside.getInsideSegments().get(0)).isTrue();
        assertThat(inside.getBoundaries().size()).isEqualTo(1);
        assertThat(inside.getBoundaries().get(0).getT()).isCloseTo(3.0, within(TOLERANCE));
    }

    @Test
    void TheClosedConeTakesPartInCsgWithABox()
    {
        // 1. Arrange
        // A cylinder of radius 1 from z = 0 to 2 and a box from x = 0 to 2 around it
        SimpleBody cylinder = new SimpleBody();
        SimpleBody box = new SimpleBody();
        cylinder.setGeometry(new Cone(1, 1, 2));
        box.setGeometry(new Box(new Vector3Dd(0, -1, 0), new Vector3Dd(2, 1, 2)));
        CsgBodyOperand c = new CsgBodyOperand(cylinder);
        CsgBodyOperand b = new CsgBodyOperand(box);
        CsgTree unionTree = new CsgTree(CsgOperation.UNION);
        CsgTree difference = new CsgTree(CsgOperation.DIFFERENCE);
        assertThat(unionTree.addOperand(c)).isTrue(); assertThat(unionTree.addOperand(b)).isTrue();
        assertThat(difference.addOperand(c)).isTrue(); assertThat(difference.addOperand(b)).isTrue();
        Ray alongX = Ray.fromAffine(new Vector3Dd(-3, 0, 1), new Vector3Dd(1, 0, 0));
        CsgRayClassification u = new CsgRayClassification();
        CsgRayClassification d = new CsgRayClassification();

        // Action
        RaySolidQueryStatus s1 = CsgRothRayClassifier.classify(unionTree, alongX, new RayCrossingQuery(0, 20), u);
        RaySolidQueryStatus s2 = CsgRothRayClassifier.classify(difference, alongX, new RayCrossingQuery(0, 20), d);

        // Assert
        assertThat(s1).isEqualTo(RaySolidQueryStatus.Supported);
        assertThat(u.getSolid().getBoundaries().size()).isEqualTo(2);
        assertThat(u.getSolid().getBoundaries().get(0).getT()).isCloseTo(2.0, within(TOLERANCE));
        assertThat(u.getSolid().getBoundaries().get(1).getT()).isCloseTo(5.0, within(TOLERANCE));
        assertThat(s2).isEqualTo(RaySolidQueryStatus.Supported);
        assertThat(d.getSolid().getBoundaries().size()).isEqualTo(2);
        assertThat(d.getSolid().getBoundaries().get(0).getT()).isCloseTo(2.0, within(TOLERANCE));
        assertThat(d.getSolid().getBoundaries().get(1).getT()).isCloseTo(3.0, within(TOLERANCE));

        // An open cylinder cannot take part
        SimpleBody open = new SimpleBody();
        open.setGeometry(new Cone(1, 1, 2, true, false, true));
        CsgBodyOperand o = new CsgBodyOperand(open);
        CsgTree openUnion = new CsgTree(CsgOperation.UNION);
        assertThat(openUnion.addOperand(o)).isTrue(); assertThat(openUnion.addOperand(b)).isTrue();
        CsgRayClassification ou = new CsgRayClassification();
        assertThat(CsgRothRayClassifier.classify(openUnion, alongX, new RayCrossingQuery(0, 20), ou)).isEqualTo(RaySolidQueryStatus.Unsupported);
    }

    @Test
    void ExportsAValidBrepForEveryCombination()
    {
        // Shells, faces and vertices with n sides; -1: the closed solid, not counted
        int n = 24;
        int[][] expected = {
            { 0, 0, 0 },                    // nothing
            { 1, -1, -1 },                  // side: the lamina of genus 1
            { 1, 2, n },                    // bottom disk
            { 1, 2 * n + 2, 3 * n },        // side and bottom: a cup
            { 1, 2, n },                    // top disk
            { 1, 2 * n + 2, 3 * n },        // side and top: a cup
            { 2, 4, 2 * n },                // both disks
            { 1, -1, -1 }                   // closed
        };
        for ( int parts = 0; parts < 8; parts++ ) {
            // 1. Arrange
            Cone cone = frustumWith(parts);

            // Action
            PolyhedralBoundedSolid solid = cone.exportToPolyhedralBoundedSolid(n, 1);
            PolyhedralBoundedSolidTopologySummary summary = PolyhedralBoundedSolidTopologySummary.from(solid);

            // Assert
            if ( parts != 0 ) {
                assertThat(PolyhedralBoundedSolidValidationEngine.validateIntermediate(solid, false)).as(String.valueOf("parts " + parts)).isTrue();
            }
            assertThat(expected[parts][0]).as(String.valueOf("parts " + parts)).isEqualTo(summary.getShellCount());
            if ( expected[parts][1] >= 0 ) {
                assertThat(expected[parts][1]).as(String.valueOf("parts " + parts)).isEqualTo(summary.getFaceCount());
                assertThat(expected[parts][2]).as(String.valueOf("parts " + parts)).isEqualTo(summary.getVertexCount());
            }
            // Only the closed cone encloses a volume: the frustum's is 14 pi / 3
            double volume = parts == 7 ? 14.0 * Math.PI / 3.0 : 0.0;
            assertThat(volume).as(String.valueOf("parts " + parts)).isCloseTo(brepVolume(solid), within(0.02 * 14.0 * Math.PI / 3.0));
            // The B-rep is hit where the cone is, within the chord of its polygons
            if ( parts != 0 ) {
                assertThat(firstHit(cone, down)).as(String.valueOf("parts " + parts)).isCloseTo(firstHit(solid, down), within(0.02));
                assertThat(firstHit(cone, across)).as(String.valueOf("parts " + parts)).isCloseTo(firstHit(solid, across), within(0.02));
            }
        }
    }

    @Test
    void ExportsTheCupsOfACylinderAndTheDiskOfAConeWithApex()
    {
        // 1. Arrange
        Cone cup = new Cone(1.5, 1.5, 3, true, true, false);
        Cone apexUp = new Cone(1, 0, 2, false, true, true);

        // Action
        PolyhedralBoundedSolid cupSolid = cup.exportToPolyhedralBoundedSolid(12, 1);
        PolyhedralBoundedSolid disk = apexUp.exportToPolyhedralBoundedSolid(12, 1);
        // withCaps false keeps only the side
        PolyhedralBoundedSolid none = apexUp.exportToPolyhedralBoundedSolid(12, 1, false);

        // Assert
        assertThat(PolyhedralBoundedSolidValidationEngine.validateIntermediate(cupSolid, false)).isTrue();
        assertThat(cupSolid.getPolygonsList().size()).isEqualTo(26);
        assertThat(brepVolume(cupSolid)).isCloseTo(0.0, within(1e-9));
        // The top disk of radius 0 does not exist
        assertThat(disk.getPolygonsList().size()).isEqualTo(2);
        assertThat(none.getPolygonsList().size()).isEqualTo(0);
    }
}
