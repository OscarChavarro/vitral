package vsdk.toolkit.io.geometry.vrml;

import java.util.ArrayList;
import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.mathCore.linealAlgebra.Vector2Dd;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.Geometry;
import vsdk.toolkit.environment.geometry.curve.PolylineSet;
import vsdk.toolkit.environment.geometry.point.PointCloud;
import vsdk.toolkit.environment.geometry.surface.ElevationGridSurface;
import vsdk.toolkit.environment.geometry.surface.ExtrusionSurface;
import vsdk.toolkit.environment.geometry.surface.PolygonMesh;
import vsdk.toolkit.environment.geometry.surface.QuadMesh;
import vsdk.toolkit.environment.geometry.surface.TriangleMesh;

/**
Converts the geometry nodes of VRML 97 that have no VITRAL primitive to the
VITRAL geometry that keeps them as they are. Package-internal helper of
`WrlSceneImporter`; each method adds to `losses` what it leaves out.

`IndexedFaceSet` (6.23) becomes a mesh, without splitting its faces into
triangles:
- all faces triangles: a `TriangleMesh`;
- all faces quadrilaterals: a `QuadMesh`;
- otherwise a `PolygonMesh`, which also keeps `convex`, `solid` and
`creaseAngle`.

Faces are read from `coordIndex`, ended by -1 (the last one may not be).
`ccw FALSE` reverses them, so VITRAL's faces are always counterclockwise seen
from their front. Faces with fewer than 3 vertices or indexes out of range
are dropped and reported.

Normals, colors and texture coordinates are taken per vertex or per face, as
`normalPerVertex`, `colorPerVertex` and their index fields say. A VITRAL
vertex has one value of each, so a point of the file whose corners have
different values is split in several vertices; the first one keeps the
index of the point and the others are added at the end. Without splits the
mesh has exactly the points of the file, used or not, in their order.

`ElevationGrid` (6.17) becomes an `ElevationGridSurface` and `Extrusion`
(6.18) an `ExtrusionSurface`, with all their fields.

`IndexedLineSet` (6.24) becomes a `PolylineSet` and `PointSet` (6.36) a
`PointCloud`. Their colors are read as the faces' (a polyline takes the
place of a face), splitting points as needed. VRML lines and points have
no thickness; for ray queries they take a pick radius of
`PICK_RADIUS_FRACTION` of the diagonal of their points' bounding box (or
that many units when the points are all at one place).
*/
public class _WrlGeometryNodeImporter {
    /**
    @param lossesRef where to add what the conversion leaves out
    @return the mesh, owned by the caller, or nullptr when the node has no
    valid face
    */
    /// BORROW: `nodeRef`, `lossesRef`: valid during the call.
    /// OWN (return): new object; the caller holds it.
    public static Geometry importFaceSet(WrlNode nodeRef, ArrayList<String> lossesRef)
    {
        /// BORROW: result of `_WrlGeometryNodeImporter.nodeOf`; valid in this method.
        WrlNode coordinateRef = nodeOf(nodeRef, "coord");
        /// BORROW: result of `_WrlGeometryNodeImporter.nodeOf`; valid in this method.
        WrlNode normalRef = nodeOf(nodeRef, "normal");
        /// BORROW: result of `_WrlGeometryNodeImporter.nodeOf`; valid in this method.
        WrlNode colorRef = nodeOf(nodeRef, "color");
        /// BORROW: result of `_WrlGeometryNodeImporter.nodeOf`; valid in this method.
        WrlNode texCoordRef = nodeOf(nodeRef, "texCoord");
        ArrayList<Double> points = numbersOf(coordinateRef, "point");
        ArrayList<Double> normalValues = numbersOf(normalRef, "vector");
        ArrayList<Double> colorValues = numbersOf(colorRef, "color");
        ArrayList<Double> uvValues = numbersOf(texCoordRef, "point");
        ArrayList<Integer> coordIndex = integersOf(nodeRef, "coordIndex");
        ArrayList<Integer> normalIndex = integersOf(nodeRef, "normalIndex");
        ArrayList<Integer> colorIndex = integersOf(nodeRef, "colorIndex");
        ArrayList<Integer> texCoordIndex = integersOf(nodeRef, "texCoordIndex");
        boolean normalPerVertex = nodeRef.getValue("normalPerVertex").getBoolean();
        boolean colorPerVertex = nodeRef.getValue("colorPerVertex").getBoolean();
        boolean ccw = nodeRef.getValue("ccw").getBoolean();
        int pointCount = (int)(points.size() / 3);
        boolean hasNormals = normalRef != null && normalValues.size() >= 3;
        boolean hasColors = colorRef != null && colorValues.size() >= 3;
        boolean hasUvs = texCoordRef != null && uvValues.size() >= 2;

        //- Vertices: the points first, then the splits. Each one has its point and the indexes of its normal,
        //- color and texture coordinates (-1: none)
        ArrayList<Integer> vertexPoints = new ArrayList<Integer>();
        ArrayList<Integer> vertexNormals = new ArrayList<Integer>();
        ArrayList<Integer> vertexColors = new ArrayList<Integer>();
        ArrayList<Integer> vertexUvs = new ArrayList<Integer>();
        ArrayList<Boolean> assigned = new ArrayList<Boolean>();
        ArrayList<ArrayList<Integer> > splits = new ArrayList<ArrayList<Integer> >();
        for ( int i = 0; i < pointCount; i++ ) {
            vertexPoints.add(i);
            vertexNormals.add(-1);
            vertexColors.add(-1);
            vertexUvs.add(-1);
            assigned.add(false);
            splits.add(new ArrayList<Integer>());
        }

        //- Faces ---------------------------------------------------------------
        ArrayList<ArrayList<Integer> > faces = new ArrayList<ArrayList<Integer> >();
        int dropped = 0;
        boolean[] attributeOutOfRange = {false};
        int face = 0;
        int start = 0;
        for ( int i = 0; i <= coordIndex.size(); i++ ) {
            if ( i < coordIndex.size() && coordIndex.get(i) >= 0 ) {
                continue;
            }
            int size = i - start;
            if ( size == 0 && i == coordIndex.size() ) {
                break;
            }
            boolean valid = size >= 3;
            for ( int k = start; valid && k < i; k++ ) {
                valid = coordIndex.get(k) < pointCount;
            }
            if ( !valid ) {
                dropped++;
            } else {
                ArrayList<Integer> ids = new ArrayList<Integer>();
                for ( int k = start; k < i; k++ ) {
                    int point = coordIndex.get(k);
                    int n = hasNormals ? attributeIndex(normalPerVertex, normalIndex, k, point, face,
                        (int)(normalValues.size() / 3), attributeOutOfRange) : -1;
                    int c = hasColors ? attributeIndex(colorPerVertex, colorIndex, k, point, face,
                        (int)(colorValues.size() / 3), attributeOutOfRange) : -1;
                    int t = hasUvs ? attributeIndex(true, texCoordIndex, k, point, face,
                        (int)(uvValues.size() / 2), attributeOutOfRange) : -1;
                    int id = -1;
                    if ( !assigned.get(point) ) {
                        vertexNormals.set(point, n);
                        vertexColors.set(point, c);
                        vertexUvs.set(point, t);
                        assigned.set(point, true);
                        id = point;
                    }
                    for ( int s = -1; id < 0 && s < splits.get(point).size(); s++ ) {
                        int candidate = s < 0 ? point : splits.get(point).get(s);
                        if ( vertexNormals.get(candidate) == n && vertexColors.get(candidate) == c &&
                             vertexUvs.get(candidate) == t ) {
                            id = candidate;
                        }
                    }
                    if ( id < 0 ) {
                        id = (int)vertexPoints.size();
                        vertexPoints.add(point);
                        vertexNormals.add(n);
                        vertexColors.add(c);
                        vertexUvs.add(t);
                        splits.get(point).add(id);
                    }
                    ids.add(id);
                }
                if ( !ccw ) {
                    ArrayList<Integer> reversed = new ArrayList<Integer>();
                    for ( int k = (int)ids.size() - 1; k >= 0; k-- ) {
                        reversed.add(ids.get(k));
                    }
                    ids = reversed;
                }
                faces.add(ids);
            }
            face++;
            start = i + 1;
        }
        if ( dropped > 0 ) {
            lossesRef.add(String.valueOf((long)dropped) +
                " faces with fewer than 3 vertices or indexes out of range are dropped");
        }
        if ( attributeOutOfRange[0] ) {
            lossesRef.add(String.valueOf("normal, color or texture coordinate indexes out of range are ignored"));
        }
        if ( nodeRef.getValue("creaseAngle").getNumber(0) > 0 && !hasNormals ) {
            lossesRef.add(String.valueOf("creaseAngle is not applied: the faces are shaded flat"));
        }
        if ( faces.size() == 0 ) {
            lossesRef.add(String.valueOf("IndexedFaceSet without valid faces is not imported"));
            return null;
        }

        //- Attributes of the vertices -------------------------------------------
        ArrayList<Vector3Dd> positions = new ArrayList<Vector3Dd>();
        ArrayList<Vector3Dd> normals = new ArrayList<Vector3Dd>();
        ArrayList<ColorRgb> colors = new ArrayList<ColorRgb>();
        ArrayList<Vector2Dd> uvs = new ArrayList<Vector2Dd>();
        for ( int v = 0; v < vertexPoints.size(); v++ ) {
            int p = vertexPoints.get(v);
            positions.add(new Vector3Dd(points.get(3 * p), points.get(3 * p + 1), points.get(3 * p + 2)));
            if ( hasNormals ) {
                int n = vertexNormals.get(v);
                normals.add(n < 0 ? new Vector3Dd(0, 0, 0) :
                    new Vector3Dd(normalValues.get(3 * n), normalValues.get(3 * n + 1), normalValues.get(3 * n + 2)));
            }
            if ( hasColors ) {
                int c = vertexColors.get(v);
                colors.add(c < 0 ? new ColorRgb() :
                    new ColorRgb(colorValues.get(3 * c), colorValues.get(3 * c + 1), colorValues.get(3 * c + 2)));
            }
            if ( hasUvs ) {
                int t = vertexUvs.get(v);
                uvs.add(t < 0 ? new Vector2Dd() : new Vector2Dd(uvValues.get(2 * t), uvValues.get(2 * t + 1)));
            }
        }

        boolean triangles = true;
        boolean quads = true;
        for ( int f = 0; f < faces.size(); f++ ) {
            triangles = triangles && faces.get(f).size() == 3;
            quads = quads && faces.get(f).size() == 4;
        }
        int vertexCount = (int)positions.size();
        int faceCount = (int)faces.size();

        if ( triangles ) {
            /// OWN: returned to the caller.
            TriangleMesh mesh = new TriangleMesh();
            mesh.initVertexPositionsArray(vertexCount);
            for ( int v = 0; v < vertexCount; v++ ) {
                mesh.getVertexPositions()[3 * v] = positions.get(v).x();
                mesh.getVertexPositions()[3 * v + 1] = positions.get(v).y();
                mesh.getVertexPositions()[3 * v + 2] = positions.get(v).z();
            }
            mesh.initTriangleArrays(faceCount);
            for ( int f = 0; f < faceCount; f++ ) {
                for ( int k = 0; k < 3; k++ ) {
                    mesh.getTriangleIndexes()[3 * f + k] = faces.get(f).get(k);
                }
            }
            // Face normals; the vertex normals are the file's, or none (flat)
            mesh.calculateNormals();
            if ( !hasNormals ) {
                mesh.detachNormals();
            }
            for ( int v = 0; hasNormals && v < vertexCount; v++ ) {
                mesh.getVertexNormals()[3 * v] = normals.get(v).x();
                mesh.getVertexNormals()[3 * v + 1] = normals.get(v).y();
                mesh.getVertexNormals()[3 * v + 2] = normals.get(v).z();
            }
            if ( hasColors ) {
                mesh.initVertexColorsArray();
                for ( int v = 0; v < vertexCount; v++ ) {
                    mesh.getVertexColors()[3 * v] = colors.get(v).r();
                    mesh.getVertexColors()[3 * v + 1] = colors.get(v).g();
                    mesh.getVertexColors()[3 * v + 2] = colors.get(v).b();
                }
            }
            if ( hasUvs ) {
                mesh.initVertexUvsArray();
                for ( int v = 0; v < vertexCount; v++ ) {
                    mesh.getVertexUvs()[2 * v] = uvs.get(v).x();
                    mesh.getVertexUvs()[2 * v + 1] = uvs.get(v).y();
                }
            }
            return mesh;
        }

        if ( quads ) {
            /// OWN: returned to the caller.
            QuadMesh mesh = new QuadMesh();
            mesh.initVertexPositionsArray(vertexCount);
            for ( int v = 0; v < vertexCount; v++ ) {
                mesh.getVertexPositions()[3 * v] = positions.get(v).x();
                mesh.getVertexPositions()[3 * v + 1] = positions.get(v).y();
                mesh.getVertexPositions()[3 * v + 2] = positions.get(v).z();
            }
            mesh.initQuadArrays(faceCount);
            for ( int f = 0; f < faceCount; f++ ) {
                ArrayList<Integer> q = faces.get(f);
                mesh.setQuadAt(f, q.get(0), q.get(1), q.get(2), q.get(3));
            }
            if ( hasNormals ) {
                mesh.initVertexNormalsArray();
                for ( int v = 0; v < vertexCount; v++ ) {
                    mesh.getVertexNormals()[3 * v] = normals.get(v).x();
                    mesh.getVertexNormals()[3 * v + 1] = normals.get(v).y();
                    mesh.getVertexNormals()[3 * v + 2] = normals.get(v).z();
                }
            }
            if ( hasColors ) {
                mesh.initVertexColorsArray();
                for ( int v = 0; v < vertexCount; v++ ) {
                    mesh.getVertexColors()[3 * v] = colors.get(v).r();
                    mesh.getVertexColors()[3 * v + 1] = colors.get(v).g();
                    mesh.getVertexColors()[3 * v + 2] = colors.get(v).b();
                }
            }
            if ( hasUvs ) {
                mesh.initVertexUvsArray();
                for ( int v = 0; v < vertexCount; v++ ) {
                    mesh.getVertexUvs()[2 * v] = uvs.get(v).x();
                    mesh.getVertexUvs()[2 * v + 1] = uvs.get(v).y();
                }
            }
            return mesh;
        }

        return new PolygonMesh(positions, faces, normals, colors, uvs, nodeRef.getValue("convex").getBoolean(),
            nodeRef.getValue("solid").getBoolean(), nodeRef.getValue("creaseAngle").getNumber(0));
    }

    /**
    @return the surface, owned by the caller, or nullptr when the sizes of
    its fields do not match the grid
    */
    /// BORROW: `nodeRef`, `lossesRef`: valid during the call.
    /// OWN (return): new object; the caller holds it.
    public static Geometry importElevationGrid(WrlNode nodeRef, ArrayList<String> lossesRef)
    {
        /// BORROW: result of `_WrlGeometryNodeImporter.nodeOf`; valid in this method.
        WrlNode texCoordRef = nodeOf(nodeRef, "texCoord");
        ArrayList<Vector3Dd> normals = vectors3Of(nodeOf(nodeRef, "normal"), "vector");
        /// OWN: used only in this method, returned to the caller.
        ElevationGridSurface surface = new ElevationGridSurface(
            (int)nodeRef.getValue("xDimension").getNumber(0), (int)nodeRef.getValue("zDimension").getNumber(0),
            nodeRef.getValue("xSpacing").getNumber(0), nodeRef.getValue("zSpacing").getNumber(0),
            numbersOf(nodeRef, "height"), normals, nodeRef.getValue("normalPerVertex").getBoolean(),
            colorsOf(nodeOf(nodeRef, "color")), nodeRef.getValue("colorPerVertex").getBoolean(),
            texCoordRef == null ? new ArrayList<Vector2Dd>() : vectors2Of(texCoordRef, "point"),
            nodeRef.getValue("ccw").getBoolean(), nodeRef.getValue("solid").getBoolean(),
            nodeRef.getValue("creaseAngle").getNumber(0));
        if ( !surface.isValid() ) {
            lossesRef.add(String.valueOf("ElevationGrid whose height, color, normal or texCoord sizes do not match "
                + "the grid is not imported"));
            return null;
        }
        if ( surface.getCreaseAngle() > 0 && normals.size() == 0 ) {
            lossesRef.add(String.valueOf("creaseAngle is not applied: the faces are shaded flat"));
        }
        return surface;
    }

    /** @return the surface, owned by the caller */
    /// BORROW: `nodeRef`, `lossesRef`: valid during the call.
    /// OWN (return): new object; the caller holds it.
    public static Geometry importExtrusion(WrlNode nodeRef, ArrayList<String> lossesRef)
    {
        ArrayList<Vector3Dd> axes = new ArrayList<Vector3Dd>();
        ArrayList<Double> angles = new ArrayList<Double>();
        WrlFieldValue orientation = nodeRef.getValue("orientation");
        for ( int i = 0; i + 3 < orientation.getNumberCount(); i += 4 ) {
            axes.add(new Vector3Dd(orientation.getNumber(i), orientation.getNumber(i + 1), orientation.getNumber(i + 2)));
            angles.add(orientation.getNumber(i + 3));
        }
        double creaseAngle = nodeRef.getValue("creaseAngle").getNumber(0);
        if ( creaseAngle > 0 ) {
            lossesRef.add(String.valueOf("creaseAngle is not applied: the faces are shaded flat"));
        }
        return new ExtrusionSurface(vectors2Of(nodeRef, "crossSection"), vectors3Of(nodeRef, "spine"),
            vectors2Of(nodeRef, "scale"), axes, angles, nodeRef.getValue("beginCap").getBoolean(),
            nodeRef.getValue("endCap").getBoolean(), nodeRef.getValue("ccw").getBoolean(),
            nodeRef.getValue("convex").getBoolean(), nodeRef.getValue("solid").getBoolean(), creaseAngle);
    }

    /**
    @return the polylines, owned by the caller, or nullptr when the node
    has no valid polyline
    */
    /// BORROW: `nodeRef`, `lossesRef`: valid during the call.
    /// OWN (return): new object; the caller holds it.
    public static Geometry importLineSet(WrlNode nodeRef, ArrayList<String> lossesRef)
    {
        ArrayList<Vector3Dd> points = vectors3Of(nodeOf(nodeRef, "coord"), "point");
        ArrayList<ColorRgb> palette = colorsOf(nodeOf(nodeRef, "color"));
        ArrayList<Integer> coordIndex = integersOf(nodeRef, "coordIndex");
        ArrayList<Integer> colorIndex = integersOf(nodeRef, "colorIndex");
        boolean perVertex = nodeRef.getValue("colorPerVertex").getBoolean();
        boolean hasColors = palette.size() > 0;
        boolean[] outOfRange = {false};
        int dropped = 0;

        // A point takes the color of its first corner; a corner of another
        // color gets a copy of the point
        ArrayList<ColorRgb> colors = new ArrayList<ColorRgb>();
        ArrayList<Integer> colorOf = new ArrayList<Integer>();
        ArrayList<ArrayList<Integer> > copies = new ArrayList<ArrayList<Integer> >();
        for ( int i = 0; i < points.size(); i++ ) {
            colors.add(new ColorRgb(1, 1, 1));
            colorOf.add(-1);
            copies.add(new ArrayList<Integer>());
        }
        ArrayList<ArrayList<Integer> > polylines = new ArrayList<ArrayList<Integer> >();
        ArrayList<ColorRgb> lineColors = new ArrayList<ColorRgb>();
        ArrayList<Integer> current = new ArrayList<Integer>();
        ArrayList<Integer> corners = new ArrayList<Integer>();
        int lineNumber = 0;
        for ( int i = 0; i <= coordIndex.size(); i++ ) {
            int index = i < coordIndex.size() ? coordIndex.get(i) : -1;
            if ( index >= 0 ) {
                current.add(index);
                corners.add((int)i);
                continue;
            }
            if ( current.size() == 0 ) {
                continue;
            }
            boolean valid = current.size() >= 2;
            for ( int j = 0; valid && j < current.size(); j++ ) {
                valid = current.get(j) < points.size();
            }
            if ( !valid ) {
                dropped++;
            } else {
                ArrayList<Integer> line = new ArrayList<Integer>();
                int lineColor = hasColors && !perVertex ?
                    attributeIndex(false, colorIndex, 0, 0, lineNumber, (int)palette.size(), outOfRange) : -1;
                for ( int j = 0; j < current.size(); j++ ) {
                    int point = current.get(j);
                    int color = hasColors && perVertex ? attributeIndex(true, colorIndex, corners.get(j), point,
                        lineNumber, (int)palette.size(), outOfRange) : -1;
                    if ( color < 0 || colorOf.get(point) < 0 || colorOf.get(point) == color ) {
                        if ( color >= 0 && colorOf.get(point) < 0 ) {
                            colorOf.set(point, color);
                            colors.set(point, palette.get(color));
                        }
                        line.add(point);
                        continue;
                    }
                    int copy = -1;
                    for ( int c = 0; c < copies.get(point).size() && copy < 0; c++ ) {
                        int candidate = copies.get(point).get(c);
                        copy = colorOf.get(candidate) == color ? candidate : -1;
                    }
                    if ( copy < 0 ) {
                        copy = (int)points.size();
                        points.add(points.get(point));
                        colors.add(palette.get(color));
                        colorOf.add(color);
                        copies.add(new ArrayList<Integer>());
                        copies.get(point).add(copy);
                    }
                    line.add(copy);
                }
                polylines.add(line);
                lineColors.add(lineColor >= 0 ? palette.get(lineColor) : new ColorRgb(1, 1, 1));
            }
            lineNumber++;
            current.clear();
            corners.clear();
        }

        if ( dropped > 0 ) {
            lossesRef.add(String.valueOf("IndexedLineSet polylines with fewer than 2 points or indexes out of range "
                + "are dropped: ") + String.valueOf((long)dropped));
        }
        if ( outOfRange[0] ) {
            lossesRef.add(String.valueOf("IndexedLineSet colorIndex out of range: those points are white"));
        }
        if ( polylines.size() == 0 ) {
            lossesRef.add(String.valueOf("IndexedLineSet without valid polylines is not imported"));
            return null;
        }
        return new PolylineSet(points, polylines,
            hasColors ? (perVertex ? colors : lineColors) : new ArrayList<ColorRgb>(), perVertex,
            pickRadius(points));
    }

    /**
    @return the points, owned by the caller, or nullptr when the node has
    no points
    */
    /// BORROW: `nodeRef`, `lossesRef`: valid during the call.
    /// OWN (return): new object; the caller holds it.
    public static Geometry importPointSet(WrlNode nodeRef, ArrayList<String> lossesRef)
    {
        ArrayList<Vector3Dd> points = vectors3Of(nodeOf(nodeRef, "coord"), "point");
        ArrayList<ColorRgb> colors = colorsOf(nodeOf(nodeRef, "color"));
        if ( points.size() == 0 ) {
            lossesRef.add(String.valueOf("PointSet without points is not imported"));
            return null;
        }
        if ( colors.size() > 0 && colors.size() < points.size() ) {
            lossesRef.add(String.valueOf("PointSet with fewer colors than points: its colors are left out"));
            colors.clear();
        }
        while ( colors.size() > points.size() ) {
            colors.remove(colors.size() - 1);
        }
        return new PointCloud(points, colors, pickRadius(points));
    }

    private static final double PICK_RADIUS_FRACTION = 1.0 / 200.0;

    /** Pick radius for points with no size (see the class). */
    private static double pickRadius(ArrayList<Vector3Dd> points)
    {
        if ( points.size() == 0 ) {
            return PICK_RADIUS_FRACTION;
        }
        Vector3Dd low = points.get(0);
        Vector3Dd high = points.get(0);
        for ( int i = 1; i < points.size(); i++ ) {
            Vector3Dd v = points.get(i);
            low = new Vector3Dd(Math.min(low.x(), v.x()), Math.min(low.y(), v.y()),
                Math.min(low.z(), v.z()));
            high = new Vector3Dd(Math.max(high.x(), v.x()), Math.max(high.y(), v.y()),
                Math.max(high.z(), v.z()));
        }
        double diagonal = high.subtract(low).length();
        return diagonal > 0 && Double.isFinite(diagonal) ? PICK_RADIUS_FRACTION * diagonal :
            PICK_RADIUS_FRACTION;
    }

    /// BORROW: `nodeRef`: valid during the call.
    /// ARENA (return): node of the document tables; released with its `WrlDocument`; may be null.
    private static WrlNode nodeOf(WrlNode nodeRef, String field)
    {
        WrlFieldValue value = nodeRef.getValue(field);
        return value.getNodeCount() > 0 ? value.getNode(0) : null;
    }

    /**
    Index of the attribute of a corner: from `indexes` when it is not empty,
    else the point (per vertex) or the face (per face) of the corner.
    @return -1 when it is out of [0, `count`)
    */
    /// BORROW: `outOfRangeRef`: valid during the call.
    private static int attributeIndex(boolean perVertex, ArrayList<Integer> indexes, int corner, int point, int face, int count, boolean[] outOfRangeRef)
    {
        int index;
        if ( perVertex ) {
            index = indexes.size() > 0 ? (corner < indexes.size() ? indexes.get(corner) : -1) : point;
        } else {
            index = indexes.size() > 0 ? (face < indexes.size() ? indexes.get(face) : -1) : face;
        }
        if ( index < 0 || index >= count ) {
            outOfRangeRef[0] = true;
            return -1;
        }
        return index;
    }

    /// BORROW: `nodeRef`: valid during the call.
    private static ArrayList<Integer> integersOf(WrlNode nodeRef, String field)
    {
        ArrayList<Integer> result = new ArrayList<Integer>();
        if ( nodeRef == null ) {
            return result;
        }
        WrlFieldValue value = nodeRef.getValue(field);
        for ( int i = 0; i < value.getNumberCount(); i++ ) {
            result.add((int)value.getNumber(i));
        }
        return result;
    }

    /// BORROW: `nodeRef`: valid during the call.
    private static ArrayList<Vector2Dd> vectors2Of(WrlNode nodeRef, String field)
    {
        ArrayList<Vector2Dd> result = new ArrayList<Vector2Dd>();
        WrlFieldValue value = nodeRef.getValue(field);
        for ( int i = 0; i + 1 < value.getNumberCount(); i += 2 ) {
            result.add(new Vector2Dd(value.getNumber(i), value.getNumber(i + 1)));
        }
        return result;
    }

    /// BORROW: `nodeRef`: valid during the call.
    private static ArrayList<Vector3Dd> vectors3Of(WrlNode nodeRef, String field)
    {
        ArrayList<Vector3Dd> result = new ArrayList<Vector3Dd>();
        if ( nodeRef == null ) {
            return result;
        }
        WrlFieldValue value = nodeRef.getValue(field);
        for ( int i = 0; i + 2 < value.getNumberCount(); i += 3 ) {
            result.add(new Vector3Dd(value.getNumber(i), value.getNumber(i + 1), value.getNumber(i + 2)));
        }
        return result;
    }

    /// BORROW: `nodeRef`: valid during the call.
    private static ArrayList<ColorRgb> colorsOf(WrlNode nodeRef)
    {
        ArrayList<ColorRgb> result = new ArrayList<ColorRgb>();
        ArrayList<Vector3Dd> values = vectors3Of(nodeRef, "color");
        for ( int i = 0; i < values.size(); i++ ) {
            result.add(new ColorRgb(values.get(i).x(), values.get(i).y(), values.get(i).z()));
        }
        return result;
    }

    /// BORROW: `nodeRef`: valid during the call.
    private static ArrayList<Double> numbersOf(WrlNode nodeRef, String field)
    {
        ArrayList<Double> result = new ArrayList<Double>();
        if ( nodeRef == null ) {
            return result;
        }
        WrlFieldValue value = nodeRef.getValue(field);
        for ( int i = 0; i < value.getNumberCount(); i++ ) {
            result.add(value.getNumber(i));
        }
        return result;
    }
}
