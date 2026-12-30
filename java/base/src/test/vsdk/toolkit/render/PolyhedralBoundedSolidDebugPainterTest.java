package vsdk.toolkit.render;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.camera.Camera;
import vsdk.toolkit.environment.geometry.volume.Box;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolid;
import vsdk.toolkit.environment.material.RendererConfiguration;
import vsdk.toolkit.render.gizmo.Gizmo3DDrawList;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.offset;

/**
Exercises the debug presentations of a solid, on a unit cube (12 edges,
8 vertices, 6 faces of 4 half edges).
*/
class PolyhedralBoundedSolidDebugPainterTest
{
    private static final double EPS = 1.0e-9;

    private static PolyhedralBoundedSolid createCube()
    {
        return new Box(new Vector3Dd(1, 1, 1)).exportToPolyhedralBoundedSolid();
    }

    private static Camera createCamera()
    {
        Camera camera = new Camera();

        camera.setProjectionMode(Camera.PROJECTION_MODE_PERSPECTIVE);
        camera.updateViewportResize(400, 400);
        camera.setPosition(new Vector3Dd(5, 3, 2));
        camera.setFocusedPositionMaintainingOrthogonality(new Vector3Dd(0, 0, 0));
        camera.updateVectors();
        return camera;
    }

    @Test
    void given_cube_when_edgesPainted_then_twelveThinWhiteSegments()
    {
        // 1. Arrange
        PolyhedralBoundedSolid solid = createCube();
        Gizmo3DDrawList list = new Gizmo3DDrawList();

        // Action
        PolyhedralBoundedSolidDebugPainter.paintEdges(list, solid);

        // Assert
        assertThat(list.getPrimitives()).hasSize(1);
        Gizmo3DDrawList.Primitive edges = list.getPrimitives().get(0);
        assertThat(edges.getKind()).isEqualTo(Gizmo3DDrawList.Kind.LINES);
        assertThat(edges.getNumberOfVertices()).isEqualTo(12 * 2);
        assertThat(edges.getLineWidth())
            .isEqualTo(PolyhedralBoundedSolidDebugPainter.EDGE_LINE_WIDTH);
        assertThat(edges.getDepthBias())
            .isEqualTo(PolyhedralBoundedSolidDebugPainter.WIREFRAME_DEPTH_BIAS);
        assertThat(edges.getColor(0)).isEqualTo(new ColorRgb(1, 1, 1));
    }

    @Test
    void given_markedEdge_when_edgesPainted_then_itIsWider()
    {
        // 1. Arrange
        PolyhedralBoundedSolid solid = createCube();
        Gizmo3DDrawList list = new Gizmo3DDrawList();

        solid.getEdgesList().get(0).setDebugColor(new ColorRgb(0, 1, 0));

        // Action
        PolyhedralBoundedSolidDebugPainter.paintEdges(list, solid);

        // Assert
        assertThat(list.getPrimitives()).hasSize(2);
        assertThat(list.getPrimitives().get(0).getLineWidth())
            .isEqualTo(PolyhedralBoundedSolidDebugPainter.MARKED_EDGE_LINE_WIDTH);
        assertThat(list.getPrimitives().get(0).getNumberOfVertices()).isEqualTo(2);
        assertThat(list.getPrimitives().get(1).getNumberOfVertices()).isEqualTo(11 * 2);
    }

    @Test
    void given_cube_when_verticesPainted_then_eightRedPoints()
    {
        // 1. Arrange
        PolyhedralBoundedSolid solid = createCube();
        Gizmo3DDrawList list = new Gizmo3DDrawList();

        // Action
        PolyhedralBoundedSolidDebugPainter.paintVertices(list, solid);

        // Assert
        assertThat(list.getPrimitives()).hasSize(1);
        Gizmo3DDrawList.Primitive points = list.getPrimitives().get(0);
        assertThat(points.getKind()).isEqualTo(Gizmo3DDrawList.Kind.POINTS);
        assertThat(points.getNumberOfVertices()).isEqualTo(8);
        assertThat(points.getPointSize())
            .isEqualTo(PolyhedralBoundedSolidDebugPainter.VERTEX_POINT_SIZE);
        assertThat(points.getDepthBias())
            .isEqualTo(PolyhedralBoundedSolidDebugPainter.POINTS_DEPTH_BIAS);
    }

    @Test
    void given_cube_when_vertexNormalsPainted_then_oneSegmentPerHalfEdgeAlongTheFaceNormal()
    {
        // 1. Arrange
        PolyhedralBoundedSolid solid = createCube();
        Gizmo3DDrawList list = new Gizmo3DDrawList();

        // Action
        PolyhedralBoundedSolidDebugPainter.paintVertexNormals(list, solid);

        // Assert
        Gizmo3DDrawList.Primitive normals = list.getPrimitives().get(0);
        assertThat(normals.getNumberOfVertices()).isEqualTo(6 * 4 * 2);
        assertThat(normals.getColor(0))
            .isEqualTo(PolyhedralBoundedSolidDebugPainter.NORMAL_COLOR);
        double length = normals.getVertex(1).subtract(normals.getVertex(0)).length();
        assertThat(length).isCloseTo(
            PolyhedralBoundedSolidDebugPainter.NORMAL_LINE_LENGTH * 0.99,
            offset(EPS));
    }

    @Test
    void given_validCube_when_degenerateFacesPainted_then_nothingIsAdded()
    {
        // 1. Arrange
        PolyhedralBoundedSolid solid = createCube();
        Gizmo3DDrawList list = new Gizmo3DDrawList();

        // Action
        PolyhedralBoundedSolidDebugPainter.paintDegenerateFaces(list, solid);

        // Assert
        assertThat(list.getPrimitives()).isEmpty();
        assertThat(PolyhedralBoundedSolidDebugPainter.isDrawnAsBoundaryOnly(
            solid.getPolygonsList().get(0))).isFalse();
    }

    @Test
    void given_oneFace_when_faceBoundariesPainted_then_curvedArrowsInItsColor()
    {
        // 1. Arrange
        PolyhedralBoundedSolid solid = createCube();
        Gizmo3DDrawList list = new Gizmo3DDrawList();

        // Action
        PolyhedralBoundedSolidDebugPainter.paintFaceBoundaries(list, solid, 2);

        // Assert
        assertThat(list.getPrimitives()).hasSize(1);
        Gizmo3DDrawList.Primitive arrows = list.getPrimitives().get(0);
        assertThat(arrows.getLineWidth())
            .isEqualTo(PolyhedralBoundedSolidDebugPainter.SELECTED_FACE_LINE_WIDTH);
        assertThat(arrows.getColor(0))
            .isEqualTo(PolyhedralBoundedSolidDebugPainter.colorForFaceIndex(2));
        // Each of the 4 half edges is a curved arrow of several segments
        assertThat(arrows.getNumberOfVertices()).isGreaterThan(4 * 2);
    }

    @Test
    void given_allFaces_when_faceBoundariesPainted_then_eachFaceHasItsColor()
    {
        // 1. Arrange
        PolyhedralBoundedSolid solid = createCube();
        Gizmo3DDrawList list = new Gizmo3DDrawList();

        // Action
        PolyhedralBoundedSolidDebugPainter.paintFaceBoundaries(list, solid, -1);

        // Assert
        assertThat(list.getPrimitives()).hasSize(1);
        Gizmo3DDrawList.Primitive arrows = list.getPrimitives().get(0);
        assertThat(arrows.getLineWidth())
            .isEqualTo(PolyhedralBoundedSolidDebugPainter.FACE_LINE_WIDTH);
        assertThat(arrows.getColor(0))
            .isEqualTo(PolyhedralBoundedSolidDebugPainter.colorForFaceIndex(0));
        assertThat(arrows.getColor(arrows.getNumberOfVertices() - 1))
            .isEqualTo(PolyhedralBoundedSolidDebugPainter.colorForFaceIndex(5));
    }

    @Test
    void given_noCamera_when_edgeVisibilityPainted_then_allEdgesAreVisible()
    {
        // 1. Arrange
        PolyhedralBoundedSolid solid = createCube();
        Gizmo3DDrawList list = new Gizmo3DDrawList();

        // Action
        PolyhedralBoundedSolidDebugPainter.paintEdgeVisibility(list, solid,
            null, -1);

        // Assert
        assertThat(list.getPrimitives()).hasSize(1);
        Gizmo3DDrawList.Primitive edges = list.getPrimitives().get(0);
        assertThat(edges.getNumberOfVertices()).isEqualTo(12 * 2);
        assertThat(edges.getColor(0))
            .isEqualTo(PolyhedralBoundedSolidDebugPainter.VISIBLE_EDGE_COLOR);
    }

    @Test
    void given_camera_when_edgeVisibilityPainted_then_edgesAreHiddenContourOrVisible()
    {
        // 1. Arrange
        PolyhedralBoundedSolid solid = createCube();
        Gizmo3DDrawList list = new Gizmo3DDrawList();
        int hidden = 0;
        int contour = 0;
        int visible = 0;

        // Action
        PolyhedralBoundedSolidDebugPainter.paintEdgeVisibility(list, solid,
            createCamera(), -1);

        // Assert
        for ( Gizmo3DDrawList.Primitive p : list.getPrimitives() ) {
            for ( int i = 0; i < p.getNumberOfVertices(); i += 2 ) {
                ColorRgb c = p.getColor(i);
                if ( c.equals(PolyhedralBoundedSolidDebugPainter.HIDDEN_EDGE_COLOR) ) {
                    hidden++;
                }
                else if ( c.equals(PolyhedralBoundedSolidDebugPainter.CONTOUR_EDGE_COLOR) ) {
                    contour++;
                }
                else {
                    visible++;
                }
            }
        }
        // Seen from the side of a corner: 3 faces in front, 3 behind
        assertThat(hidden + contour + visible).isEqualTo(12);
        assertThat(hidden).isEqualTo(3);
        assertThat(contour).isEqualTo(6);
        assertThat(visible).isEqualTo(3);
    }

    @Test
    void given_oneEdgeAndCamera_when_edgeVisibilityPainted_then_faceNormalsAndSamplesAreAdded()
    {
        // 1. Arrange
        PolyhedralBoundedSolid solid = createCube();
        Gizmo3DDrawList list = new Gizmo3DDrawList();
        Camera camera = createCamera();
        int edge = findVisibleEdge(solid, camera);

        // Action
        PolyhedralBoundedSolidDebugPainter.paintEdgeVisibility(list, solid,
            camera, edge);

        // Assert
        int segments = 0;
        int samples = 0;
        for ( Gizmo3DDrawList.Primitive p : list.getPrimitives() ) {
            if ( p.getKind() == Gizmo3DDrawList.Kind.LINES ) {
                segments += p.getNumberOfVertices() / 2;
            }
            else {
                samples += p.getNumberOfVertices();
            }
        }
        // The edge and the normals of its two faces
        assertThat(segments).isEqualTo(3);
        assertThat(samples).isEqualTo(PolyhedralBoundedSolidDebugPainter.EDGE_SAMPLES);
    }

    private static int findVisibleEdge(PolyhedralBoundedSolid solid, Camera camera)
    {
        for ( int i = 0; i < solid.getEdgesList().size(); i++ ) {
            Gizmo3DDrawList seen = new Gizmo3DDrawList();
            PolyhedralBoundedSolidDebugPainter.paintEdgeVisibility(seen, solid,
                camera, i);
            if ( !seen.getPrimitives().get(0).getColor(0).equals(
                     PolyhedralBoundedSolidDebugPainter.HIDDEN_EDGE_COLOR) ) {
                return i;
            }
        }
        return -1;
    }

    @Test
    void given_configurationWithEverything_when_painted_then_overlaysInOrder()
    {
        // 1. Arrange
        PolyhedralBoundedSolid solid = createCube();
        Gizmo3DDrawList list = new Gizmo3DDrawList();
        RendererConfiguration quality = new RendererConfiguration();

        quality.setWires(true);
        quality.setPoints(true);
        quality.setNormals(true);
        quality.setBoundingVolume(true);
        quality.setSelectionCorners(true);

        // Action
        PolyhedralBoundedSolidDebugPainter.paint(list, solid, quality);

        // Assert
        // Edges, vertices, normals, then the box and the corners share the
        // width and bias of the normals
        assertThat(list.getPrimitives()).hasSize(3);
        assertThat(list.getPrimitives().get(0).getDepthBias())
            .isEqualTo(PolyhedralBoundedSolidDebugPainter.WIREFRAME_DEPTH_BIAS);
        assertThat(list.getPrimitives().get(1).getKind())
            .isEqualTo(Gizmo3DDrawList.Kind.POINTS);
        Gizmo3DDrawList.Primitive marks = list.getPrimitives().get(2);
        assertThat(marks.getNumberOfVertices())
            .isEqualTo(6 * 4 * 2 + 12 * 2 + 8 * 3 * 2);
        assertThat(marks.getColor(6 * 4 * 2))
            .isEqualTo(quality.getBoundingVolumeColor());
    }
}
