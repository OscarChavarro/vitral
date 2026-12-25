package vsdk.toolkit.render;

import java.util.ArrayList;
import java.util.LinkedHashSet;
import java.util.Set;

import vsdk.toolkit.common.VSDK;
import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.common.linealAlgebra.Matrix4x4d;
import vsdk.toolkit.common.linealAlgebra.Vector3Dd;
import vsdk.toolkit.common.linealAlgebra.Vector4Dd;
import vsdk.toolkit.environment.camera.Camera;
import vsdk.toolkit.environment.geometry.element.Ray;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolid;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolidNumericPolicy;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidFace;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidHalfEdge;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidLoop;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidVertex;
import vsdk.toolkit.render.gizmo.Gizmo2DDrawList;

/**
Labels of the debugger of `PolyhedralBoundedSolid`s over a viewport, as a
`Gizmo2DDrawList` that every adapter draws with its 2D draw list renderer:

- The id of the selected face, at the middle of its projection
  (`paintSelectedFaceLabel`).
- The ids of the vertices (`paintDebugVertexLabels`), grouping the ones
  that are close to each other in one label and leaving out the ones the
  solid hides (tested with a ray from the camera).
*/
public final class PolyhedralBoundedSolidDebugHUDPainter
{
    public static final ColorRgb FACE_LABEL_COLOR = new ColorRgb(0, 1, 1);
    public static final ColorRgb VERTEX_LABEL_COLOR = new ColorRgb(1, 1, 1);
    /// Distance, in pixels, from a vertex to its label, along x and y
    public static final int VERTEX_LABEL_OFFSET = 4;
    /// Vertices whose projections are closer than this, in pixels, share a
    /// label
    public static final double VERTEX_LABEL_GROUPING_PIXELS = 18.0;
    private static final double SCREEN_DISTANCE_DELTA = 1.0;

    private PolyhedralBoundedSolidDebugHUDPainter()
    {
    }

    /**
    Adds the label of a face: its id, in `FACE_LABEL_COLOR`, at the average
    of the projections of its vertices inside the view volume. Nothing is
    added for an index out of the faces of the solid, or a face with no
    vertex inside the view volume.
    @param out list receiving the label, in pixels of the viewport from its
    upper left corner
    @param solid solid the face belongs to
    @param faceIndex index of the face in the list of faces of the solid
    @param camera camera that views the solid
    @param viewportWidth width of the viewport, in pixels
    @param viewportHeight height of the viewport, in pixels
    @param fontSize size of the font of the label, in pixels
    */
    public static void paintSelectedFaceLabel(
        Gizmo2DDrawList out,
        PolyhedralBoundedSolid solid,
        int faceIndex,
        Camera camera,
        int viewportWidth,
        int viewportHeight,
        int fontSize)
    {
        if ( out == null || solid == null || solid.getPolygonsList() == null ||
             faceIndex < 0 || faceIndex >= solid.getPolygonsList().size() ) {
            return;
        }

        _PolyhedralBoundedSolidFace face = solid.getPolygonsList().get(faceIndex);
        ArrayList<Vector3Dd> projectedVertices = collectProjectedFaceVertices(
            face, camera, viewportWidth, viewportHeight);
        if ( projectedVertices.isEmpty() ) {
            return;
        }

        Vector3Dd projectedMidpoint = averageProjectedPosition(projectedVertices);
        out.addOverlayLabel(Math.round(projectedMidpoint.x()),
            Math.round(projectedMidpoint.y()), Integer.toString(face.getId()),
            FACE_LABEL_COLOR, fontSize, Gizmo2DDrawList.Alignment.LOWER_LEFT);
    }

    /**
    Adds the labels of the vertices of a solid, in `VERTEX_LABEL_COLOR`:
    the vertices that are close to each other (in space or in the viewport)
    share one label with their ids, `VERTEX_LABEL_OFFSET` pixels to the right
    and below the projection of the first one of them, and only the vertices
    not hidden by the solid are listed.
    @param out list receiving the labels, in pixels of the viewport from its
    upper left corner
    @param solid the solid
    @param camera camera that views the solid
    @param viewportWidth width of the viewport, in pixels
    @param viewportHeight height of the viewport, in pixels
    @param fontSize size of the font of the labels, in pixels
    */
    public static void paintDebugVertexLabels(
        Gizmo2DDrawList out,
        PolyhedralBoundedSolid solid,
        Camera camera,
        int viewportWidth,
        int viewportHeight,
        int fontSize)
    {
        if ( out == null || solid == null || solid.getVerticesList() == null ) {
            return;
        }

        ArrayList<VertexLabelGroup> vertexGroups = buildVertexGroups(solid,
            camera, viewportWidth, viewportHeight);

        for ( int i = 0; i < vertexGroups.size(); i++ ) {
            VertexLabelGroup group = vertexGroups.get(i);
            ArrayList<_PolyhedralBoundedSolidVertex> visibleVertices =
                filterVisibleVertices(group.vertices, solid, camera);

            if ( !visibleVertices.isEmpty() ) {
                out.addOverlayLabel(
                    Math.round(group.projectedPosition.x()) + VERTEX_LABEL_OFFSET,
                    Math.round(group.projectedPosition.y()) + VERTEX_LABEL_OFFSET,
                    buildVertexIdsLabel(visibleVertices), VERTEX_LABEL_COLOR,
                    fontSize, Gizmo2DDrawList.Alignment.LOWER_LEFT);
            }
        }
    }

    private static ArrayList<VertexLabelGroup> buildVertexGroups(
        PolyhedralBoundedSolid solid,
        Camera camera,
        int viewportWidth,
        int viewportHeight)
    {
        ArrayList<VertexLabelGroup> vertexGroups =
            new ArrayList<VertexLabelGroup>();
        PolyhedralBoundedSolidNumericPolicy.ToleranceContext numericContext =
            PolyhedralBoundedSolidNumericPolicy.forSolid(solid);
        double spatialTolerance = numericContext.bigEpsilon() * SCREEN_DISTANCE_DELTA;

        for ( int i = 0; i < solid.getVerticesList().size(); i++ ) {
            _PolyhedralBoundedSolidVertex vertex = solid.getVerticesList().get(i);
            Vector3Dd projectedPosition = projectVertexToViewport(vertex.getPosition(),
                camera, viewportWidth, viewportHeight);
            VertexLabelGroup group;

            if ( projectedPosition == null ) {
                continue;
            }
            group = findVertexGroup(vertexGroups, vertex, projectedPosition,
                spatialTolerance);
            if ( group == null ) {
                vertexGroups.add(new VertexLabelGroup(vertex, projectedPosition));
            }
            else {
                group.add(vertex, projectedPosition);
            }
        }
        return vertexGroups;
    }

    private static VertexLabelGroup findVertexGroup(
        ArrayList<VertexLabelGroup> vertexGroups,
        _PolyhedralBoundedSolidVertex vertex,
        Vector3Dd projectedPosition,
        double spatialTolerance)
    {
        for ( int i = 0; i < vertexGroups.size(); i++ ) {
            VertexLabelGroup group = vertexGroups.get(i);
            if ( group.containsCloseVertex(vertex, projectedPosition,
                 spatialTolerance) ) {
                return group;
            }
        }
        return null;
    }

    private static ArrayList<Vector3Dd> collectProjectedFaceVertices(
        _PolyhedralBoundedSolidFace face,
        Camera camera,
        int viewportWidth,
        int viewportHeight)
    {
        ArrayList<Vector3Dd> projected = new ArrayList<Vector3Dd>();
        Set<Integer> visitedVertexIds = new LinkedHashSet<Integer>();

        for ( int i = 0; i < face.getBoundariesList().size(); i++ ) {
            _PolyhedralBoundedSolidLoop loop = face.getBoundariesList().get(i);
            if ( loop == null || loop.getBoundaryStartHalfEdge() == null ) {
                continue;
            }

            _PolyhedralBoundedSolidHalfEdge start = loop.getBoundaryStartHalfEdge();
            _PolyhedralBoundedSolidHalfEdge he = start;
            do {
                _PolyhedralBoundedSolidVertex vertex = he.getStartingVertex();
                if ( vertex != null &&
                     visitedVertexIds.add(vertex.getId()) &&
                     vertex.getPosition() != null ) {
                    Vector3Dd projectedVertex = projectVertexToViewport(
                        vertex.getPosition(), camera, viewportWidth, viewportHeight);
                    if ( projectedVertex != null ) {
                        projected.add(projectedVertex);
                    }
                }
                he = he.next();
            } while ( he != start );
        }
        return projected;
    }

    private static Vector3Dd projectVertexToViewport(
        Vector3Dd worldPosition,
        Camera camera,
        int viewportWidth,
        int viewportHeight)
    {
        if ( worldPosition == null || camera == null ) {
            return null;
        }

        Matrix4x4d projection = camera.calculateProjectionMatrix();
        Vector4Dd clip = projection.multiply(new Vector4Dd(worldPosition.x(),
            worldPosition.y(), worldPosition.z(), 1.0));
        if ( Math.abs(clip.w()) <= VSDK.EPSILON ) {
            return null;
        }

        double ndcX = clip.x() / clip.w();
        double ndcY = clip.y() / clip.w();
        double ndcZ = clip.z() / clip.w();
        if ( ndcX < -1.0 || ndcX > 1.0 || ndcY < -1.0 || ndcY > 1.0 ||
             ndcZ < -1.0 || ndcZ > 1.0 ) {
            return null;
        }

        double width = Math.max(1, viewportWidth);
        double height = Math.max(1, viewportHeight);
        double x = ((ndcX + 1.0) * 0.5) * width;
        double y = height - (((ndcY + 1.0) * 0.5) * height);
        double z = (ndcZ + 1.0) * 0.5;
        return new Vector3Dd(x, y, z);
    }

    private static ArrayList<_PolyhedralBoundedSolidVertex> filterVisibleVertices(
        ArrayList<_PolyhedralBoundedSolidVertex> vertices,
        PolyhedralBoundedSolid solid,
        Camera camera)
    {
        ArrayList<_PolyhedralBoundedSolidVertex> visibleVertices =
            new ArrayList<_PolyhedralBoundedSolidVertex>();

        for ( int i = 0; i < vertices.size(); i++ ) {
            _PolyhedralBoundedSolidVertex vertex = vertices.get(i);
            boolean isVisible = isVertexLabelVisible(vertex, solid, camera);
            if ( isVisible ) {
                visibleVertices.add(vertex);
            }
        }
        return visibleVertices;
    }

    private static boolean isVertexLabelVisible(
        _PolyhedralBoundedSolidVertex vertex,
        PolyhedralBoundedSolid solid,
        Camera camera)
    {
        if ( vertex == null || vertex.getPosition() == null || camera == null ) {
            return true;
        }

        Ray visibilityRay = new Ray(camera.getPosition(),
            vertex.getPosition().subtract(camera.getPosition()));
        double vertexRayT = vertex.getPosition().subtract(visibilityRay.getOrigin())
            .dotProduct(visibilityRay.getDirection());
        if ( vertexRayT <= VSDK.EPSILON ) {
            return true;
        }

        PolyhedralBoundedSolidNumericPolicy.ToleranceContext numericContext =
            PolyhedralBoundedSolidNumericPolicy.forSolid(solid);
        Vector3Dd closestPointOnRay = visibilityRay.getOrigin().add(
            visibilityRay.getDirection().multiply(vertexRayT));
        if ( closestPointOnRay.subtract(vertex.getPosition()).length() >=
             numericContext.bigEpsilon() ) {
            return true;
        }

        Ray hit = solid.doIntersectionFirstHit(visibilityRay);
        if ( hit == null ) {
            return true;
        }

        return !(vertexRayT - hit.getT() >= numericContext.bigEpsilon());
    }

    private static Vector3Dd averageProjectedPosition(
        ArrayList<Vector3Dd> projectedVertices)
    {
        double sx = 0.0;
        double sy = 0.0;
        double sz = 0.0;

        for ( int i = 0; i < projectedVertices.size(); i++ ) {
            Vector3Dd p = projectedVertices.get(i);
            sx += p.x();
            sy += p.y();
            sz += p.z();
        }

        double n = projectedVertices.size();
        return new Vector3Dd(sx / n, sy / n, sz / n);
    }

    private static double distanceSquared3D(Vector3Dd a, Vector3Dd b)
    {
        double dx = a.x() - b.x();
        double dy = a.y() - b.y();
        double dz = a.z() - b.z();

        return dx * dx + dy * dy + dz * dz;
    }

    private static double distanceSquared2D(Vector3Dd a, Vector3Dd b)
    {
        double dx = a.x() - b.x();
        double dy = a.y() - b.y();

        return dx * dx + dy * dy;
    }

    private static String buildVertexIdsLabel(
        ArrayList<_PolyhedralBoundedSolidVertex> vertices)
    {
        StringBuilder label = new StringBuilder();

        for ( int i = 0; i < vertices.size(); i++ ) {
            if ( i > 0 ) {
                label.append(", ");
            }
            label.append(vertices.get(i).getId());
        }
        return label.toString();
    }

    private static final class VertexLabelGroup
    {
        private final ArrayList<_PolyhedralBoundedSolidVertex> vertices;
        private final ArrayList<Vector3Dd> projectedPositions;
        private final Vector3Dd projectedPosition;

        private VertexLabelGroup(_PolyhedralBoundedSolidVertex vertex,
                                 Vector3Dd projectedPosition)
        {
            this.vertices = new ArrayList<_PolyhedralBoundedSolidVertex>();
            this.projectedPositions = new ArrayList<Vector3Dd>();
            this.projectedPosition = projectedPosition;
            add(vertex, projectedPosition);
        }

        private void add(_PolyhedralBoundedSolidVertex vertex,
                         Vector3Dd projectedPosition)
        {
            vertices.add(vertex);
            projectedPositions.add(projectedPosition);
        }

        private boolean containsCloseVertex(
            _PolyhedralBoundedSolidVertex vertex,
            Vector3Dd projectedPosition,
            double spatialTolerance)
        {
            double spatialToleranceSquared = spatialTolerance * spatialTolerance;
            double viewportToleranceSquared = VERTEX_LABEL_GROUPING_PIXELS *
                VERTEX_LABEL_GROUPING_PIXELS;

            for ( int i = 0; i < vertices.size(); i++ ) {
                if ( distanceSquared3D(vertices.get(i).getPosition(),
                     vertex.getPosition()) <= spatialToleranceSquared ) {
                    return true;
                }
                if ( distanceSquared2D(projectedPositions.get(i),
                     projectedPosition) <= viewportToleranceSquared ) {
                    return true;
                }
            }
            return false;
        }
    }
}
