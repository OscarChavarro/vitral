package vsdk.toolkit.environment.geometry.surface;

import java.util.ArrayList;
import org.junit.jupiter.api.Test;
import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.mathCore.linealAlgebra.Vector2Dd;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.Geometry;
import vsdk.toolkit.environment.geometry.element.GeometryBounds;
import vsdk.toolkit.environment.geometry.element.Ray;
import vsdk.toolkit.environment.geometry.element.RayBoundary;
import vsdk.toolkit.environment.geometry.element.RayCrossingKind;
import vsdk.toolkit.environment.geometry.element.RayCrossingQuery;
import vsdk.toolkit.environment.geometry.element.RayCrossingSupport;
import vsdk.toolkit.environment.geometry.element.RayCrossingTestCollector;
import vsdk.toolkit.environment.geometry.element.RayFirstHitStatus;
import vsdk.toolkit.environment.geometry.element.RayHit;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolid;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolidTopologySummary;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolidValidationEngine;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidFace;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidHalfEdge;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.within;

class PolygonMeshTest
{
    private static ArrayList<Vector3Dd> points(double[][] xyz, int n)
    {
        ArrayList<Vector3Dd> result = new ArrayList<Vector3Dd>();
        for ( int i = 0; i < n; i++ ) {
            result.add(new Vector3Dd(xyz[i][0], xyz[i][1], xyz[i][2]));
        }
        return result;
    }

    private static ArrayList<ArrayList<Integer> > polygons(int[] indexes, int n)
    {
        ArrayList<ArrayList<Integer> > result = new ArrayList<ArrayList<Integer> >();
        ArrayList<Integer> face = new ArrayList<Integer>();
        for ( int i = 0; i < n; i++ ) {
            if ( indexes[i] < 0 ) {
                result.add(face);
                face = new ArrayList<Integer>();
            }
            else {
                face.add(indexes[i]);
            }
        }
        return result;
    }

    private static Ray downAt(double x, double y)
    {
        return Ray.fromAffine(new Vector3Dd(x, y, 5), new Vector3Dd(0, 0, -1));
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

    private static final double[][] L_POINTS = { {0,0,0}, {2,0,0}, {2,0.7,0}, {0.7,0.7,0}, {0.7,2,0}, {0,2,0} };

    private static final int[] L_FACE = { 0, 1, 2, 3, 4, 5, -1 };

    private static final double[][] CUBE_POINTS = { {0,0,0}, {1,0,0}, {1,1,0}, {0,1,0}, {0,0,1}, {1,0,1}, {1,1,1}, {0,1,1} };

    private static final int[] CUBE_FACES = { 0,3,2,1,-1, 4,5,6,7,-1, 0,1,5,4,-1, 1,2,6,5,-1, 2,3,7,6,-1, 3,0,4,7,-1 };

    @Test
    void AConcaveFaceIsHitOnlyInside()
    {
        // 1. Arrange
        PolygonMesh mesh = new PolygonMesh(points(L_POINTS, 6), polygons(L_FACE, 7));

        // Action
        double inArm = firstHit(mesh, downAt(1.5, 0.3));
        double inNotch = firstHit(mesh, downAt(1.5, 1.5));
        double onBorder = firstHit(mesh, downAt(0.7, 1.5));
        double outside = firstHit(mesh, downAt(-0.1, 1));

        // Assert
        assertThat(mesh.isValid()).isTrue();
        assertThat(mesh.getFaceCount()).isEqualTo(1);
        assertThat((int)mesh.getFace(0).size()).isEqualTo(6);
        assertThat(inArm).isCloseTo(5.0, within(TOLERANCE));
        assertThat(inNotch).isEqualTo(-1.0);
        assertThat(onBorder).isCloseTo(5.0, within(TOLERANCE));
        assertThat(outside).isEqualTo(-1.0);
    }

    @Test
    void MeanValueCoordinatesInterpolateLinearAttributesExactly()
    {
        // 1. Arrange
        // u = x / 2 and v = y / 2, a linear function, on the concave hexagon;
        // the normals lean along x linearly
        ArrayList<Vector3Dd> positions = points(L_POINTS, 6);
        ArrayList<Vector2Dd> uvs = new ArrayList<Vector2Dd>();
        ArrayList<Vector3Dd> normals = new ArrayList<Vector3Dd>();
        for ( int i = 0; i < 6; i++ ) {
            uvs.add(new Vector2Dd(L_POINTS[i][0] / 2, L_POINTS[i][1] / 2));
            normals.add(new Vector3Dd(L_POINTS[i][0] - 1, 0, 1));
        }
        PolygonMesh mesh = new PolygonMesh(positions, polygons(L_FACE, 7), normals, new ArrayList<ColorRgb>(), uvs, false, true, 0.5);
        RayHit hit = new RayHit(RayHit.DETAIL_POINT | RayHit.DETAIL_NORMAL | RayHit.DETAIL_UV, false);
        RayBoundary boundary = new RayBoundary();

        // Action
        RayFirstHitStatus status = mesh.queryFirstHit(downAt(0.3, 1.6), new RayCrossingQuery(0, 10), hit, boundary);

        // Assert
        assertThat(status).isEqualTo(RayFirstHitStatus.Hit);
        assertThat(boundary.getSurfaceIndex()).isEqualTo(0);
        assertThat(hit.getU()).isCloseTo(0.15, within(TOLERANCE));
        assertThat(hit.getV()).isCloseTo(0.8, within(TOLERANCE));
        assertThat(hit.getNormal().subtract(new Vector3Dd(-0.7, 0, 1).normalized()).length()).isCloseTo(0.0, within(TOLERANCE));
        assertThat(mesh.isConvex()).isFalse();
        assertThat(mesh.isSolid()).isTrue();
        assertThat(mesh.getCreaseAngle()).isEqualTo(0.5);

        // Action
        RayHit detail = new RayHit(RayHit.DETAIL_UV, false);
        RayFirstHitStatus status2 = mesh.querySurfaceDetail(downAt(0.3, 1.6), boundary, detail);

        // Assert
        assertThat(status2).isEqualTo(RayFirstHitStatus.Hit);
        assertThat(detail.getU()).isCloseTo(0.15, within(TOLERANCE));
    }

    @Test
    void EmitsEveryFaceCrossedInOrder()
    {
        // 1. Arrange
        PolygonMesh cube = new PolygonMesh(points(CUBE_POINTS, 8), polygons(CUBE_FACES, 30));
        RayCrossingTestCollector crossings = new RayCrossingTestCollector();

        // Action
        RayCrossingSupport support = cube.emitRayCrossings(downAt(0.5, 0.25), new RayCrossingQuery(0, 10), crossings);

        // Assert
        assertThat(support).isEqualTo(RayCrossingSupport.Supported);
        assertThat(crossings.roots.size()).isEqualTo(2);
        assertThat(crossings.roots.get(0)).isCloseTo(4.0, within(TOLERANCE));
        assertThat(crossings.roots.get(1)).isCloseTo(5.0, within(TOLERANCE));
        assertThat(crossings.surfaceIndices.get(0)).isEqualTo(1);
        assertThat(crossings.surfaceIndices.get(1)).isEqualTo(0);
        assertThat(crossings.kinds.get(0)).isEqualTo(RayCrossingKind.Unclassified);
    }

    @Test
    void AClosedMeshExportsTheSolidItBounds()
    {
        // 1. Arrange
        PolygonMesh cube = new PolygonMesh(points(CUBE_POINTS, 8), polygons(CUBE_FACES, 30));

        // Action
        PolyhedralBoundedSolid solid = cube.exportToPolyhedralBoundedSolid();

        // Assert
        assertThat(solid).isNotNull();
        assertThat(PolyhedralBoundedSolidValidationEngine.validateIntermediate(solid, false)).isTrue();
        assertThat(solid.getPolygonsList().size()).isEqualTo(6);
        assertThat(brepVolume(solid)).isCloseTo(1.0, within(TOLERANCE));
    }

    @Test
    void AnOpenMeshExportsALaminaWithItsChordsSplitOnTheBack()
    {
        // 1. Arrange
        // Two triangles sharing the chord 0-2 (both ends on the border), and a
        // pentagon with a quadrilateral and a triangle around an inner vertex 6
        double[][] squarePoints = { {0,0,0}, {2,0,0}, {2,2,0}, {0,2,0} };
        int[] squareFaces = { 0,1,2,-1, 0,2,3,-1 };
        double[][] fanPoints = { {0,0,0}, {2,0,0}, {3,1,0}, {2,2,0}, {0,2,0}, {-1,1,0}, {1,1,0} };
        int[] fanFaces = { 0,1,2,3,6,-1, 3,4,5,6,-1, 5,0,6,-1 };
        PolygonMesh square = new PolygonMesh(points(squarePoints, 4), polygons(squareFaces, 8));
        PolygonMesh fan = new PolygonMesh(points(fanPoints, 7), polygons(fanFaces, fanFaces.length));

        // Action
        PolyhedralBoundedSolid squareSolid = square.exportToPolyhedralBoundedSolid();
        PolyhedralBoundedSolid fanSolid = fan.exportToPolyhedralBoundedSolid();

        // Assert
        assertThat(squareSolid).isNotNull();
        assertThat(PolyhedralBoundedSolidValidationEngine.validateIntermediate(squareSolid, false)).isTrue();
        PolyhedralBoundedSolidTopologySummary summary = PolyhedralBoundedSolidTopologySummary.from(squareSolid);
        assertThat(summary.getShellCount()).isEqualTo(1);
        assertThat(summary.getFaceCount()).isEqualTo(4);
        // The 4 corners are shared; the back chord has its middle vertex
        assertThat(summary.getVertexCount()).isEqualTo(5);
        assertThat(brepVolume(squareSolid)).isCloseTo(0.0, within(TOLERANCE));
        assertThat(firstHit(square, downAt(1.5, 0.5))).isCloseTo(firstHit(squareSolid, downAt(1.5, 0.5)), within(TOLERANCE));

        assertThat(fanSolid).isNotNull();
        assertThat(PolyhedralBoundedSolidValidationEngine.validateIntermediate(fanSolid, false)).isTrue();
        summary = PolyhedralBoundedSolidTopologySummary.from(fanSolid);
        assertThat(summary.getFaceCount()).isEqualTo(6);
        // 6 border vertices shared, the inner one copied
        assertThat(summary.getVertexCount()).isEqualTo(8);
        assertThat(brepVolume(fanSolid)).isCloseTo(0.0, within(TOLERANCE));
    }

    @Test
    void InvalidAndNonManifoldMeshesAreReported()
    {
        // 1. Arrange
        int[] outOfRange = { 0, 1, 9, -1, 0 };
        int[] fin = { 0,1,2,-1, 1,0,3,-1, 0,1,4,-1 };
        double[][] finPoints = { {0,0,0}, {1,0,0}, {0,1,0}, {0,-1,0}, {0,0,1} };
        PolygonMesh invalid = new PolygonMesh(points(L_POINTS, 6), polygons(outOfRange, 4));
        PolygonMesh nonManifold = new PolygonMesh(points(finPoints, 5), polygons(fin, 12));
        GeometryBounds bounds = new GeometryBounds();

        // Action
        invalid.getBounds(bounds);

        // Assert
        assertThat(invalid.isValid()).isFalse();
        assertThat(bounds.getKind()).isEqualTo(GeometryBounds.Kind.Indeterminate);
        assertThat(firstHit(invalid, downAt(0.2, 0.2))).isEqualTo(-1.0);
        assertThat(invalid.exportToPolyhedralBoundedSolid()).isNull();
        // Two faces on the same side of edge 0-1
        assertThat(nonManifold.isValid()).isTrue();
        assertThat(nonManifold.exportToPolyhedralBoundedSolid()).isNull();
    }

    @Test
    void given_aHit_when_askingItsDetailAgain_then_itIsTheSame()
    {
        // 1. Arrange
        PolygonMesh cube = new PolygonMesh(points(CUBE_POINTS, 8), polygons(CUBE_FACES, 30));
        Ray ray = downAt(0.25, 0.5);
        RayHit hit = new RayHit(RayHit.DETAIL_ALL);
        RayHit detail = new RayHit(RayHit.DETAIL_ALL);
        RayHit extra = new RayHit(RayHit.DETAIL_ALL);
        RayBoundary boundary = new RayBoundary();
        assertThat(cube.queryFirstHit(ray, new RayCrossingQuery(0, 100), hit, boundary))
            .isEqualTo(RayFirstHitStatus.Hit);

        // Action
        RayFirstHitStatus status = cube.querySurfaceDetail(ray, boundary, detail);
        cube.doExtraInformation(ray, boundary.getT(), extra);

        // Assert
        assertThat(status).isEqualTo(RayFirstHitStatus.Hit);
        assertThat(boundary.getSurfaceIndex()).isEqualTo(1);
        assertThat(hit.getPoint().subtract(new Vector3Dd(0.25, 0.5, 1)).length()).isCloseTo(0.0, within(TOLERANCE));
        assertThat(hit.getNormal().subtract(new Vector3Dd(0, 0, 1)).length()).isCloseTo(0.0, within(TOLERANCE));
        for ( RayHit other : new RayHit[] { detail, extra } ) {
            assertThat(other.getPoint().subtract(hit.getPoint()).length()).isCloseTo(0.0, within(TOLERANCE));
            assertThat(other.getNormal().subtract(hit.getNormal()).length()).isCloseTo(0.0, within(TOLERANCE));
        }
    }

    @Test
    void given_aBoundaryWhichIsNotOfTheMesh_when_askingItsDetail_then_itIsRejected()
    {
        // 1. Arrange
        PolygonMesh cube = new PolygonMesh(points(CUBE_POINTS, 8), polygons(CUBE_FACES, 30));
        PolygonMesh other = new PolygonMesh(points(CUBE_POINTS, 8), polygons(CUBE_FACES, 30));
        Ray ray = downAt(0.25, 0.5);
        RayHit hit = new RayHit();
        RayBoundary boundary = new RayBoundary();
        assertThat(cube.queryFirstHit(ray, new RayCrossingQuery(0, 100), hit, boundary))
            .isEqualTo(RayFirstHitStatus.Hit);

        // Action
        RayFirstHitStatus ofOtherMesh = other.querySurfaceDetail(ray, boundary, hit);
        boundary.setSurfaceIndex(6);
        RayFirstHitStatus ofWrongFace = cube.querySurfaceDetail(ray, boundary, hit);
        // The ray does not cross the bottom at that distance
        boundary.setSurfaceIndex(0);
        RayFirstHitStatus ofOtherFace = cube.querySurfaceDetail(ray, boundary, hit);

        // Assert
        assertThat(ofOtherMesh).isEqualTo(RayFirstHitStatus.InvalidInput);
        assertThat(ofWrongFace).isEqualTo(RayFirstHitStatus.InvalidInput);
        assertThat(ofOtherFace).isEqualTo(RayFirstHitStatus.Miss);
    }

    @Test
    void given_aQueryWithChords_when_asked_then_itIsNotSupported()
    {
        // 1. Arrange
        PolygonMesh cube = new PolygonMesh(points(CUBE_POINTS, 8), polygons(CUBE_FACES, 30));
        RayCrossingQuery query = new RayCrossingQuery(0, 100);
        RayCrossingTestCollector crossings = new RayCrossingTestCollector();
        query.setMinimumChordSquared(0.5);

        // Action
        RayFirstHitStatus first = cube.queryFirstHit(downAt(0.5, 0.5), query, null, null);
        RayCrossingSupport all = cube.emitRayCrossings(downAt(0.5, 0.5), query, crossings);

        // Assert
        assertThat(first).isEqualTo(RayFirstHitStatus.Unsupported);
        assertThat(all).isEqualTo(RayCrossingSupport.Unsupported);
        assertThat(crossings.roots).isEmpty();
    }

    @Test
    void given_aMesh_when_copied_then_theCopyIsTheSameMesh()
    {
        // 1. Arrange
        ArrayList<Vector3Dd> normals = new ArrayList<Vector3Dd>();
        ArrayList<ColorRgb> colors = new ArrayList<ColorRgb>();
        ArrayList<Vector2Dd> uvs = new ArrayList<Vector2Dd>();
        for ( int i = 0; i < 8; i++ ) {
            normals.add(new Vector3Dd(0, 0, 1));
            colors.add(new ColorRgb(i/8.0, 0, 0));
            uvs.add(new Vector2Dd(i, -i));
        }
        PolygonMesh cube =
            new PolygonMesh(points(CUBE_POINTS, 8), polygons(CUBE_FACES, 30), normals, colors, uvs, true, true, 0.5);

        // Action
        PolygonMesh copy = (PolygonMesh)cube.copyGeometry();

        // Assert
        assertThat(copy).isNotSameAs(cube);
        assertThat(copy.isValid()).isTrue();
        assertThat(copy.getVertexCount()).isEqualTo(8);
        assertThat(copy.getFaceCount()).isEqualTo(6);
        assertThat(copy.hasNormals()).isTrue();
        assertThat(copy.hasColors()).isTrue();
        assertThat(copy.hasUvs()).isTrue();
        assertThat(copy.getNormal(3).subtract(new Vector3Dd(0, 0, 1)).length()).isCloseTo(0.0, within(TOLERANCE));
        assertThat(copy.getColor(3).r()).isEqualTo(0.375);
        assertThat(copy.getUv(3).x()).isEqualTo(3);
        assertThat(copy.getUv(3).y()).isEqualTo(-3);
        assertThat(copy.getCreaseAngle()).isEqualTo(0.5);
        assertThat(copy.getMinMax()).containsExactly(0, 0, 0, 1, 1, 1);
    }

    @Test
    void given_aMeshWithoutFaces_when_askingItsBounds_then_theyAreEmpty()
    {
        // 1. Arrange
        PolygonMesh empty = new PolygonMesh(points(CUBE_POINTS, 8), new ArrayList<ArrayList<Integer> >());
        GeometryBounds bounds = new GeometryBounds();

        // Action
        empty.getBounds(bounds);

        // Assert
        assertThat(bounds.getKind()).isEqualTo(GeometryBounds.Kind.Empty);
    }

    @Test
    void given_aRoundedDistance_when_theExtraInformationIsAsked_then_itIsThatOfTheNearestFace()
    {
        // 1. Arrange
        PolygonMesh cube = new PolygonMesh(points(CUBE_POINTS, 8), polygons(CUBE_FACES, 30));
        Ray ray = downAt(0.3, 0.6);

        for ( double rounding : new double[] {-1e-9, 0, 1e-9} ) {
            RayHit top = new RayHit();
            RayHit bottom = new RayHit();

            // Action
            cube.doExtraInformation(ray, 4 + rounding, top);
            cube.doExtraInformation(ray, 5 + rounding, bottom);
            int face = cube.getFaceNear(ray, 4.5, new double[] {0});

            // Assert
            assertThat(top.getNormal().subtract(new Vector3Dd(0, 0, 1)).length()).isLessThan(TOLERANCE);
            assertThat(bottom.getNormal().subtract(new Vector3Dd(0, 0, -1)).length()).isLessThan(TOLERANCE);
            assertThat(face).isEqualTo(-1);
        }
    }
}
