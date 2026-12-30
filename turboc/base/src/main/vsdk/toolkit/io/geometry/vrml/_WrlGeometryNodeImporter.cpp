#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/Double.h"
#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector2Dd.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/curve/PolylineSet.h"
#include "vsdk/toolkit/environment/geometry/point/PointCloud.h"
#include "vsdk/toolkit/environment/geometry/surface/ElevationGridSurface.h"
#include "vsdk/toolkit/environment/geometry/surface/ExtrusionSurface.h"
#include "vsdk/toolkit/environment/geometry/surface/PolygonMesh.h"
#include "vsdk/toolkit/environment/geometry/surface/QuadMesh.h"
#include "vsdk/toolkit/environment/geometry/surface/TriangleMesh.h"
#include "vsdk/toolkit/io/geometry/vrml/WrlNode.h"
#include "vsdk/toolkit/io/geometry/vrml/_WrlGeometryNodeImporter.h"

/// BORROW: `nodeRef`, `fieldRef`: valid during the call; never deleted here.
static ArrayList<int>
integersOf(const WrlNode *nodeRef, const char *fieldRef)
{
    ArrayList<int> result;
    if ( nodeRef == NULL ) {
        return result;
    }
    WrlFieldValue value = nodeRef->getValue(fieldRef);
    for ( int i = 0; i < value.getNumberCount(); i++ ) {
        result.add((int)value.getNumber(i));
    }
    return result;
}

/// BORROW: `nodeRef`, `fieldRef`: valid during the call; never deleted here.
static ArrayList<Vector2Dd>
vectors2Of(const WrlNode *nodeRef, const char *fieldRef)
{
    ArrayList<Vector2Dd> result;
    WrlFieldValue value = nodeRef->getValue(fieldRef);
    for ( int i = 0; i + 1 < value.getNumberCount(); i += 2 ) {
        result.add(Vector2Dd(value.getNumber(i), value.getNumber(i + 1)));
    }
    return result;
}

/// BORROW: `nodeRef`, `fieldRef`: valid during the call; never deleted here.
static ArrayList<Vector3Dd>
vectors3Of(const WrlNode *nodeRef, const char *fieldRef)
{
    ArrayList<Vector3Dd> result;
    if ( nodeRef == NULL ) {
        return result;
    }
    WrlFieldValue value = nodeRef->getValue(fieldRef);
    for ( int i = 0; i + 2 < value.getNumberCount(); i += 3 ) {
        result.add(Vector3Dd(value.getNumber(i), value.getNumber(i + 1), value.getNumber(i + 2)));
    }
    return result;
}

/// BORROW: `nodeRef`: valid during the call; never deleted here.
static ArrayList<ColorRgb>
colorsOf(const WrlNode *nodeRef)
{
    ArrayList<ColorRgb> result;
    ArrayList<Vector3Dd> values = vectors3Of(nodeRef, "color");
    for ( long i = 0; i < values.size(); i++ ) {
        result.add(ColorRgb(values.get(i).x(), values.get(i).y(), values.get(i).z()));
    }
    return result;
}

/// BORROW: `nodeRef`, `fieldRef`: valid during the call; never deleted here.
static ArrayList<double>
numbersOf(const WrlNode *nodeRef, const char *fieldRef)
{
    ArrayList<double> result;
    if ( nodeRef == NULL ) {
        return result;
    }
    WrlFieldValue value = nodeRef->getValue(fieldRef);
    for ( int i = 0; i < value.getNumberCount(); i++ ) {
        result.add(value.getNumber(i));
    }
    return result;
}


const double _WrlGeometryNodeImporter::PICK_RADIUS_FRACTION = 1.0 / 200.0;

double
_WrlGeometryNodeImporter::pickRadius(const ArrayList<Vector3Dd> &points)
{
    if ( points.size() == 0 ) {
        return PICK_RADIUS_FRACTION;
    }
    Vector3Dd low = points.get(0);
    Vector3Dd high = points.get(0);
    for ( long i = 1; i < points.size(); i++ ) {
        const Vector3Dd &v = points.get(i);
        low = Vector3Dd(Math::min(low.x(), v.x()), Math::min(low.y(), v.y()),
            Math::min(low.z(), v.z()));
        high = Vector3Dd(Math::max(high.x(), v.x()), Math::max(high.y(), v.y()),
            Math::max(high.z(), v.z()));
    }
    double diagonal = high.subtract(low).length();
    return diagonal > 0 && Double::isFinite(diagonal) ? PICK_RADIUS_FRACTION * diagonal :
        PICK_RADIUS_FRACTION;
}

const WrlNode *
_WrlGeometryNodeImporter::nodeOf(const WrlNode *nodeRef, const char *fieldRef)
{
    WrlFieldValue value = nodeRef->getValue(fieldRef);
    return value.getNodeCount() > 0 ? value.getNode(0) : NULL;
}

int
_WrlGeometryNodeImporter::attributeIndex(BOOLEAN perVertex, const ArrayList<int> &indexes, int corner,
    int point, int face, int count, BOOLEAN *outOfRangeRef)
{
    int index;
    if ( perVertex ) {
        index = indexes.size() > 0 ? (corner < indexes.size() ? indexes.get(corner) : -1) : point;
    } else {
        index = indexes.size() > 0 ? (face < indexes.size() ? indexes.get(face) : -1) : face;
    }
    if ( index < 0 || index >= count ) {
        *outOfRangeRef = TRUE;
        return -1;
    }
    return index;
}

Geometry *
_WrlGeometryNodeImporter::importFaceSet(const WrlNode *nodeRef, ArrayList<String> *lossesRef)
{
    /// BORROW: result of `_WrlGeometryNodeImporter::nodeOf`; valid in this function; never deleted
    /// here.
    const WrlNode *coordinateRef = nodeOf(nodeRef, "coord");
    /// BORROW: result of `_WrlGeometryNodeImporter::nodeOf`; valid in this function; never deleted
    /// here.
    const WrlNode *normalRef = nodeOf(nodeRef, "normal");
    /// BORROW: result of `_WrlGeometryNodeImporter::nodeOf`; valid in this function; never deleted
    /// here.
    const WrlNode *colorRef = nodeOf(nodeRef, "color");
    /// BORROW: result of `_WrlGeometryNodeImporter::nodeOf`; valid in this function; never deleted
    /// here.
    const WrlNode *texCoordRef = nodeOf(nodeRef, "texCoord");
    ArrayList<double> points = numbersOf(coordinateRef, "point");
    ArrayList<double> normalValues = numbersOf(normalRef, "vector");
    ArrayList<double> colorValues = numbersOf(colorRef, "color");
    ArrayList<double> uvValues = numbersOf(texCoordRef, "point");
    ArrayList<int> coordIndex = integersOf(nodeRef, "coordIndex");
    ArrayList<int> normalIndex = integersOf(nodeRef, "normalIndex");
    ArrayList<int> colorIndex = integersOf(nodeRef, "colorIndex");
    ArrayList<int> texCoordIndex = integersOf(nodeRef, "texCoordIndex");
    BOOLEAN normalPerVertex = nodeRef->getValue("normalPerVertex").getBoolean();
    BOOLEAN colorPerVertex = nodeRef->getValue("colorPerVertex").getBoolean();
    BOOLEAN ccw = nodeRef->getValue("ccw").getBoolean();
    int pointCount = (int)(points.size() / 3);
    BOOLEAN hasNormals = normalRef != NULL && normalValues.size() >= 3;
    BOOLEAN hasColors = colorRef != NULL && colorValues.size() >= 3;
    BOOLEAN hasUvs = texCoordRef != NULL && uvValues.size() >= 2;

    //- Vertices: the points first, then the splits. Each one has its point and the indexes of its normal,
    //- color and texture coordinates (-1: none)
    ArrayList<int> vertexPoints;
    ArrayList<int> vertexNormals;
    ArrayList<int> vertexColors;
    ArrayList<int> vertexUvs;
    ArrayList<BOOLEAN> assigned;
    ArrayList<ArrayList<int> > splits;
    int i;
    for ( i = 0; i < pointCount; i++ ) {
        vertexPoints.add(i);
        vertexNormals.add(-1);
        vertexColors.add(-1);
        vertexUvs.add(-1);
        assigned.add(FALSE);
        splits.add(ArrayList<int>());
    }

    //- Faces ---------------------------------------------------------------
    ArrayList<ArrayList<int> > faces;
    int dropped = 0;
    BOOLEAN attributeOutOfRange = FALSE;
    int face = 0;
    int start = 0;
    for ( i = 0; i <= coordIndex.size(); i++ ) {
        if ( i < coordIndex.size() && coordIndex.get(i) >= 0 ) {
            continue;
        }
        int size = i - start;
        if ( size == 0 && i == coordIndex.size() ) {
            break;
        }
        BOOLEAN valid = size >= 3;
        for ( int k = start; valid && k < i; k++ ) {
            valid = coordIndex.get(k) < pointCount;
        }
        if ( !valid ) {
            dropped++;
        } else {
            ArrayList<int> ids;
            for ( int k = start; k < i; k++ ) {
                int point = coordIndex.get(k);
                int n = hasNormals ? attributeIndex(normalPerVertex, normalIndex, k, point, face,
                    (int)(normalValues.size() / 3), &attributeOutOfRange) : -1;
                int c = hasColors ? attributeIndex(colorPerVertex, colorIndex, k, point, face,
                    (int)(colorValues.size() / 3), &attributeOutOfRange) : -1;
                int t = hasUvs ? attributeIndex(TRUE, texCoordIndex, k, point, face,
                    (int)(uvValues.size() / 2), &attributeOutOfRange) : -1;
                int id = -1;
                if ( !assigned.get(point) ) {
                    vertexNormals.set(point, n);
                    vertexColors.set(point, c);
                    vertexUvs.set(point, t);
                    assigned.set(point, TRUE);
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
                ArrayList<int> reversed;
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
        lossesRef->add(String::valueOf((long)dropped) +
            " faces with fewer than 3 vertices or indexes out of range are dropped");
    }
    if ( attributeOutOfRange ) {
        lossesRef->add(String("normal, color or texture coordinate indexes out of range are ignored"));
    }
    if ( nodeRef->getValue("creaseAngle").getNumber(0) > 0 && !hasNormals ) {
        lossesRef->add(String("creaseAngle is not applied: the faces are shaded flat"));
    }
    if ( faces.size() == 0 ) {
        lossesRef->add(String("IndexedFaceSet without valid faces is not imported"));
        return NULL;
    }

    //- Attributes of the vertices -------------------------------------------
    ArrayList<Vector3Dd> positions;
    ArrayList<Vector3Dd> normals;
    ArrayList<ColorRgb> colors;
    ArrayList<Vector2Dd> uvs;
    for ( long v = 0; v < vertexPoints.size(); v++ ) {
        int p = vertexPoints.get(v);
        positions.add(Vector3Dd(points.get(3 * p), points.get(3 * p + 1), points.get(3 * p + 2)));
        if ( hasNormals ) {
            int n = vertexNormals.get(v);
            normals.add(n < 0 ? Vector3Dd(0, 0, 0) :
                Vector3Dd(normalValues.get(3 * n), normalValues.get(3 * n + 1), normalValues.get(3 * n + 2)));
        }
        if ( hasColors ) {
            int c = vertexColors.get(v);
            if ( c < 0 ) {
                colors.add(ColorRgb());
            } else {
                colors.add(ColorRgb(colorValues.get(3 * c), colorValues.get(3 * c + 1), colorValues.get(3 * c + 2)));
            }
        }
        if ( hasUvs ) {
            int t = vertexUvs.get(v);
            if ( t < 0 ) {
                uvs.add(Vector2Dd());
            } else {
                uvs.add(Vector2Dd(uvValues.get(2 * t), uvValues.get(2 * t + 1)));
            }
        }
    }

    BOOLEAN triangles = TRUE;
    BOOLEAN quads = TRUE;
    for ( long f = 0; f < faces.size(); f++ ) {
        triangles = triangles && faces.get(f).size() == 3;
        quads = quads && faces.get(f).size() == 4;
    }
    int vertexCount = (int)positions.size();
    int faceCount = (int)faces.size();

    if ( triangles ) {
        /// OWN: returned to the caller.
        TriangleMesh *mesh = new TriangleMesh();
        mesh->initVertexPositionsArray(vertexCount);
        int v;
        for ( v = 0; v < vertexCount; v++ ) {
            mesh->getVertexPositions().set(3 * v, positions.get(v).x());
            mesh->getVertexPositions().set(3 * v + 1, positions.get(v).y());
            mesh->getVertexPositions().set(3 * v + 2, positions.get(v).z());
        }
        mesh->initTriangleArrays(faceCount);
        for ( int f = 0; f < faceCount; f++ ) {
            for ( int k = 0; k < 3; k++ ) {
                mesh->getTriangleIndexes().set(3 * f + k, faces.get(f).get(k));
            }
        }
        // Face normals; the vertex normals are the file's, or none (flat)
        mesh->calculateNormals();
        if ( !hasNormals ) {
            mesh->detachNormals();
        }
        for ( v = 0; hasNormals && v < vertexCount; v++ ) {
            mesh->getVertexNormals().set(3 * v, normals.get(v).x());
            mesh->getVertexNormals().set(3 * v + 1, normals.get(v).y());
            mesh->getVertexNormals().set(3 * v + 2, normals.get(v).z());
        }
        if ( hasColors ) {
            mesh->initVertexColorsArray();
            for ( int v = 0; v < vertexCount; v++ ) {
                mesh->getVertexColors().set(3 * v, colors.get(v).r());
                mesh->getVertexColors().set(3 * v + 1, colors.get(v).g());
                mesh->getVertexColors().set(3 * v + 2, colors.get(v).b());
            }
        }
        if ( hasUvs ) {
            mesh->initVertexUvsArray();
            for ( int v = 0; v < vertexCount; v++ ) {
                mesh->getVertexUvs().set(2 * v, uvs.get(v).x());
                mesh->getVertexUvs().set(2 * v + 1, uvs.get(v).y());
            }
        }
        return mesh;
    }

    if ( quads ) {
        /// OWN: returned to the caller.
        QuadMesh *mesh = new QuadMesh();
        mesh->initVertexPositionsArray(vertexCount);
        for ( int v = 0; v < vertexCount; v++ ) {
            mesh->getVertexPositions().set(3 * v, positions.get(v).x());
            mesh->getVertexPositions().set(3 * v + 1, positions.get(v).y());
            mesh->getVertexPositions().set(3 * v + 2, positions.get(v).z());
        }
        mesh->initQuadArrays(faceCount);
        for ( int f = 0; f < faceCount; f++ ) {
            const ArrayList<int> &q = faces.get(f);
            mesh->setQuadAt(f, q.get(0), q.get(1), q.get(2), q.get(3));
        }
        if ( hasNormals ) {
            mesh->initVertexNormalsArray();
            for ( int v = 0; v < vertexCount; v++ ) {
                mesh->getVertexNormals().set(3 * v, normals.get(v).x());
                mesh->getVertexNormals().set(3 * v + 1, normals.get(v).y());
                mesh->getVertexNormals().set(3 * v + 2, normals.get(v).z());
            }
        }
        if ( hasColors ) {
            mesh->initVertexColorsArray();
            for ( int v = 0; v < vertexCount; v++ ) {
                mesh->getVertexColors().set(3 * v, colors.get(v).r());
                mesh->getVertexColors().set(3 * v + 1, colors.get(v).g());
                mesh->getVertexColors().set(3 * v + 2, colors.get(v).b());
            }
        }
        if ( hasUvs ) {
            mesh->getVertexUvs().clear();
            for ( int v = 0; v < vertexCount; v++ ) {
                mesh->getVertexUvs().add(uvs.get(v).x());
                mesh->getVertexUvs().add(uvs.get(v).y());
            }
        }
        return mesh;
    }

    return new PolygonMesh(positions, faces, normals, colors, uvs, nodeRef->getValue("convex").getBoolean(),
        nodeRef->getValue("solid").getBoolean(), nodeRef->getValue("creaseAngle").getNumber(0));
}

Geometry *
_WrlGeometryNodeImporter::importElevationGrid(const WrlNode *nodeRef, ArrayList<String> *lossesRef)
{
    /// BORROW: result of `_WrlGeometryNodeImporter::nodeOf`; valid in this function; never deleted
    /// here.
    const WrlNode *texCoordRef = nodeOf(nodeRef, "texCoord");
    ArrayList<Vector3Dd> normals = vectors3Of(nodeOf(nodeRef, "normal"), "vector");
    /// OWN: deleted in this function, returned to the caller.
    ElevationGridSurface *surface = new ElevationGridSurface(
        (int)nodeRef->getValue("xDimension").getNumber(0), (int)nodeRef->getValue("zDimension").getNumber(0),
        nodeRef->getValue("xSpacing").getNumber(0), nodeRef->getValue("zSpacing").getNumber(0),
        numbersOf(nodeRef, "height"), normals, nodeRef->getValue("normalPerVertex").getBoolean(),
        colorsOf(nodeOf(nodeRef, "color")), nodeRef->getValue("colorPerVertex").getBoolean(),
        texCoordRef == NULL ? ArrayList<Vector2Dd>() : vectors2Of(texCoordRef, "point"),
        nodeRef->getValue("ccw").getBoolean(), nodeRef->getValue("solid").getBoolean(),
        nodeRef->getValue("creaseAngle").getNumber(0));
    if ( !surface->isValid() ) {
        lossesRef->add(String("ElevationGrid whose height, color, normal or texCoord sizes do not match "
            "the grid is not imported"));
        delete surface;
        return NULL;
    }
    if ( surface->getCreaseAngle() > 0 && normals.size() == 0 ) {
        lossesRef->add(String("creaseAngle is not applied: the faces are shaded flat"));
    }
    return surface;
}

Geometry *
_WrlGeometryNodeImporter::importExtrusion(const WrlNode *nodeRef, ArrayList<String> *lossesRef)
{
    ArrayList<Vector3Dd> axes;
    ArrayList<double> angles;
    WrlFieldValue orientation = nodeRef->getValue("orientation");
    for ( int i = 0; i + 3 < orientation.getNumberCount(); i += 4 ) {
        axes.add(Vector3Dd(orientation.getNumber(i), orientation.getNumber(i + 1), orientation.getNumber(i + 2)));
        angles.add(orientation.getNumber(i + 3));
    }
    double creaseAngle = nodeRef->getValue("creaseAngle").getNumber(0);
    if ( creaseAngle > 0 ) {
        lossesRef->add(String("creaseAngle is not applied: the faces are shaded flat"));
    }
    return new ExtrusionSurface(vectors2Of(nodeRef, "crossSection"), vectors3Of(nodeRef, "spine"),
        vectors2Of(nodeRef, "scale"), axes, angles, nodeRef->getValue("beginCap").getBoolean(),
        nodeRef->getValue("endCap").getBoolean(), nodeRef->getValue("ccw").getBoolean(),
        nodeRef->getValue("convex").getBoolean(), nodeRef->getValue("solid").getBoolean(), creaseAngle);
}

Geometry *
_WrlGeometryNodeImporter::importLineSet(const WrlNode *nodeRef, ArrayList<String> *lossesRef)
{
    ArrayList<Vector3Dd> points = vectors3Of(nodeOf(nodeRef, "coord"), "point");
    ArrayList<ColorRgb> palette = colorsOf(nodeOf(nodeRef, "color"));
    ArrayList<int> coordIndex = integersOf(nodeRef, "coordIndex");
    ArrayList<int> colorIndex = integersOf(nodeRef, "colorIndex");
    BOOLEAN perVertex = nodeRef->getValue("colorPerVertex").getBoolean();
    BOOLEAN hasColors = palette.size() > 0;
    BOOLEAN outOfRange = FALSE;
    int dropped = 0;

    // A point takes the color of its first corner; a corner of another
    // color gets a copy of the point
    ArrayList<ColorRgb> colors;
    ArrayList<int> colorOf;
    ArrayList<ArrayList<int> > copies;
    long i;
    for ( i = 0; i < points.size(); i++ ) {
        colors.add(ColorRgb(1, 1, 1));
        colorOf.add(-1);
        copies.add(ArrayList<int>());
    }
    ArrayList<ArrayList<int> > polylines;
    ArrayList<ColorRgb> lineColors;
    ArrayList<int> current;
    ArrayList<int> corners;
    int lineNumber = 0;
    for ( i = 0; i <= coordIndex.size(); i++ ) {
        int index = i < coordIndex.size() ? coordIndex.get(i) : -1;
        if ( index >= 0 ) {
            current.add(index);
            corners.add((int)i);
            continue;
        }
        if ( current.size() == 0 ) {
            continue;
        }
        BOOLEAN valid = current.size() >= 2;
        for ( long j = 0; valid && j < current.size(); j++ ) {
            valid = current.get(j) < points.size();
        }
        if ( !valid ) {
            dropped++;
        } else {
            ArrayList<int> line;
            int lineColor = hasColors && !perVertex ?
                attributeIndex(FALSE, colorIndex, 0, 0, lineNumber, (int)palette.size(), &outOfRange) : -1;
            for ( long j = 0; j < current.size(); j++ ) {
                int point = current.get(j);
                int color = hasColors && perVertex ? attributeIndex(TRUE, colorIndex, corners.get(j), point,
                    lineNumber, (int)palette.size(), &outOfRange) : -1;
                if ( color < 0 || colorOf.get(point) < 0 || colorOf.get(point) == color ) {
                    if ( color >= 0 && colorOf.get(point) < 0 ) {
                        colorOf.set(point, color);
                        colors.set(point, palette.get(color));
                    }
                    line.add(point);
                    continue;
                }
                int copy = -1;
                for ( long c = 0; c < copies.get(point).size() && copy < 0; c++ ) {
                    int candidate = copies.get(point).get(c);
                    copy = colorOf.get(candidate) == color ? candidate : -1;
                }
                if ( copy < 0 ) {
                    copy = (int)points.size();
                    points.add(points.get(point));
                    colors.add(palette.get(color));
                    colorOf.add(color);
                    copies.add(ArrayList<int>());
                    copies.get(point).add(copy);
                }
                line.add(copy);
            }
            polylines.add(line);
            lineColors.add(lineColor >= 0 ? palette.get(lineColor) : ColorRgb(1, 1, 1));
        }
        lineNumber++;
        current.clear();
        corners.clear();
    }

    if ( dropped > 0 ) {
        lossesRef->add(String("IndexedLineSet polylines with fewer than 2 points or indexes out of range "
            "are dropped: ") + String::valueOf((long)dropped));
    }
    if ( outOfRange ) {
        lossesRef->add(String("IndexedLineSet colorIndex out of range: those points are white"));
    }
    if ( polylines.size() == 0 ) {
        lossesRef->add(String("IndexedLineSet without valid polylines is not imported"));
        return NULL;
    }
    return new PolylineSet(points, polylines,
        hasColors ? (perVertex ? colors : lineColors) : ArrayList<ColorRgb>(), perVertex,
        pickRadius(points));
}

Geometry *
_WrlGeometryNodeImporter::importPointSet(const WrlNode *nodeRef, ArrayList<String> *lossesRef)
{
    ArrayList<Vector3Dd> points = vectors3Of(nodeOf(nodeRef, "coord"), "point");
    ArrayList<ColorRgb> colors = colorsOf(nodeOf(nodeRef, "color"));
    if ( points.size() == 0 ) {
        lossesRef->add(String("PointSet without points is not imported"));
        return NULL;
    }
    if ( colors.size() > 0 && colors.size() < points.size() ) {
        lossesRef->add(String("PointSet with fewer colors than points: its colors are left out"));
        colors.clear();
    }
    while ( colors.size() > points.size() ) {
        colors.remove(colors.size() - 1);
    }
    return new PointCloud(points, colors, pickRadius(points));
}
