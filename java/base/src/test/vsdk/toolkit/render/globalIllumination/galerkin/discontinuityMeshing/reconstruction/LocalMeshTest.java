package vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.reconstruction;

import java.util.ArrayList;

import org.junit.jupiter.api.Test;
import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.mathCore.linealAlgebra.Vector2Dd;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.delaunay.DelaunayTriangulator;
import vsdk.toolkit.mathCore.numericalAnalysis.cubatureRules.CubatureDegree;
import vsdk.toolkit.mathCore.numericalAnalysis.cubatureRules.CubatureFamily;
import vsdk.toolkit.mathCore.numericalAnalysis.cubatureRules.TriangleCubatureRule;
import vsdk.toolkit.render.globalIllumination.galerkin.GalerkinTestScene;
import vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.discontinuities.DiscontinuityLocator;
import vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.discontinuities.DiscontinuitySegment;
import vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.discontinuities.OccluderIndex;
import vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.geometry.PatchFrame;
import vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.geometry.SourcePolygon;
import vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.geometry.SourcePolygonBuilder;
import vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.hierarchy.PatchMesh;
import vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.hierarchy.TriangleElement;
import vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.hierarchy.TriangleSplitter;
import vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.linking.InitialLinker;
import vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.solver.WorkerScratch;
import vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.transport.PointFormFactor;
import vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.transport.VisibilityClassifier;

import static vsdk.toolkit.GTestAssertions.expectDoubleEq;
import static vsdk.toolkit.GTestAssertions.expectEq;
import static vsdk.toolkit.GTestAssertions.expectGt;
import static vsdk.toolkit.GTestAssertions.expectLt;
import static vsdk.toolkit.GTestAssertions.expectNear;

/**
The local pass of a patch: a continuous radiance between the elements, but for
the contact lines, and the three ways to shade its nodes.
*/
class LocalMeshTest {
    private static final double EPSILON = 1.0e-6;

    private static ColorRgb gray(double value) {
        return new ColorRgb(value, value, value);
    }

    private static void setLeafRadiance(TriangleElement element, double left, double right) {
        if ( element.isLeaf() ) {
            final Vector2Dd centre = element.getPlaneCentroid();
            element.setRadiance(gray(element.getMesh().getFrame().toSpace(centre).x() < 0.5 ? left : right));
            return;
        }
        for ( int i = 0; i < element.getNumberOfChildren(); i++ ) {
            setLeafRadiance(element.getChild(i), left, right);
        }
    }

    /** Cuts the unit floor of the scene at x = 0.5 with a segment of the type and gives each side its radiance */
    private static void cutInHalves(GalerkinTestScene scene, DiscontinuitySegment.Type type) {
        scene.addFloor(0, 0, 0, 1, 0.5, 0);
        scene.buildMeshes();
        PatchMesh mesh = scene.getMeshes().get(0);
        ArrayList<DiscontinuitySegment> segments = new ArrayList<>();
        segments.add(new DiscontinuitySegment(
            mesh.getFrame().toPlane(new Vector3Dd(0.5, 0, 0)), mesh.getFrame().toPlane(new Vector3Dd(0.5, 1, 0)), type, 1, 0, 0));
        mesh.getDiscontinuities().setSegments(segments);
        mesh.assignSegmentsToRoots();
        int[] nextId = {2};
        for ( int i = 0; i < mesh.getNumberOfRoots(); i++ ) {
            TriangleSplitter.split(mesh.getRoot(i), nextId, 0.0, mesh.getLengthTolerance());
            setLeafRadiance(mesh.getRoot(i), 1.0, 3.0);
        }
    }

    /** The finished local mesh of a patch, shaded with the method in two ranges of nodes */
    private static LocalMesh shaded(GalerkinTestScene scene, int index, LinkShader.Method method, boolean recompute) {
        final DelaunayTriangulator triangulator = new DelaunayTriangulator();
        LocalMesh mesh = new LocalMesh(scene.getMeshes().get(index), triangulator);
        WorkerScratch scratch = new WorkerScratch(scene.getVisibility());
        final int n = mesh.getNumberOfNodes();
        mesh.shadeNodes(0, n / 2, method, recompute, scene.getVisibility(), scratch, EPSILON);
        mesh.shadeNodes(n / 2, n, method, recompute, scene.getVisibility(), scratch, EPSILON);
        mesh.finish();
        return mesh;
    }

    private static double radianceAt(final LocalMesh mesh, final PatchMesh patch, double x, double y) {
        return mesh.radianceAt(patch.getFrame().toPlane(new Vector3Dd(x, y, 0))).getR();
    }

    /** A receiver of 5 x 5, a light of radiance 1 at z = 2 and an occluder between, linked with their regions */
    private static void shadowScene(GalerkinTestScene scene) {
        scene.addFloor(-2, -2, 0, 5, 0.5, 0);
        scene.addCeiling(0, 0, 2, 1, 0, Math.PI);
        scene.addFloor(0, 0, 1, 1, 0.5, 0);
        scene.buildMeshes();
        scene.getMeshes().get(1).setSourceLevel(1);
        ArrayList<SourcePolygon> sources = new ArrayList<>();
        SourcePolygonBuilder.build(scene.getMeshes(), 1, sources);
        final OccluderIndex index = new OccluderIndex(scene.getMeshes());
        WorkerScratch scratch = new WorkerScratch(scene.getVisibility());
        PatchMesh receiver = scene.getMeshes().get(0);
        DiscontinuityLocator.locate(receiver, scene.getMeshes(), sources, index, true, scratch.getClipper());
        receiver.assignSegmentsToRoots();
        final TriangleCubatureRule rule = new TriangleCubatureRule(CubatureDegree.DEGREE_5, CubatureFamily.NON_PRODUCT);
        final VisibilityClassifier classifier = new VisibilityClassifier(true);
        InitialLinker.linkReceiver(
            receiver, scene.getMeshes(), rule, rule, classifier, scene.getVisibility(), scratch, EPSILON);
    }

    /** The unoccluded radiance that the light of shadowScene leaves on the floor at a point */
    private static double unoccludedRadiance(double x, double y) {
        final Vector3Dd p = new Vector3Dd(x, y, 0);
        final Vector3Dd[] first = {new Vector3Dd(0, 0, 2), new Vector3Dd(0, 1, 2), new Vector3Dd(1, 1, 2)};
        final Vector3Dd[] second = {new Vector3Dd(0, 0, 2), new Vector3Dd(1, 1, 2), new Vector3Dd(1, 0, 2)};
        return 0.5 * (PointFormFactor.toTriangle(p, new Vector3Dd(0, 0, 1), first, new Vector3Dd(0, 0, -1))
            + PointFormFactor.toTriangle(p, new Vector3Dd(0, 0, 1), second, new Vector3Dd(0, 0, -1)));
    }

    private static double shadeAt(GalerkinTestScene scene, LinkShader.Method method, boolean recompute, double x, double y) {
        PatchMesh mesh = scene.getMeshes().get(0);
        WorkerScratch scratch = new WorkerScratch(scene.getVisibility());
        final Vector2Dd point = mesh.getFrame().toPlane(new Vector3Dd(x, y, 0));
        return LinkShader.radianceAt(
            method, mesh, mesh.leafAt(point), point, recompute, scene.getVisibility(), scratch, EPSILON).getR();
    }

    @Test
    void aConstantRadianceStaysConstant() {
        // Arrange: two triangles: 4 vertices and 5 edges
        GalerkinTestScene scene = new GalerkinTestScene();
        scene.addFloor(0, 0, 0, 1, 0.5, 0);
        scene.buildMeshes();
        PatchMesh patch = scene.getMeshes().get(0);
        patch.getRoot(0).setRadiance(gray(2));
        patch.getRoot(1).setRadiance(gray(2));
        final DelaunayTriangulator triangulator = new DelaunayTriangulator();
        LocalMesh unfinished = new LocalMesh(patch, triangulator);

        // Act
        final LocalMesh mesh = shaded(scene, 0, LinkShader.Method.METHOD_A, false);

        // Assert
        expectEq(9, unfinished.getNumberOfNodes());
        expectNear(2.0, radianceAt(unfinished, patch, 0.3, 0.6), 1.0e-12);
        expectEq(2, mesh.getNumberOfTriangles());
        for ( int i = 0; i <= 10; i++ ) {
            for ( int j = 0; j <= 10; j++ ) {
                expectNear(2.0, radianceAt(mesh, patch, 0.1 * i, 0.1 * j), 1.0e-12);
            }
        }
    }

    @Test
    void aContactLineKeepsTheTwoSidesApart() {
        // Arrange
        GalerkinTestScene scene = new GalerkinTestScene();
        cutInHalves(scene, DiscontinuitySegment.Type.D0);
        final PatchMesh patch = scene.getMeshes().get(0);

        // Act
        final LocalMesh mesh = shaded(scene, 0, LinkShader.Method.METHOD_A, false);

        // Assert
        for ( int j = 1; j < 10; j++ ) {
            expectNear(1.0, radianceAt(mesh, patch, 0.4999, 0.1 * j + 0.013), 1.0e-9);
            expectNear(3.0, radianceAt(mesh, patch, 0.5001, 0.1 * j + 0.013), 1.0e-9);
            expectNear(1.0, radianceAt(mesh, patch, 0.05, 0.1 * j), 1.0e-9);
            expectNear(3.0, radianceAt(mesh, patch, 0.95, 0.1 * j), 1.0e-9);
        }
    }

    @Test
    void anEventLineIsContinuous() {
        // Arrange
        GalerkinTestScene scene = new GalerkinTestScene();
        cutInHalves(scene, DiscontinuitySegment.Type.VE);
        final PatchMesh patch = scene.getMeshes().get(0);

        // Act
        final LocalMesh mesh = shaded(scene, 0, LinkShader.Method.METHOD_A, false);

        // Assert: the mean of both sides on the line, and the same value beside it
        for ( int j = 1; j < 10; j++ ) {
            final double y = 0.1 * j + 0.013;
            expectNear(radianceAt(mesh, patch, 0.5 - 1.0e-7, y), radianceAt(mesh, patch, 0.5 + 1.0e-7, y), 1.0e-5);
        }
        final PatchFrame frame = patch.getFrame();
        WorkerScratch scratch = new WorkerScratch(scene.getVisibility());
        final Vector2Dd outside = frame.toPlane(new Vector3Dd(7, 7, 0));
        expectNear(patch.getRoot(1).getRadiance().getR(), LinkShader.radianceAt(
            LinkShader.Method.METHOD_A, patch, patch.getRoot(1), outside, false, scene.getVisibility(), scratch,
            EPSILON).getR(), 1.0e-12);
    }

    @Test
    void shadingByLinksIsAnalyticWithoutOccluders() {
        // Arrange: the corners of the shadow scene see the whole light
        GalerkinTestScene scene = new GalerkinTestScene();
        shadowScene(scene);

        // Act / Assert
        expectNear(unoccludedRadiance(2.5, 2.7), shadeAt(scene, LinkShader.Method.METHOD_D, true, 2.5, 2.7), 1.0e-12);
        expectNear(unoccludedRadiance(-1.5, 0.3), shadeAt(scene, LinkShader.Method.METHOD_D, true, -1.5, 0.3), 1.0e-12);
    }

    @Test
    void methodDRecomputesTheVisibilityOfTheNode() {
        // Arrange
        GalerkinTestScene scene = new GalerkinTestScene();
        shadowScene(scene);

        // Act: in the umbra, in the penumbra, and with the visible fraction of the links
        final double umbra = shadeAt(scene, LinkShader.Method.METHOD_D, true, 0.5, 0.45);
        final double penumbra = shadeAt(scene, LinkShader.Method.METHOD_D, true, 1.5, 0.5);
        final double byLinks = shadeAt(scene, LinkShader.Method.METHOD_B, true, 0.5, 0.45);
        final double notRecomputed = shadeAt(scene, LinkShader.Method.METHOD_D, false, 0.5, 0.45);

        // Assert: at x = 1.5 the half x < 0.5 of the light is hidden, the half farther from the point
        expectDoubleEq(0.0, umbra);
        expectGt(penumbra, 0.3 * unoccludedRadiance(1.5, 0.5));
        expectLt(penumbra, 0.7 * unoccludedRadiance(1.5, 0.5));
        expectGt(byLinks, 0.0);
        expectLt(byLinks, unoccludedRadiance(0.5, 0.45));
        expectDoubleEq(byLinks, notRecomputed);
    }

    @Test
    void aLightThatReceivesNothingShowsItsEmission() {
        // Arrange
        GalerkinTestScene scene = new GalerkinTestScene();
        shadowScene(scene);

        // Act
        final LocalMesh mesh = shaded(scene, 1, LinkShader.Method.METHOD_B, false);

        // Assert
        final PatchMesh patch = scene.getMeshes().get(1);
        expectNear(1.0, mesh.radianceAt(patch.getFrame().toPlane(new Vector3Dd(0.3, 0.4, 2))).getG(), 1.0e-12);
    }
}
