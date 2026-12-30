package vsdk.toolkit.render;

import java.util.HashSet;
import java.util.Set;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.camera.Camera;
import vsdk.toolkit.environment.geometry.volume.Box;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolid;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidFace;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidHalfEdge;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidVertex;
import vsdk.toolkit.render.gizmo.Gizmo2DDrawList;

import static org.assertj.core.api.Assertions.assertThat;

/**
Exercises the labels of the debugger of solids: a unit cube seen from the
front, along the x axis, so its front face (x = 0.5) hides the back one.
*/
class PolyhedralBoundedSolidDebugHUDPainterTest
{
    private static final int SIZE = 400;
    private static final int FONT_SIZE = 12;

    private static Camera createCamera()
    {
        Camera camera = new Camera();

        camera.setProjectionMode(Camera.PROJECTION_MODE_PERSPECTIVE);
        camera.updateViewportResize(SIZE, SIZE);
        camera.setPosition(new Vector3Dd(5, 0, 0));
        camera.setFocusedPositionMaintainingOrthogonality(new Vector3Dd(0, 0, 0));
        camera.updateVectors();
        return camera;
    }

    private static PolyhedralBoundedSolid createCube()
    {
        return new Box(new Vector3Dd(1, 1, 1)).exportToPolyhedralBoundedSolid();
    }

    /**
    @return the index of the face whose vertices are all at the front
    (x = 0.5)
    */
    private static int findFrontFace(PolyhedralBoundedSolid solid)
    {
        for ( int i = 0; i < solid.getPolygonsList().size(); i++ ) {
            _PolyhedralBoundedSolidFace face = solid.getPolygonsList().get(i);
            _PolyhedralBoundedSolidHalfEdge start =
                face.getBoundariesList().get(0).getBoundaryStartHalfEdge();
            _PolyhedralBoundedSolidHalfEdge he = start;
            boolean front = true;

            do {
                front &= he.getStartingVertex().getPosition().x() > 0.25;
                he = he.next();
            } while ( he != start );
            if ( front ) {
                return i;
            }
        }
        return -1;
    }

    @Test
    void given_cubeSeenFromTheFront_when_vertexLabelsPainted_then_onlyTheFrontVerticesAreListed()
    {
        // 1. Arrange
        PolyhedralBoundedSolid solid = createCube();
        Gizmo2DDrawList list = new Gizmo2DDrawList();
        Set<String> frontIds = new HashSet<String>();
        Set<String> labelledIds = new HashSet<String>();

        for ( int i = 0; i < solid.getVerticesList().size(); i++ ) {
            _PolyhedralBoundedSolidVertex v = solid.getVerticesList().get(i);
            if ( v.getPosition().x() > 0.25 ) {
                frontIds.add(Integer.toString(v.getId()));
            }
        }

        // Action
        PolyhedralBoundedSolidDebugHUDPainter.paintDebugVertexLabels(list,
            solid, createCamera(), SIZE, SIZE, FONT_SIZE);

        // Assert
        // Each back vertex projects near a front one, and shares its label
        assertThat(list.getPrimitivesInDrawingOrder()).hasSize(4);
        for ( Gizmo2DDrawList.Primitive label : list.getPrimitivesInDrawingOrder() ) {
            assertThat(label.getKind()).isEqualTo(Gizmo2DDrawList.Kind.LABEL);
            assertThat(label.getColor())
                .isEqualTo(PolyhedralBoundedSolidDebugHUDPainter.VERTEX_LABEL_COLOR);
            assertThat(label.getFontSize()).isEqualTo(FONT_SIZE);
            labelledIds.add(label.getText());
        }
        assertThat(labelledIds).isEqualTo(frontIds);
    }

    @Test
    void given_frontFace_when_faceLabelPainted_then_isItsIdAtTheCenterOfTheViewport()
    {
        // 1. Arrange
        PolyhedralBoundedSolid solid = createCube();
        Gizmo2DDrawList list = new Gizmo2DDrawList();
        Gizmo2DDrawList none = new Gizmo2DDrawList();
        int faceIndex = findFrontFace(solid);

        // Action
        PolyhedralBoundedSolidDebugHUDPainter.paintSelectedFaceLabel(list,
            solid, faceIndex, createCamera(), SIZE, SIZE, FONT_SIZE);
        PolyhedralBoundedSolidDebugHUDPainter.paintSelectedFaceLabel(none,
            solid, solid.getPolygonsList().size(), createCamera(), SIZE, SIZE,
            FONT_SIZE);

        // Assert
        assertThat(faceIndex).isNotNegative();
        assertThat(list.getPrimitivesInDrawingOrder()).hasSize(1);
        Gizmo2DDrawList.Primitive label = list.getPrimitivesInDrawingOrder().get(0);
        assertThat(label.getText()).isEqualTo(
            Integer.toString(solid.getPolygonsList().get(faceIndex).getId()));
        assertThat(label.getColor())
            .isEqualTo(PolyhedralBoundedSolidDebugHUDPainter.FACE_LABEL_COLOR);
        assertThat(label.getX(0)).isEqualTo(SIZE / 2.0);
        assertThat(label.getY(0)).isEqualTo(SIZE / 2.0);
        assertThat(none.isEmpty()).isTrue();
    }
}
