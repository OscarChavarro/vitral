package vsdk.toolkit.render.globalIllumination.galerkin.shaftCulling;

import org.junit.jupiter.api.Test;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.render.globalIllumination.galerkin.GalerkinTestScene;

import static vsdk.toolkit.GTestAssertions.expectAnyThrow;
import static vsdk.toolkit.GTestAssertions.expectDoubleEq;
import static vsdk.toolkit.GTestAssertions.expectEq;
import static vsdk.toolkit.GTestAssertions.expectFalse;
import static vsdk.toolkit.GTestAssertions.expectTrue;

/**
What a shaft between two polygons keeps of the faces of a scene, against
faces known to be inside, across or outside the prism between two squares.
*/
class ShaftTest {
    private static final double EPSILON = 1.0e-6;

    /** The unit square at height z; up tells the side of its normal */
    private static void square(ShaftPolygon polygon, double z, boolean up) {
        Vector3Dd[] vertices = {new Vector3Dd(0, 0, z), new Vector3Dd(1, 0, z), new Vector3Dd(1, 1, z), new Vector3Dd(0, 1, z)};
        if ( !up ) {
            final Vector3Dd swapped = vertices[1];
            vertices[1] = vertices[3];
            vertices[3] = swapped;
        }
        polygon.setPlane(new Vector3Dd(0, 0, up ? 1 : -1), up ? -z : z);
        polygon.setVertices(vertices, 4);
    }

    /** The number of faces that the culling of all the faces of the scene, in one node, keeps */
    private static int facesKept(GalerkinTestScene scene, Shaft shaft) {
        scene.groupFaces(scene.getFaces().getNumberOfFaces());
        GalerkinCandidateList world = new GalerkinCandidateList();
        GalerkinCandidateList culled = new GalerkinCandidateList();
        world.addNode(scene.getGeometries().getClusterRoot());
        shaft.doCulling(world, culled, ShaftCullStrategy.ALWAYS_OPEN, EPSILON);
        int kept = 0;
        for ( int i = 0; i < culled.size(); i++ ) {
            kept += culled.isFaceSet(i) ? culled.getNumberOfFaces(i) : scene.getGeometries().getNumberOfItems(culled.getNode(i));
        }
        return kept;
    }

    @Test
    void theShaftOfTwoSquaresIsTheirPrismWhateverTheirSides() {
        // Arrange
        final Vector3Dd[] offsets = {
            new Vector3Dd(0.4, 0.4, 0.5), new Vector3Dd(0.9, 0.4, 0.5), new Vector3Dd(1.2, 0.4, 0.5), new Vector3Dd(0.4, 0.4, 1.5),
            new Vector3Dd(-0.5, -0.5, 0.5)};
        final int[] expected = {1, 1, 0, 0, 0};
        for ( int sides = 0; sides < 4; sides++ ) {
            for ( int i = 0; i < 5; i++ ) {
                GalerkinTestScene scene = new GalerkinTestScene();
                scene.addFloor(offsets[i].x(), offsets[i].y(), offsets[i].z(), 0.2, 0.5, 0);
                Shaft shaft = new Shaft(scene.getFaces(), scene.getGeometries());
                ShaftPolygon bottom = new ShaftPolygon();
                ShaftPolygon top = new ShaftPolygon();
                square(bottom, 0, sides % 2 == 0);
                square(top, 1, sides / 2 == 0);

                // Act
                shaft.constructFromPolygonToPolygon(bottom, top, EPSILON);

                // Assert
                expectEq(expected[i], facesKept(scene, shaft));
                expectFalse(shaft.isCut());
            }
        }
    }

    @Test
    void aFaceAcrossTheWholeShaftCutsIt() {
        // Arrange: a large square between the two
        GalerkinTestScene scene = new GalerkinTestScene();
        scene.addFloor(-2, -2, 0.5, 5, 0.5, 0);
        Shaft shaft = new Shaft(scene.getFaces(), scene.getGeometries());
        ShaftPolygon bottom = new ShaftPolygon();
        ShaftPolygon top = new ShaftPolygon();
        square(bottom, 0, true);
        square(top, 1, false);
        shaft.constructFromPolygonToPolygon(bottom, top, EPSILON);

        // Act
        final int kept = facesKept(scene, shaft);

        // Assert
        expectEq(1, kept);
        expectTrue(shaft.isCut());
    }

    @Test
    void aFaceIsKeptWhenOnlyItsEdgesEnterTheShaft() {
        // Arrange: a strip across the shaft, and a triangle whose box enters the shaft but not itself
        GalerkinTestScene strip = new GalerkinTestScene();
        GalerkinTestScene corner = new GalerkinTestScene();
        strip.addRectangle(new Vector3Dd(-1, 0.4, 0.5), new Vector3Dd(3, 0, 0), new Vector3Dd(0, 0.2, 0), 0.5, 0);
        corner.addTriangle(new Vector3Dd(2.5, 0, 0.5), new Vector3Dd(2.5, 2.5, 0.5), new Vector3Dd(0, 2.5, 0.5), 0.5, 0);
        Shaft stripShaft = new Shaft(strip.getFaces(), strip.getGeometries());
        Shaft cornerShaft = new Shaft(corner.getFaces(), corner.getGeometries());
        ShaftPolygon bottom = new ShaftPolygon();
        ShaftPolygon top = new ShaftPolygon();
        square(bottom, 0, true);
        square(top, 1, false);
        stripShaft.constructFromPolygonToPolygon(bottom, top, EPSILON);
        cornerShaft.constructFromPolygonToPolygon(bottom, top, EPSILON);

        // Act / Assert
        expectEq(1, facesKept(strip, stripShaft));
        expectFalse(stripShaft.isCut());
        expectEq(0, facesKept(corner, cornerShaft));
        expectFalse(cornerShaft.isCut());
    }

    @Test
    void theOmittedFacesAreNotKept() {
        // Arrange
        GalerkinTestScene scene = new GalerkinTestScene();
        for ( int i = 1; i < 4; i++ ) {
            scene.addFloor(0.4, 0.4, 0.25 * i, 0.2, 0.5, 0);
        }
        Shaft shaft = new Shaft(scene.getFaces(), scene.getGeometries());
        ShaftPolygon bottom = new ShaftPolygon();
        ShaftPolygon top = new ShaftPolygon();
        square(bottom, 0, true);
        square(top, 1, false);
        shaft.constructFromPolygonToPolygon(bottom, top, EPSILON);

        // Act
        shaft.setShaftOmit(0);
        shaft.setShaftOmit(2);

        // Assert
        expectEq(1, facesKept(scene, shaft));
    }

    @Test
    void aShaftPolygonHasAtMostFourVertices() {
        // Arrange
        ShaftPolygon polygon = new ShaftPolygon();
        Vector3Dd[] vertices = {
            new Vector3Dd(0, 0, 0), new Vector3Dd(1, 0, 0), new Vector3Dd(1, 1, 0), new Vector3Dd(0, 1, 0), new Vector3Dd(-1, 0, 0)};

        // Act / Assert
        expectEq(4, ShaftPolygon.getMaximumVertices());
        expectAnyThrow(() -> polygon.setVertices(vertices, 5));
        polygon.setVertices(vertices, 3);
        expectEq(3, polygon.getNumberOfVertices());
        expectDoubleEq(1.0, polygon.getBounds().extent(0));
    }

    @Test
    void exclusionsWithoutFacesExcludeNothing() {
        // Arrange / Act
        final GalerkinRayExclusions none = new GalerkinRayExclusions();
        final GalerkinRayExclusions some = new GalerkinRayExclusions(3, 4, -1, -1, 7, 10, 12, -1, 0, -1);

        // Assert
        for ( int i = 0; i < 20; i++ ) {
            expectFalse(none.excludesFace(i));
            expectFalse(none.excludesNode(i));
            expectTrue(some.excludesFace(i) == (i == 3 || i == 4 || (i >= 10 && i <= 12)));
            expectTrue(some.excludesNode(i) == (i == 7));
        }
    }
}
