package vsdk.toolkit.render.globalIllumination.galerkin.hierarchicalModel;

import java.util.ArrayList;

import org.junit.jupiter.api.Test;
import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.mathCore.linealAlgebra.Vector2Dd;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.element.PlanarFace;
import vsdk.toolkit.render.globalIllumination.galerkin.GalerkinSolver;
import vsdk.toolkit.render.globalIllumination.galerkin.GalerkinTestScene;
import vsdk.toolkit.render.globalIllumination.galerkin.configuration.GalerkinBasisType;

import static vsdk.toolkit.GTestAssertions.expectAnyThrow;
import static vsdk.toolkit.GTestAssertions.expectDoubleEq;
import static vsdk.toolkit.GTestAssertions.expectEq;
import static vsdk.toolkit.GTestAssertions.expectFalse;
import static vsdk.toolkit.GTestAssertions.expectGe;
import static vsdk.toolkit.GTestAssertions.expectGt;
import static vsdk.toolkit.GTestAssertions.expectNear;
import static vsdk.toolkit.GTestAssertions.expectTrue;

/**
The elements of a face and of a cluster: their basis, their regular
subdivision, their geometry, their links and the tables that hold them.
*/
class GalerkinElementTest {
    private static final double EPSILON = 1.0e-6;

    /** The nodes and weights of the Gauss rule of 4 points in [0, 1], exact to degree 7 */
    private static double gaussNode(int i) {
        final double x = i == 0 || i == 3 ? 0.8611363115940526 : 0.3399810435848563;
        return 0.5 + (i < 2 ? -0.5 : 0.5) * x;
    }

    private static double gaussWeight(int i) {
        return 0.5 * (i == 0 || i == 3 ? 0.3478548451374538 : 0.6521451548625461);
    }

    /** A triangle of index 0 and a parallelogram of index 1, bound to the solver */
    private static void twoFaces(GalerkinTestScene scene, GalerkinSolver solver, GalerkinBasisType basis) {
        scene.addTriangle(new Vector3Dd(0, 0, 0), new Vector3Dd(2, 0, 0), new Vector3Dd(0, 3, 0), 0.5, Math.PI);
        scene.addRectangle(new Vector3Dd(0, 0, 1), new Vector3Dd(2, 0, 0), new Vector3Dd(1, 2, 0), 0.5, Math.PI);
        scene.groupFaces(1);
        scene.bind(solver);
        solver.getState().setBasisType(basis);
        solver.getState().setClustered(1);
        solver.initialize();
    }

    /** Makes coefficient i of the element values[i] */
    private static void setCoefficients(GalerkinElement element, final double[] values, int count) {
        for ( int i = 0; i < count; i++ ) {
            element.getRadiance()[i].set(new ColorRgb(values[i], 2.0 * values[i], 0));
        }
    }

    private static double valueAt(GalerkinElement element, double u, double v) {
        return GalerkinBasis.radianceAtPoint(element, element.getRadiance(), u, v).getR();
    }

    @Test
    void theBasisFunctionsAreOrthonormal() {
        // Arrange
        final GalerkinBasisType[] types = {
            GalerkinBasisType.GALERKIN_CONSTANT, GalerkinBasisType.GALERKIN_LINEAR,
            GalerkinBasisType.GALERKIN_QUADRATIC, GalerkinBasisType.GALERKIN_CUBIC};
        final int[] sizes = {1, 3, 6, 10};
        for ( int t = 0; t < 4; t++ ) {
            GalerkinTestScene scene = new GalerkinTestScene();
            GalerkinSolver solver = new GalerkinSolver();
            twoFaces(scene, solver, types[t]);
            expectEq(sizes[t], GalerkinState.basisSizeOf(types[t]));
            expectEq(sizes[t] * sizes[t], GalerkinState.coefficientsPerLink(types[t]));
            for ( int f = 0; f < 2; f++ ) {
                GalerkinElement element = solver.getState().topLevelElement(f);
                expectEq(sizes[t], (int)(element.getBasisSize()));
                for ( int a = 0; a < sizes[t]; a++ ) {
                    for ( int b = 0; b <= a; b++ ) {
                        // Act: the mean over the element of the product of two functions
                        double mean = 0.0;
                        for ( int i = 0; i < 4; i++ ) {
                            for ( int j = 0; j < 4; j++ ) {
                                final double u = gaussNode(i);
                                final double shrink = f == 0 ? 1.0 - u : 1.0;
                                final double v = gaussNode(j) * shrink;
                                double[] one = {0, 0, 0, 0, 0, 0, 0, 0, 0, 0};
                                double[] other = {0, 0, 0, 0, 0, 0, 0, 0, 0, 0};
                                one[a] = 1.0;
                                other[b] = 1.0;
                                setCoefficients(element, one, sizes[t]);
                                final double x = valueAt(element, u, v);
                                setCoefficients(element, other, sizes[t]);
                                final double y = valueAt(element, u, v);
                                mean += gaussWeight(i) * gaussWeight(j) * (f == 0 ? 2.0 * shrink : 1.0) * x * y;
                            }
                        }

                        // Assert
                        expectNear(a == b ? 1.0 : 0.0, mean, 1.0e-6);
                    }
                }
            }
            solver.destroy();
        }
    }

    @Test
    void pushToTheChildrenKeepsTheRadianceOfEveryPoint() {
        // Arrange: a polynomial of the basis is one of the basis of the children too
        final double[] values = {5, 1, -2, 0.5, 0.25, -0.75, 0.1, 0.2, -0.3, 0.4};
        final GalerkinBasisType[] types = {
            GalerkinBasisType.GALERKIN_CONSTANT, GalerkinBasisType.GALERKIN_LINEAR,
            GalerkinBasisType.GALERKIN_QUADRATIC, GalerkinBasisType.GALERKIN_CUBIC};
        for ( int t = 0; t < 4; t++ ) {
            GalerkinTestScene scene = new GalerkinTestScene();
            GalerkinSolver solver = new GalerkinSolver();
            twoFaces(scene, solver, types[t]);
            for ( int f = 0; f < 2; f++ ) {
                GalerkinElement element = solver.getState().topLevelElement(f);
                element.regularSubDivide(EPSILON);
                setCoefficients(element, values, element.getBasisSize());
                for ( int c = 0; c < 4; c++ ) {
                    GalerkinElement child = element.getRegularSubElements()[c];

                    // Act
                    GalerkinBasis.push(element, element.getRadiance(), child, child.getRadiance(), EPSILON);

                    // Assert
                    for ( int i = 0; i < 4; i++ ) {
                        final Vector2Dd p = new Vector2Dd(0.1 + 0.2 * i, 0.3 - 0.05 * i);
                        final Vector2Dd q = child.getTransformToParent().transformPoint(p);
                        expectNear(valueAt(element, q.x(), q.y()), valueAt(child, p.x(), p.y()), 1.0e-6);
                    }
                }
            }
            solver.destroy();
        }
    }

    @Test
    void noCoefficientsAreNoRadiance() {
        // Arrange
        GalerkinTestScene scene = new GalerkinTestScene();
        GalerkinSolver solver = new GalerkinSolver();
        twoFaces(scene, solver, GalerkinBasisType.GALERKIN_LINEAR);

        // Act
        final ColorRgb radiance = GalerkinBasis.radianceAtPoint(solver.getState().topLevelElement(0), null, 0.2, 0.2);

        // Assert
        expectTrue(radiance.isBlack());
        solver.destroy();
    }

    @Test
    void aSubdividedElementIsFourQuartersOfIt() {
        // Arrange
        GalerkinTestScene scene = new GalerkinTestScene();
        GalerkinSolver solver = new GalerkinSolver();
        twoFaces(scene, solver, GalerkinBasisType.GALERKIN_LINEAR);
        final double[] areas = {3.0, 4.0};
        for ( int f = 0; f < 2; f++ ) {
            GalerkinElement element = solver.getState().topLevelElement(f);
            final int before = GalerkinElement.getNumberOfSurfaceElements();

            // Act
            element.regularSubDivide(EPSILON);
            element.regularSubDivide(EPSILON);

            // Assert: the second call finds the element subdivided
            expectEq(before + 4, GalerkinElement.getNumberOfSurfaceElements());
            expectNear(areas[f], element.getArea(), 1.0e-12);
            Vector3Dd middle = new Vector3Dd(0, 0, 0);
            for ( int c = 0; c < 4; c++ ) {
                GalerkinElement child = element.getRegularSubElements()[c];
                Vector3Dd[] corners = new Vector3Dd[8];
                final int n = child.vertices(corners);
                expectEq(f == 0 ? 3 : 4, n);
                final Vector3Dd edge = corners[1].subtract(corners[0]);
                final double half = f == 0 ? 0.5 : 1.0;
                expectNear(areas[f] / 4.0, child.getArea(), 1.0e-12);
                expectNear(areas[f] / 4.0, half * edge.crossProduct(corners[n - 1].subtract(corners[0])).z(), 1.0e-12);
                expectTrue(child.getParent() == element);
                middle = middle.add(child.midPoint());

                // The leaf that holds the point (0.3, 0.2) of the child is the child
                final Vector2Dd inParent = child.getTransformToParent().transformPoint(new Vector2Dd(0.3, 0.2));
                double[] u = {inParent.x()};
                double[] v = {inParent.y()};
                expectTrue(element.regularLeafAtPoint(u, v) == child);
                expectNear(0.3, u[0], 1.0e-12);
                expectNear(0.2, v[0], 1.0e-12);
            }
            // The centroid of the parts is the one of the whole
            expectNear(0.0, middle.multiply(0.25).distance(element.midPoint()), 1.0e-12);
        }
        solver.destroy();
    }

    @Test
    void aClusterHasTheCornersOfItsBox() {
        // Arrange
        GalerkinTestScene scene = new GalerkinTestScene();
        GalerkinSolver solver = new GalerkinSolver();
        twoFaces(scene, solver, GalerkinBasisType.GALERKIN_CONSTANT);
        GalerkinElement cluster = solver.getState().getTopCluster();

        // Act
        Vector3Dd[] corners = new Vector3Dd[8];
        final int n = cluster.vertices(corners);

        // Assert: the box of the two faces is [0, 3] x [0, 3] x [0, 1]
        expectEq(8, n);
        Vector3Dd sum = new Vector3Dd(0, 0, 0);
        for ( int i = 0; i < 8; i++ ) {
            sum = sum.add(corners[i]);
            expectTrue(corners[i].x() == 0.0 || corners[i].x() == 3.0);
            expectTrue(corners[i].z() == 0.0 || corners[i].z() == 1.0);
            for ( int j = 0; j < i; j++ ) {
                expectGt(corners[i].distance(corners[j]), 0.5);
            }
        }
        expectNear(0.0, sum.multiply(0.125).distance(cluster.midPoint()), 1.0e-12);
        expectEq(2, cluster.getNumberOfPatches());
        expectGe(GalerkinElement.getNumberOfClusters(), 1);
        expectAnyThrow(() -> cluster.regularSubDivide(EPSILON));
        solver.destroy();
    }

    @Test
    void theLinksAreCountedByTheKindOfTheirEnds() {
        // Arrange
        GalerkinTestScene scene = new GalerkinTestScene();
        GalerkinSolver solver = new GalerkinSolver();
        twoFaces(scene, solver, GalerkinBasisType.GALERKIN_CONSTANT);
        GalerkinState state = solver.getState();
        GalerkinElement cluster = state.getTopCluster();
        GalerkinElement surface = state.topLevelElement(0);
        final int all = Interaction.getNumberOfInteractions();
        final int clusterToCluster = Interaction.getNumberOfClusterToClusterInteractions();
        final int clusterToSurface = Interaction.getNumberOfClusterToSurfaceInteractions();
        final int surfaceToCluster = Interaction.getNumberOfSurfaceToClusterInteractions();
        final int surfaceToSurface = Interaction.getNumberOfSurfaceToSurfaceInteractions();
        double[] k = {0.25};

        // Act
        Interaction[] links = {
            Interaction.create(state, cluster, cluster, k, 0.5, (byte)1, (byte)1, (byte)1, (byte)255),
            Interaction.create(state, surface, cluster, k, 0.5, (byte)1, (byte)1, (byte)1, (byte)255),
            Interaction.create(state, cluster, surface, k, 0.5, (byte)1, (byte)1, (byte)1, (byte)255),
            Interaction.create(state, surface, surface, k, 0.5, (byte)1, (byte)1, (byte)1, (byte)255)};

        // Assert
        expectEq(all + 4, Interaction.getNumberOfInteractions());
        expectEq(clusterToCluster + 1, Interaction.getNumberOfClusterToClusterInteractions());
        expectEq(clusterToSurface + 1, Interaction.getNumberOfClusterToSurfaceInteractions());
        expectEq(surfaceToCluster + 1, Interaction.getNumberOfSurfaceToClusterInteractions());
        expectEq(surfaceToSurface + 1, Interaction.getNumberOfSurfaceToSurfaceInteractions());
        for ( int i = 0; i < 4; i++ ) {
            expectDoubleEq(0.5, links[i].getDeltaK());
            Interaction.interactionDestroy(links[i]);
        }
        expectEq(all, Interaction.getNumberOfInteractions());
        expectEq(surfaceToSurface, Interaction.getNumberOfSurfaceToSurfaceInteractions());
        solver.destroy();
    }

    @Test
    void theBasisChangesOnlyWithoutElements() {
        // Arrange
        GalerkinTestScene scene = new GalerkinTestScene();
        GalerkinSolver solver = new GalerkinSolver();
        twoFaces(scene, solver, GalerkinBasisType.GALERKIN_CONSTANT);
        solver.getState().setBasisType(GalerkinBasisType.GALERKIN_LINEAR);

        // Act / Assert
        expectAnyThrow(() -> solver.getState().prepareElements());
        solver.terminate();
        solver.destroyTopLevelElement(0);
        solver.destroyTopLevelElement(1);
        expectEq(0, solver.getState().getElements().getNumberOfLiveElements());
        scene.bind(solver);
        solver.initialize();
        expectEq(3, solver.getState().getElements().getCoefficientsPerElement());
        expectNear(1.0, solver.getFaceRadiance(1).getR(), 1.0e-12);
        solver.destroy();
    }

    @Test
    void aHostCanCreateTheElementsInAnyOrder() {
        // Arrange
        GalerkinTestScene scene = new GalerkinTestScene();
        GalerkinSolver solver = new GalerkinSolver();
        for ( int i = 0; i < 200; i++ ) {
            scene.addFloor(i, 0, 0, 1, 0.5, 0);
        }
        solver.setFaces(scene.getFaces());

        // Act
        solver.createTopLevelElement(3);
        solver.createTopLevelElement(190);

        // Assert
        expectEq(3, solver.getTopLevelElement(3).getFaceIndex());
        expectEq(190, solver.getTopLevelElement(190).getFaceIndex());
        expectTrue(solver.getTopLevelElement(100) == null);
        expectNear(190.5, solver.getTopLevelElement(190).midPoint().x(), 1.0e-12);
        expectTrue(solver.getState().clusterElement(0) == null);
        expectTrue(solver.getState().clusterElement(-1) == null);
        solver.destroy();
    }

    @Test
    void aClearedTableTakesAnotherScene() {
        // Arrange
        GalerkinFaceTable faces = new GalerkinFaceTable();
        GalerkinGeometryTable geometries = new GalerkinGeometryTable();
        final Vector3Dd[] square = {new Vector3Dd(0, 0, 0), new Vector3Dd(1, 0, 0), new Vector3Dd(1, 1, 0), new Vector3Dd(0, 1, 0)};
        final Vector3Dd[] triangle = {new Vector3Dd(0, 0, 0), new Vector3Dd(1, 0, 0), new Vector3Dd(0, 1, 0)};
        for ( int i = 0; i < 3; i++ ) {
            faces.addFace(i, new PlanarFace(4, square), new ColorRgb(1, 1, 1), new ColorRgb(2, 2, 2), true, 2 - i);
            geometries.addNode(GalerkinGeometryNodeKind.FACE_SET, true, faces.getBounds(i), i, i);
        }
        ArrayList<Integer> items = new ArrayList<>();
        items.add(1);
        geometries.setItems(1, items);
        geometries.setClusterRoot(1);
        geometries.addToSceneWorld(2);
        expectEq(3, geometries.getNumberOfNodes());
        expectEq(1, geometries.getClusterWorld().size());
        expectAnyThrow(() -> geometries.setItems(1, items));

        // Act
        faces.clear();
        geometries.clear();

        // Assert
        expectEq(0, faces.getNumberOfFaces());
        expectEq(0, faces.getNumberOfOrderedFaces());
        expectEq(0, geometries.getNumberOfNodes());
        expectEq(-1, geometries.getClusterRoot());
        expectEq(0, geometries.getClusterWorld().size());
        expectEq(0, geometries.getSceneWorld().size());
        faces.addFace(0, new PlanarFace(3, triangle), new ColorRgb(), new ColorRgb(), false, -1);
        expectEq(1, faces.getNumberOfFaces());
        expectEq(3, faces.getFace(0).getNumberOfVertices());
        expectFalse(faces.isLightSource(0));
        expectEq(-1, faces.getTwin(0));
        geometries.setClusterRoot(-1);
        expectEq(0, geometries.getClusterWorld().size());
    }
}
