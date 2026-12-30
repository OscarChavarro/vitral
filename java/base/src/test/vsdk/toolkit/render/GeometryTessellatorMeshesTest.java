package vsdk.toolkit.render;

import java.util.ArrayList;
import java.util.Arrays;
import java.util.HashMap;
import java.util.List;
import java.util.Map;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.Geometry;
import vsdk.toolkit.environment.geometry.element.Triangle;
import vsdk.toolkit.environment.geometry.element.Vertex;
import vsdk.toolkit.environment.geometry.surface.BezierPatchSubdivision;
import vsdk.toolkit.environment.geometry.surface.FunctionalExplicitSurface;
import vsdk.toolkit.environment.geometry.surface.InfinitePlane;
import vsdk.toolkit.environment.geometry.surface.ParametricBiCubicPatch;
import vsdk.toolkit.environment.geometry.surface.QuadMesh;
import vsdk.toolkit.environment.geometry.surface.SubdividedBezierPatch;
import vsdk.toolkit.environment.geometry.surface.TriangleMesh;
import vsdk.toolkit.environment.geometry.surface.TriangleStripMesh;
import vsdk.toolkit.environment.geometry.volume.Arrow;
import vsdk.toolkit.environment.geometry.volume.BlobComponent;
import vsdk.toolkit.environment.geometry.volume.BlobSolid;
import vsdk.toolkit.environment.geometry.volume.Box;
import vsdk.toolkit.environment.geometry.volume.Cone;
import vsdk.toolkit.environment.geometry.volume.HeightFieldSolid;
import vsdk.toolkit.environment.geometry.volume.PolynomialSurface;
import vsdk.toolkit.environment.geometry.volume.Prism;
import vsdk.toolkit.environment.geometry.volume.QuadricSurface;
import vsdk.toolkit.environment.geometry.volume.Torus;
import vsdk.toolkit.environment.geometry.volume.Tube;
import vsdk.toolkit.environment.geometry.volume.VoxelVolume;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.offset;

/**
Geometric properties of the triangles of each kind of geometry (closed
boundary, enclosed volume, area, orientation of the normals and distance of the
vertices to the analytic surface).
*/
class GeometryTessellatorMeshesTest
{
    private static final double PI = Math.PI;

    /** The triangles of the front side of the arrays of a geometry. */
    private static final class FrontSide
    {
        private final TriangleArrayBuilder.TriangleArrays arrays;

        FrontSide(Geometry geometry, boolean withTangentFrames)
        {
            arrays = GeometryTessellator.tessellate(geometry, withTangentFrames);
        }

        boolean isNull() { return arrays == null; }
        TriangleArrayBuilder.TriangleArrays get() { return arrays; }
        int size() { return arrays.getFrontVertexCount(); }

        static Vector3Dd at(float[] a, int i)
        {
            return new Vector3Dd(a[3 * i], a[3 * i + 1], a[3 * i + 2]);
        }

        Vector3Dd position(int i) { return at(arrays.getPositions(), i); }
        Vector3Dd normal(int i) { return at(arrays.getNormals(), i); }

        double area()
        {
            double sum = 0;
            for ( int i = 0; i < size(); i += 3 ) {
                sum += position(i + 1).subtract(position(i))
                    .crossProduct(position(i + 2).subtract(position(i))).length() / 2;
            }
            return sum;
        }

        /** The signed volume: positive when the triangles look outside. */
        double volume()
        {
            double sum = 0;
            for ( int i = 0; i < size(); i += 3 ) {
                sum += position(i).dotProduct(position(i + 1).crossProduct(position(i + 2))) / 6;
            }
            return sum;
        }

        String keyAt(int i)
        {
            Vector3Dd p = position(i);
            return Math.round(p.x() * 1e4) + "," + Math.round(p.y() * 1e4) + "," + Math.round(p.z() * 1e4);
        }

        /** Each edge is used as many times in a direction as in the other. */
        boolean isClosed()
        {
            Map<String, Integer> edges = new HashMap<>();
            for ( int i = 0; i < size(); i++ ) {
                String a = keyAt(i);
                String b = keyAt(i % 3 == 2 ? i - 2 : i + 1);
                if ( !a.equals(b) ) {
                    edges.merge(a + ">" + b, 1, Integer::sum);
                    edges.merge(b + ">" + a, -1, Integer::sum);
                }
            }
            return edges.values().stream().allMatch(uses -> uses == 0);
        }

        /** The normals are unit vectors at the side the triangles look to. */
        boolean hasNormalsOfItsFrontSide()
        {
            for ( int i = 0; i < size(); i += 3 ) {
                Vector3Dd face = position(i + 1).subtract(position(i))
                    .crossProduct(position(i + 2).subtract(position(i)));
                for ( int k = 0; k < 3; k++ ) {
                    Vector3Dd n = normal(i + k);
                    if ( Math.abs(n.length() - 1) > 1e-5 || n.dotProduct(face) < -1e-7 ) {
                        return false;
                    }
                }
            }
            return true;
        }
    }

    /** Area of the polygon of `SLICES` sides that approximates a unit disk. */
    private static double unitDiskArea()
    {
        int n = GeometryTessellator.SLICES;
        return n / 2.0 * Math.sin(2 * PI / n);
    }

    private static void expectClosedSolid(Geometry geometry, double volume, double tolerance)
    {
        FrontSide side = new FrontSide(geometry, false);
        assertThat(side.isNull()).isFalse();
        assertThat(side.isClosed()).isTrue();
        assertThat(side.hasNormalsOfItsFrontSide()).isTrue();
        assertThat(side.volume()).isCloseTo(volume, offset(tolerance));
    }

    /** The keys of two objects with the same shape and of a class keyed by identity. */
    private static void expectIdentityKeys(Geometry a, Geometry b, String prefix)
    {
        String key = GeometryTessellator.meshKey(a);
        assertThat(key).startsWith(prefix);
        assertThat(GeometryTessellator.meshKey(a)).isEqualTo(key);
        assertThat(GeometryTessellator.meshKey(b)).isNotEqualTo(key);
    }

    private static String keyOf(Geometry geometry)
    {
        return GeometryTessellator.meshKey(geometry);
    }

    /** The control points (i/3, j/3 * (i/3)^collapse, 0). */
    private static Vector3Dd[][] controlPoints(boolean collapsed)
    {
        Vector3Dd[][] net = new Vector3Dd[4][4];
        for ( int i = 0; i < 4; i++ ) {
            for ( int j = 0; j < 4; j++ ) {
                net[i][j] = new Vector3Dd(i / 3.0, j / 3.0 * (collapsed ? i / 3.0 : 1.0), 0);
            }
        }
        return net;
    }

    private static Vertex[] squareVertices(Vector3Dd normal)
    {
        return new Vertex[] {
            new Vertex(new Vector3Dd(0, 0, 0), normal, 0.0, 0.0),
            new Vertex(new Vector3Dd(1, 0, 0), normal, 1.0, 0.0),
            new Vertex(new Vector3Dd(1, 1, 0), normal, 1.0, 0.5),
            new Vertex(new Vector3Dd(0, 1, 0), normal, 0.0, 0.5)
        };
    }

    private static Triangle[] squareTriangles()
    {
        return new Triangle[] {new Triangle(0, 1, 2), new Triangle(0, 2, 3)};
    }

    @Test
    void given_volumes_when_tessellated_then_theyAreClosedWithTheVolumeOfTheirPolygons()
    {
        // 1. Arrange
        double disk = unitDiskArea();
        Cone frustum = new Cone(1, 0.5, 2);
        Cone cone = new Cone(1, 0, 3);
        Arrow arrow = new Arrow(1.0, 0.6, 0.1, 0.2);
        Box box = new Box(2, 4, 6);
        Tube cylinder = new Tube(0, 1, 2);
        Tube tube = new Tube(0.5, 1, 2);
        Prism prism = new Prism(4, 1, 2);
        Torus torus = new Torus(2, 0.5);

        // Action / Assert
        expectClosedSolid(frustum, disk * 2 * (1 + 0.5 + 0.25) / 3, 1e-5);
        expectClosedSolid(cone, disk, 1e-5);
        expectClosedSolid(arrow, disk * (0.01 + 0.04 * 0.6 / 3), 1e-6);
        expectClosedSolid(box, 48, 1e-6);
        expectClosedSolid(cylinder, disk * 2, 1e-5);
        expectClosedSolid(tube, disk * 2 * (1 - 0.25), 1e-5);
        // A square of circumradius 1 has an area of 2
        expectClosedSolid(prism, 4, 1e-5);
        // The mesh is inscribed: a bit less than 2 PI^2 R r^2
        expectClosedSolid(torus, 2 * PI * PI * 2 * 0.25 * 0.985, 0.1);
    }

    @Test
    void given_geometriesKeyedByTheirData_when_keysComputed_then_areWrittenAsInJava()
    {
        // 1. Arrange
        Box box = new Box(2, 4, 6);
        Torus torus = new Torus(2, 0.5);
        Tube tube = new Tube(0.5, 1, 2);
        InfinitePlane plane = new InfinitePlane(0, 0, 2, -6);
        QuadricSurface sphere = new QuadricSurface(new Vector3Dd(1, 1, 1), new Vector3Dd(0, 0, 0), new Vector3Dd(0, 0, 0), -1);
        BlobSolid blob = new BlobSolid(0.5, false);
        blob.addComponent(new BlobComponent(new Vector3Dd(1, 2, 3), 1.5, 2));

        // Action / Assert
        assertThat(keyOf(box)).isEqualTo("box/-1.0/-2.0/-3.0/1.0/2.0/3.0");
        assertThat(keyOf(torus)).isEqualTo("torus/2.0/0.5");
        assertThat(keyOf(tube)).isEqualTo("tube/0.5/1.0/2.0");
        assertThat(keyOf(plane)).isEqualTo("infiniteplane/0.0/0.0/2.0/-6.0");
        assertThat(keyOf(sphere)).isEqualTo("quadric/1.0,1.0,1.0/0.0,0.0,0.0/0.0,0.0,0.0/-1.0/64");
        assertThat(keyOf(blob)).isEqualTo("blob/0.5/1.0,2.0,3.0/1.5/2.0/64");
    }

    @Test
    void given_polynomials_when_keysComputed_then_theyDependOnTheirCoefficients()
    {
        // 1. Arrange
        PolynomialSurface a = new PolynomialSurface(2, false);
        PolynomialSurface b = new PolynomialSurface(2, false);
        a.getCoefficients()[0] = 1.5;
        b.getCoefficients()[0] = 1.5;

        // Action
        String key = keyOf(a);

        // Assert
        assertThat(key.startsWith("polynomial/2/[1.5, 0.0, 0.0, ")).isTrue();
        assertThat(keyOf(b)).isEqualTo(key);
        b.getCoefficients()[1] = -1;
        assertThat(keyOf(b)).isNotEqualTo(key);
    }

    @Test
    void given_geometriesKeyedByIdentity_when_keysComputed_then_eachObjectHasItsKey()
    {
        // 1. Arrange
        TriangleMesh[] meshes = {new TriangleMesh(), new TriangleMesh()};
        QuadMesh[] quads = {new QuadMesh(), new QuadMesh()};
        TriangleStripMesh[] strips = {new TriangleStripMesh(), new TriangleStripMesh()};
        VoxelVolume[] voxels = {new VoxelVolume(), new VoxelVolume()};
        voxels[0].init(1, 1, 1);
        voxels[1].init(1, 1, 1);
        HeightFieldSolid field0 = new HeightFieldSolid(2, 2, new Vector3Dd(0, 0, 0), new Vector3Dd(1, 1, 1));
        HeightFieldSolid field1 = new HeightFieldSolid(2, 2, new Vector3Dd(0, 0, 0), new Vector3Dd(1, 1, 1));
        Vector3Dd[][] net = controlPoints(false);
        
        SubdividedBezierPatch bezier0 = new SubdividedBezierPatch(BezierPatchSubdivision.UniformGrid, 4, 4, 0.0, net);
        SubdividedBezierPatch bezier1 = new SubdividedBezierPatch(BezierPatchSubdivision.UniformGrid, 4, 4, 0.0, net);
        ParametricBiCubicPatch[] patches = {new ParametricBiCubicPatch(), new ParametricBiCubicPatch()};
        patches[0].buildBezierPatch(net);
        patches[1].buildBezierPatch(net);

        // Action / Assert
        expectIdentityKeys(meshes[0], meshes[1], "trianglemesh/");
        expectIdentityKeys(quads[0], quads[1], "quadmesh/");
        expectIdentityKeys(strips[0], strips[1], "trianglestripmesh/");
        expectIdentityKeys(voxels[0], voxels[1], "voxelvolume/");
        expectIdentityKeys(field0, field1, "tessellatedsolid/");
        expectIdentityKeys(bezier0, bezier1, "subdividedbezierpatch/");
        expectIdentityKeys(patches[0], patches[1], "parametricbicubicpatch/");

        // Action: changes of an object that change its mesh
        String voxelKey = keyOf(voxels[0]);
        String patchKey = keyOf(patches[0]);
        voxels[0].setThreshold(3);
        net[0][0] = new Vector3Dd(0, 0, 1);
        patches[0].buildBezierPatch(net);

        // Assert
        assertThat(keyOf(voxels[0])).isNotEqualTo(voxelKey);
        assertThat(keyOf(patches[0])).isNotEqualTo(patchKey);
    }

    @Test
    void given_functionalSurface_when_itsBoundsChange_then_itsKeyChanges()
    {
        // 1. Arrange
        FunctionalExplicitSurface surface = new FunctionalExplicitSurface("x*y");

        // Action
        String key = keyOf(surface);
        String again = keyOf(surface);
        surface.setBounds(0, 0, 0, 1, 1, 1);

        // Assert
        assertThat(key.startsWith("functionalexplicitsurface/")).isTrue();
        assertThat(again).isEqualTo(key);
        assertThat(keyOf(surface)).isNotEqualTo(key);
    }

    @Test
    void given_triangleMeshWithoutNormals_when_tessellated_then_theyAreUpAndTheUvsZero()
    {
        // 1. Arrange
        TriangleMesh mesh = new TriangleMesh();
        TriangleMesh empty = new TriangleMesh();
        mesh.setVertexes(squareVertices(new Vector3Dd(0, 0, 0)), false, false, false, false);
        mesh.setTriangles(squareTriangles());

        // Action
        FrontSide side = new FrontSide(mesh, true);

        // Assert
        assertThat(side.isNull()).isFalse();
        assertThat(side.size()).isEqualTo(6);
        assertThat(side.area()).isCloseTo(1.0, offset(1e-6));
        assertThat(side.hasNormalsOfItsFrontSide()).isTrue();
        for ( int i = 0; i < 6; i++ ) {
            assertThat(side.normal(i).z()).isEqualTo(1.0);
            assertThat(side.get().getUvs()[2 * i]).isEqualTo(0.0f);
            assertThat(side.get().getUvs()[2 * i + 1]).isEqualTo(0.0f);
            // The tangent is a unit vector of the surface
            Vector3Dd tangent = FrontSide.at(side.get().getTangents(), i);
            assertThat(tangent.length()).isCloseTo(1.0, offset(1e-5));
            assertThat(tangent.z()).isCloseTo(0.0, offset(1e-6));
        }
        assertThat(new FrontSide(empty, false).isNull()).isTrue();
    }

    @Test
    void given_doubleSidedTriangleMesh_when_tessellated_then_itsAttributesAreKeptAndItHasABackSide()
    {
        // 1. Arrange
        double c = Math.sqrt(0.5);
        TriangleMesh mesh = new TriangleMesh();
        mesh.setVertexes(squareVertices(new Vector3Dd(c, 0, c)), true, false, false, true);
        mesh.setTriangles(squareTriangles());
        mesh.setDoubleSided(true);

        // Action
        FrontSide side = new FrontSide(mesh, false);

        // Assert
        assertThat(side.isNull()).isFalse();
        assertThat(side.size()).isEqualTo(6);
        assertThat(side.get().getVertexCount()).isEqualTo(12);
        for ( int i = 0; i < 6; i++ ) {
            assertThat(side.normal(i).x()).isCloseTo(c, offset(1e-6));
            assertThat(side.normal(i).z()).isCloseTo(c, offset(1e-6));
            assertThat((double)side.get().getUvs()[2 * i]).isCloseTo(side.position(i).x(), offset(1e-6));
            assertThat((double)side.get().getUvs()[2 * i + 1]).isCloseTo(side.position(i).y() / 2, offset(1e-6));
        }
    }

    @Test
    void given_quadMeshWithInvalidQuad_when_tessellated_then_theOthersHaveTheirFaceNormals()
    {
        // 1. Arrange: a quad, one with an index that does not exist and a point
        List<Vertex> vertices = new ArrayList<>(Arrays.asList(squareVertices(new Vector3Dd(0, 0, 0))));
        vertices.add(new Vertex(new Vector3Dd(1, 1, 2), new Vector3Dd(0, 0, 0), 0.0, 0.0));
        vertices.add(new Vertex(new Vector3Dd(1, 0, 2), new Vector3Dd(0, 0, 0), 0.0, 0.0));
        QuadMesh mesh = new QuadMesh();
        QuadMesh empty = new QuadMesh();
        mesh.setVertexes(vertices.toArray(new Vertex[0]));
        mesh.initQuadArrays(4);
        mesh.setQuadAt(0, 0, 1, 2, 3);
        mesh.setQuadAt(1, 0, 1, 2, 9);
        mesh.setQuadAt(2, 1, 1, 1, 1);
        mesh.setQuadAt(3, 1, 2, 4, 5);

        // Action
        FrontSide side = new FrontSide(mesh, false);

        // Assert
        assertThat(side.isNull()).isFalse();
        assertThat(side.size()).isEqualTo(3 * 6);
        assertThat(side.get().getVertexCount()).isEqualTo(2 * 3 * 6);
        assertThat(side.area()).isCloseTo(1.0 + 2.0, offset(1e-6));
        assertThat(side.hasNormalsOfItsFrontSide()).isTrue();
        for ( int i = 0; i < 6; i++ ) {
            assertThat(side.normal(i).z()).isEqualTo(1.0);
            assertThat(side.normal(6 + i).z()).isEqualTo(1.0);
            assertThat(side.normal(12 + i).x()).isEqualTo(1.0);
        }
        assertThat(new FrontSide(empty, false).isNull()).isTrue();
    }

    @Test
    void given_strips_when_tessellated_then_allTheirTrianglesLookToTheSameSide()
    {
        // 1. Arrange: a band of 2 x 1, and a strip with its three vertices in line
        List<Vertex> vertices = new ArrayList<>();
        for ( int i = 0; i < 3; i++ ) {
            vertices.add(new Vertex(new Vector3Dd(0, i, 0), new Vector3Dd(0, 0, 0)));
            vertices.add(new Vertex(new Vector3Dd(-1, i, 0), new Vector3Dd(0, 0, 0)));
        }
        int[][] strips = {{0, 1, 2, 3, 4, 5}, {0, 2, 4}};
        int[][] degenerate = {{0, 1, 1, 3}};
        TriangleStripMesh mesh = new TriangleStripMesh();
        TriangleStripMesh nothing = new TriangleStripMesh();
        mesh.setVertexes(vertices.toArray(new Vertex[0]));
        mesh.setStrips(strips);
        nothing.setVertexes(vertices.toArray(new Vertex[0]));
        nothing.setStrips(degenerate);

        // Action
        FrontSide side = new FrontSide(mesh, false);

        // Assert
        assertThat(side.isNull()).isFalse();
        assertThat(side.size()).isEqualTo(4 * 3);
        assertThat(side.get().getVertexCount()).isEqualTo(2 * 4 * 3);
        assertThat(side.area()).isCloseTo(2.0, offset(1e-6));
        assertThat(side.hasNormalsOfItsFrontSide()).isTrue();
        for ( int i = 1; i < side.size(); i++ ) {
            assertThat(side.normal(0).dotProduct(side.normal(i))).isCloseTo(1.0, offset(1e-6));
        }
        assertThat(new FrontSide(nothing, false).isNull()).isTrue();
    }

    @Test
    void given_functionalSurface_when_tessellated_then_itsVerticesAreOnTheFunction()
    {
        // 1. Arrange: a hyperbolic paraboloid, and one clamped to a slab
        FunctionalExplicitSurface surface = new FunctionalExplicitSurface("x*y");
        surface.setBounds(-1, 0, -2, 3, 2, 8);
        FunctionalExplicitSurface clamped = new FunctionalExplicitSurface("x*y");
        clamped.setBounds(1, 1, 0, 2, 2, 0.5);

        // Action
        FrontSide side = new FrontSide(surface, false);
        FrontSide flat = new FrontSide(clamped, false);

        // Assert: 10 x 10 cells
        assertThat(side.isNull()).isFalse();
        assertThat(side.size()).isEqualTo(10 * 10 * 6);
        assertThat(side.get().getVertexCount()).isEqualTo(2 * 10 * 10 * 6);
        assertThat(side.hasNormalsOfItsFrontSide()).isTrue();
        for ( int i = 0; i < side.size(); i++ ) {
            Vector3Dd p = side.position(i);
            assertThat(p.z()).isCloseTo(p.x() * p.y(), offset(1e-5));
            assertThat((double)side.get().getUvs()[2 * i]).isCloseTo((p.x() + 1) / 4, offset(1e-5));
            assertThat((double)side.get().getUvs()[2 * i + 1]).isCloseTo(p.y() / 2, offset(1e-5));
        }
        assertThat(flat.isNull()).isFalse();
        assertThat(flat.area()).isCloseTo(1.0, offset(1e-5));
        assertThat(flat.position(7).z()).isCloseTo(0.5, offset(1e-6));
    }

    @Test
    void given_flatBicubicPatches_when_tessellated_then_theyHaveTheirAreaAndNormal()
    {
        // 1. Arrange: a square, and a triangle with a side of the net collapsed
        Vector3Dd[][] net = controlPoints(false);
        ParametricBiCubicPatch square = new ParametricBiCubicPatch();
        
        square.buildBezierPatch(net);
        square.setApproximationSteps(4);
        ParametricBiCubicPatch triangle = new ParametricBiCubicPatch();
        net = controlPoints(true);
        triangle.buildBezierPatch(net);
        triangle.setApproximationSteps(4);
        ParametricBiCubicPatch point = new ParametricBiCubicPatch();
        for ( int i = 0; i < 4; i++ ) {
            for ( int j = 0; j < 4; j++ ) {
                net[i][j] = new Vector3Dd(1, 1, 1);
            }
        }
        point.buildBezierPatch(net);

        // Action
        FrontSide squareSide = new FrontSide(square, false);
        FrontSide triangleSide = new FrontSide(triangle, false);
        FrontSide pointSide = new FrontSide(point, false);

        // Assert
        assertThat(squareSide.size()).isEqualTo(4 * 4 * 6);
        assertThat(squareSide.get().getVertexCount()).isEqualTo(2 * 4 * 4 * 6);
        assertThat(squareSide.area()).isCloseTo(1.0, offset(1e-5));
        assertThat(triangleSide.area()).isCloseTo(0.5, offset(1e-5));
        assertThat(squareSide.hasNormalsOfItsFrontSide()).isTrue();
        assertThat(triangleSide.hasNormalsOfItsFrontSide()).isTrue();
        for ( int i = 0; i < triangleSide.size(); i++ ) {
            assertThat(Math.abs(squareSide.normal(i).z())).isCloseTo(1.0, offset(1e-5));
            assertThat(Math.abs(triangleSide.normal(i).z())).isCloseTo(1.0, offset(1e-5));
        }
        assertThat(pointSide.size()).isZero();
    }

    @Test
    void given_subdividedBezierPatch_when_tessellated_then_isAGridOfItsSteps()
    {
        // 1. Arrange
        Vector3Dd[][] net = controlPoints(false);
        
        SubdividedBezierPatch patch = new SubdividedBezierPatch(BezierPatchSubdivision.UniformGrid, 4, 4, 0.0, net);
        int steps = GeometryTessellator.BEZIER_TESSELLATION_STEPS;

        // Action
        FrontSide side = new FrontSide(patch, false);

        // Assert
        assertThat(side.isNull()).isFalse();
        assertThat(side.size()).isEqualTo(steps * steps * 6);
        assertThat(side.get().getVertexCount()).isEqualTo(2 * steps * steps * 6);
        assertThat(side.area()).isCloseTo(1.0, offset(1e-5));
        assertThat(side.hasNormalsOfItsFrontSide()).isTrue();
    }

    @Test
    void given_voxels_when_tessellated_then_onlyTheirBoundaryHasFaces()
    {
        // 1. Arrange: voxels of 1 x 0.5 x 0.25; the last one is below the threshold
        VoxelVolume volume = new VoxelVolume();
        volume.init(2, 4, 8);
        volume.putVoxel(0, 0, 0, (byte)100);
        volume.putVoxel(0, 1, 0, (byte)101);
        volume.putVoxel(1, 3, 7, (byte)100);
        volume.putVoxel(1, 0, 0, (byte)99);
        volume.setThreshold(100);
        VoxelVolume empty = new VoxelVolume();
        empty.init(2, 2, 2);

        // Action
        FrontSide side = new FrontSide(volume, false);

        // Assert: a pair of voxels has 10 faces, and one alone 6
        assertThat(side.isNull()).isFalse();
        assertThat(side.size()).isEqualTo((10 + 6) * 6);
        assertThat(side.isClosed()).isTrue();
        assertThat(side.hasNormalsOfItsFrontSide()).isTrue();
        assertThat(side.volume()).isCloseTo(3 * 0.125, offset(1e-6));
        double lowest = 1;
        double highest = -1;
        for ( int i = 0; i < side.size(); i++ ) {
            lowest = Math.min(lowest, side.position(i).z());
            highest = Math.max(highest, side.position(i).z());
        }
        assertThat(lowest).isEqualTo(-1.0);
        assertThat(highest).isEqualTo(1.0);
        assertThat(new FrontSide(empty, false).isNull()).isTrue();
    }

    @Test
    void given_implicitSpheres_when_tessellated_then_theirVerticesAreAtTheRadius()
    {
        // 1. Arrange: x^2 + y^2 + z^2 = 1, 4 and a blob of density (1 - r^2)^2 over 0.25
        QuadricSurface quadric = new QuadricSurface(new Vector3Dd(1, 1, 1), new Vector3Dd(0, 0, 0), new Vector3Dd(0, 0, 0), -1);
        PolynomialSurface polynomial = new PolynomialSurface(2, false);
        polynomial.getCoefficients()[PolynomialSurface.getTermIndex(2, 2, 0, 0)] = 1;
        polynomial.getCoefficients()[PolynomialSurface.getTermIndex(2, 0, 2, 0)] = 1;
        polynomial.getCoefficients()[PolynomialSurface.getTermIndex(2, 0, 0, 2)] = 1;
        polynomial.getCoefficients()[PolynomialSurface.getTermIndex(2, 0, 0, 0)] = -4;
        BlobSolid blob = new BlobSolid(0.25, false);
        blob.addComponent(new BlobComponent(new Vector3Dd(0, 0, 0), 1, 1));
        Geometry[] solids = {quadric, polynomial, blob};
        double[] radii = {1, 2, Math.sqrt(0.5)};

        for ( int s = 0; s < 3; s++ ) {
            // Action
            FrontSide side = new FrontSide(solids[s], false);

            // Assert
            assertThat(side.isNull()).as("" + s).isFalse();
            assertThat(side.isClosed()).as("" + s).isTrue();
            assertThat(side.hasNormalsOfItsFrontSide()).as("" + s).isTrue();
            double r = radii[s];
            for ( int i = 0; i < side.size(); i++ ) {
                assertThat(side.position(i).length()).as("" + s).isCloseTo(r, offset(1e-3 * r));
                // The normal points outside
                assertThat(side.position(i).dotProduct(side.normal(i))).as("" + s).isGreaterThan(0.9 * r);
            }
            double volume = 4 * PI / 3 * r * r * r;
            assertThat(side.volume()).as("" + s).isCloseTo(volume, offset(0.01 * volume));
        }
    }

    @Test
    void given_emptyQuadric_when_tessellated_then_isNull()
    {
        // 1. Arrange: x^2 + y^2 + z^2 = -1
        QuadricSurface quadric = new QuadricSurface(new Vector3Dd(1, 1, 1), new Vector3Dd(0, 0, 0), new Vector3Dd(0, 0, 0), 1);

        // Action / Assert
        assertThat(new FrontSide(quadric, false).isNull()).isTrue();
    }

    @Test
    void given_flatHeightField_when_tessellated_then_isTheBoxUnderIt()
    {
        // 1. Arrange
        HeightFieldSolid field = new HeightFieldSolid(4, 4, new Vector3Dd(0, 0, 0), new Vector3Dd(2, 1, 2));
        for ( int x = 0; x < 4; x++ ) {
            for ( int z = 0; z < 4; z++ ) {
                field.setHeight(x, z, 0.5);
            }
        }

        // Action
        FrontSide side = new FrontSide(field, false);

        // Assert
        assertThat(side.isNull()).isFalse();
        assertThat(side.isClosed()).isTrue();
        assertThat(side.volume()).isCloseTo(2 * 0.5 * 2, offset(0.05));
    }
}
