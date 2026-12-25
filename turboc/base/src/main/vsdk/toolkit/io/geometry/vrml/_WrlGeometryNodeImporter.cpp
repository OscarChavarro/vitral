#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/Double.h"
#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector2Dd.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/curve/PolylineSet.h"
#include "vsdk/toolkit/environment/geometry/point/PointCloud.h"
#include "vsdk/toolkit/environment/geometry/surface/ElevationGridSurface.h"
#include "vsdk/toolkit/environment/geometry/surface/ExtrusionSurface.h"
#include "vsdk/toolkit/environment/geometry/surface/PolygonMesh.h"
#include "vsdk/toolkit/environment/geometry/surface/QuadMesh.h"
#include "vsdk/toolkit/environment/geometry/surface/TriangleMesh.h"
#include "vsdk/toolkit/io/geometry/vrml/WrlNode.h"
#include "vsdk/toolkit/io/geometry/vrml/_WrlGeometryNodeImporter.h"

static ArrayList<int>
integersOf(const WrlNode *node, const char *field)
{
    ArrayList<int> result;
    if ( node == NULL ) {
        return result;
    }
    WrlFieldValue value = node->getValue(field);
    for ( int i = 0; i < value.getNumberCount(); i++ ) {
        result.add((int)value.getNumber(i));
    }
    return result;
}

static ArrayList<Vector2Dd>
vectors2Of(const WrlNode *node, const char *field)
{
    ArrayList<Vector2Dd> result;
    WrlFieldValue value = node->getValue(field);
    for ( int i = 0; i + 1 < value.getNumberCount(); i += 2 ) {
        result.add(Vector2Dd(value.getNumber(i), value.getNumber(i + 1)));
    }
    return result;
}

static ArrayList<Vector3Dd>
vectors3Of(const WrlNode *node, const char *field)
{
    ArrayList<Vector3Dd> result;
    if ( node == NULL ) {
        return result;
    }
    WrlFieldValue value = node->getValue(field);
    for ( int i = 0; i + 2 < value.getNumberCount(); i += 3 ) {
        result.add(Vector3Dd(value.getNumber(i), value.getNumber(i + 1), value.getNumber(i + 2)));
    }
    return result;
}

static ArrayList<ColorRgb>
colorsOf(const WrlNode *node)
{
    ArrayList<ColorRgb> result;
    ArrayList<Vector3Dd> values = vectors3Of(node, "color");
    for ( long i = 0; i < values.size(); i++ ) {
        result.add(ColorRgb(values.get(i).x(), values.get(i).y(), values.get(i).z()));
    }
    return result;
}

static ArrayList<double>
numbersOf(const WrlNode *node, const char *field)
{
    ArrayList<double> result;
    if ( node == NULL ) {
        return result;
    }
    WrlFieldValue value = node->getValue(field);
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
_WrlGeometryNodeImporter::nodeOf(const WrlNode *node, const char *field)
{
    WrlFieldValue value = node->getValue(field);
    return value.getNodeCount() > 0 ? value.getNode(0) : NULL;
}

int
_WrlGeometryNodeImporter::attributeIndex(BOOLEAN perVertex, const ArrayList<int> &indexes, int corner,
    int point, int face, int count, BOOLEAN *outOfRange)
{
    int index;
    if ( perVertex ) {
        index = indexes.size() > 0 ? (corner < indexes.size() ? indexes.get(corner) : -1) : point;
    } else {
        index = indexes.size() > 0 ? (face < indexes.size() ? indexes.get(face) : -1) : face;
    }
    if ( index < 0 || index >= count ) {
        *outOfRange = TRUE;
        return -1;
    }
    return index;
}

Geometry *
_WrlGeometryNodeImporter::importFaceSet(const WrlNode *node, ArrayList<String> *losses)
{
    const WrlNode *coordinate = nodeOf(node, "coord");
    const WrlNode *normal = nodeOf(node, "normal");
    const WrlNode *color = nodeOf(node, "color");
    const WrlNode *texCoord = nodeOf(node, "texCoord");
    ArrayList<double> points = numbersOf(coordinate, "point");
    ArrayList<double> normalValues = numbersOf(normal, "vector");
    ArrayList<double> colorValues = numbersOf(color, "color");
    ArrayList<double> uvValues = numbersOf(texCoord, "point");
    ArrayList<int> coordIndex = integersOf(node, "coordIndex");
    ArrayList<int> normalIndex = integersOf(node, "normalIndex");
    ArrayList<int> colorIndex = integersOf(node, "colorIndex");
    ArrayList<int> texCoordIndex = integersOf(node, "texCoordIndex");
    BOOLEAN normalPerVertex = node->getValue("normalPerVertex").getBoolean();
    BOOLEAN colorPerVertex = node->getValue("colorPerVertex").getBoolean();
    BOOLEAN ccw = node->getValue("ccw").getBoolean();
    int pointCount = (int)(points.size() / 3);
    BOOLEAN hasNormals = normal != NULL && normalValues.size() >= 3;
    BOOLEAN hasColors = color != NULL && colorValues.size() >= 3;
    BOOLEAN hasUvs = texCoord != NULL && uvValues.size() >= 2;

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
        losses->add(String::valueOf((long)dropped) +
            " faces with fewer than 3 vertices or indexes out of range are dropped");
    }
    if ( attributeOutOfRange ) {
        losses->add(String("normal, color or texture coordinate indexes out of range are ignored"));
    }
    if ( node->getValue("creaseAngle").getNumber(0) > 0 && !hasNormals ) {
        losses->add(String("creaseAngle is not applied: the faces are shaded flat"));
    }
    if ( faces.size() == 0 ) {
        losses->add(String("IndexedFaceSet without valid faces is not imported"));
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

    return new PolygonMesh(positions, faces, normals, colors, uvs, node->getValue("convex").getBoolean(),
        node->getValue("solid").getBoolean(), node->getValue("creaseAngle").getNumber(0));
}

Geometry *
_WrlGeometryNodeImporter::importElevationGrid(const WrlNode *node, ArrayList<String> *losses)
{
    const WrlNode *texCoord = nodeOf(node, "texCoord");
    ArrayList<Vector3Dd> normals = vectors3Of(nodeOf(node, "normal"), "vector");
    ElevationGridSurface *surface = new ElevationGridSurface(
        (int)node->getValue("xDimension").getNumber(0), (int)node->getValue("zDimension").getNumber(0),
        node->getValue("xSpacing").getNumber(0), node->getValue("zSpacing").getNumber(0),
        numbersOf(node, "height"), normals, node->getValue("normalPerVertex").getBoolean(),
        colorsOf(nodeOf(node, "color")), node->getValue("colorPerVertex").getBoolean(),
        texCoord == NULL ? ArrayList<Vector2Dd>() : vectors2Of(texCoord, "point"),
        node->getValue("ccw").getBoolean(), node->getValue("solid").getBoolean(),
        node->getValue("creaseAngle").getNumber(0));
    if ( !surface->isValid() ) {
        losses->add(String("ElevationGrid whose height, color, normal or texCoord sizes do not match "
            "the grid is not imported"));
        delete surface;
        return NULL;
    }
    if ( surface->getCreaseAngle() > 0 && normals.size() == 0 ) {
        losses->add(String("creaseAngle is not applied: the faces are shaded flat"));
    }
    return surface;
}

Geometry *
_WrlGeometryNodeImporter::importExtrusion(const WrlNode *node, ArrayList<String> *losses)
{
    ArrayList<Vector3Dd> axes;
    ArrayList<double> angles;
    WrlFieldValue orientation = node->getValue("orientation");
    for ( int i = 0; i + 3 < orientation.getNumberCount(); i += 4 ) {
        axes.add(Vector3Dd(orientation.getNumber(i), orientation.getNumber(i + 1), orientation.getNumber(i + 2)));
        angles.add(orientation.getNumber(i + 3));
    }
    double creaseAngle = node->getValue("creaseAngle").getNumber(0);
    if ( creaseAngle > 0 ) {
        losses->add(String("creaseAngle is not applied: the faces are shaded flat"));
    }
    return new ExtrusionSurface(vectors2Of(node, "crossSection"), vectors3Of(node, "spine"),
        vectors2Of(node, "scale"), axes, angles, node->getValue("beginCap").getBoolean(),
        node->getValue("endCap").getBoolean(), node->getValue("ccw").getBoolean(),
        node->getValue("convex").getBoolean(), node->getValue("solid").getBoolean(), creaseAngle);
}

Geometry *
_WrlGeometryNodeImporter::importLineSet(const WrlNode *node, ArrayList<String> *losses)
{
    ArrayList<Vector3Dd> points = vectors3Of(nodeOf(node, "coord"), "point");
    ArrayList<ColorRgb> palette = colorsOf(nodeOf(node, "color"));
    ArrayList<int> coordIndex = integersOf(node, "coordIndex");
    ArrayList<int> colorIndex = integersOf(node, "colorIndex");
    BOOLEAN perVertex = node->getValue("colorPerVertex").getBoolean();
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
        losses->add(String("IndexedLineSet polylines with fewer than 2 points or indexes out of range "
            "are dropped: ") + String::valueOf((long)dropped));
    }
    if ( outOfRange ) {
        losses->add(String("IndexedLineSet colorIndex out of range: those points are white"));
    }
    if ( polylines.size() == 0 ) {
        losses->add(String("IndexedLineSet without valid polylines is not imported"));
        return NULL;
    }
    return new PolylineSet(points, polylines,
        hasColors ? (perVertex ? colors : lineColors) : ArrayList<ColorRgb>(), perVertex,
        pickRadius(points));
}

Geometry *
_WrlGeometryNodeImporter::importPointSet(const WrlNode *node, ArrayList<String> *losses)
{
    ArrayList<Vector3Dd> points = vectors3Of(nodeOf(node, "coord"), "point");
    ArrayList<ColorRgb> colors = colorsOf(nodeOf(node, "color"));
    if ( points.size() == 0 ) {
        losses->add(String("PointSet without points is not imported"));
        return NULL;
    }
    if ( colors.size() > 0 && colors.size() < points.size() ) {
        losses->add(String("PointSet with fewer colors than points: its colors are left out"));
        colors.clear();
    }
    while ( colors.size() > points.size() ) {
        colors.remove(colors.size() - 1);
    }
    return new PointCloud(points, colors, pickRadius(points));
}
