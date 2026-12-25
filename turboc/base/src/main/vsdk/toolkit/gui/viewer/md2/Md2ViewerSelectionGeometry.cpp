#include "vsdk/toolkit/gui/viewer/md2/Md2ViewerSelectionGeometry.h"

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/surface/Md2Mesh.h"
#include "vsdk/toolkit/gui/viewer/md2/Md2ViewerSelection.h"
#include "vsdk/toolkit/render/Md2FrameBuilder.h"

static const double MIN_NORMAL_LENGTH = 1.0e-9;
/// " · " in UTF-8, between the parts of the texts
static const char *SEPARATOR = " \xc2\xb7 ";

/**
Positions and normals of the vertices of the model in the pose being shown
(the private class `Pose` of Java).
*/
class _Md2ViewerPose {
private:
    const ArrayList<float> &from;
    const ArrayList<float> &to;
    const ArrayList<short> &fromNormals;
    const ArrayList<short> &toNormals;
    float fraction;

    float lerp(float a, float b) const
    {
        return a + fraction * (b - a);
    }

public:
    _Md2ViewerPose(const ArrayList<float> &from, const ArrayList<float> &to,
                   const ArrayList<short> &fromNormals, const ArrayList<short> &toNormals,
                   float fraction):
        from(from), to(to), fromNormals(fromNormals), toNormals(toNormals), fraction(fraction)
    {
    }

    Vector3Dd position(int vertex) const
    {
        long i = 3L * vertex;

        return Vector3Dd(lerp(from.get(i), to.get(i)), lerp(from.get(i + 1), to.get(i + 1)),
                         lerp(from.get(i + 2), to.get(i + 2)));
    }

    Vector3Dd normal(int vertex) const
    {
        const float *a = Md2Mesh::anorms[fromNormals.get(vertex)];
        const float *b = Md2Mesh::anorms[toNormals.get(vertex)];

        return Vector3Dd(lerp(a[0], b[0]), lerp(a[1], b[1]), lerp(a[2], b[2]));
    }
};

//= CommandList =============================================================

Md2ViewerSelectionGeometry::CommandList::CommandList(BOOLEAN strip, int index):
    strip(strip), index(index)
{
}

BOOLEAN
Md2ViewerSelectionGeometry::CommandList::isStrip() const
{
    return strip;
}

int
Md2ViewerSelectionGeometry::CommandList::getIndex() const
{
    return index;
}

//= Md2ViewerSelectionGeometry ==============================================

Md2ViewerSelectionGeometry::Md2ViewerSelectionGeometry():
    triangles(), edges(), corners(), description(), center(), normal(), withNormal(FALSE)
{
}

const ArrayList<float> &
Md2ViewerSelectionGeometry::getTriangles() const
{
    return triangles;
}

const ArrayList<float> &
Md2ViewerSelectionGeometry::getEdges() const
{
    return edges;
}

const ArrayList<Md2ViewerCornerLabel> &
Md2ViewerSelectionGeometry::getCorners() const
{
    return corners;
}

const String &
Md2ViewerSelectionGeometry::getDescription() const
{
    return description;
}

const Vector3Dd &
Md2ViewerSelectionGeometry::getCenter() const
{
    return center;
}

BOOLEAN
Md2ViewerSelectionGeometry::hasNormal() const
{
    return withNormal;
}

const Vector3Dd &
Md2ViewerSelectionGeometry::getNormal() const
{
    return normal;
}

Md2ViewerSelectionGeometry *
Md2ViewerSelectionGeometry::build(Md2Mesh *mesh, const Md2ViewerSelection &selection)
{
    float frames[3];
    int frame;
    int nextFrame;

    if ( mesh == NULL || mesh->getFrameVertices().isEmpty() || mesh->getFrameNormalIndices().isEmpty() ) {
        return NULL;
    }
    Md2FrameBuilder::selectFrames(mesh, frames);
    frame = (int)frames[0];
    nextFrame = (int)frames[1];
    _Md2ViewerPose pose(mesh->getFrameVertices().get(frame), mesh->getFrameVertices().get(nextFrame),
                        mesh->getFrameNormalIndices().get(frame),
                        mesh->getFrameNormalIndices().get(nextFrame), frames[2]);
    if ( selection.getKind() == Md2ViewerSelectionKind::TRIANGLE ) {
        return triangle(mesh, selection, pose);
    }
    return command(mesh, selection, pose);
}

Md2ViewerSelectionGeometry::CommandList
Md2ViewerSelectionGeometry::commandList(const Md2Mesh *mesh, int command)
{
    BOOLEAN strip = mesh->getGlCmdIsStrip().get(command);
    int index = 0;
    int i;

    for ( i = 0; i < command; i++ ) {
        if ( (mesh->getGlCmdIsStrip().get(i) && strip) || (!mesh->getGlCmdIsStrip().get(i) && !strip) ) {
            index++;
        }
    }
    return CommandList(strip, index);
}

Md2ViewerSelectionGeometry *
Md2ViewerSelectionGeometry::triangle(const Md2Mesh *mesh, const Md2ViewerSelection &selection,
                                     const _Md2ViewerPose &pose)
{
    const ArrayList<int> &vertices = mesh->getTriangles().get(2L * selection.getIndex());
    const ArrayList<int> &texCoords = mesh->getTriangles().get(2L * selection.getIndex() + 1);
    ArrayList<Md2ViewerCornerLabel> corners;
    String text;
    String description;
    int j;

    for ( j = 0; j < (int)vertices.size(); j++ ) {
        text = String("v ") + String::valueOf(vertices.get(j)) + SEPARATOR + "t " +
               String::valueOf(texCoords.get(j));
        corners.add(Md2ViewerCornerLabel(pose.position(vertices.get(j)), text,
                                         j == selection.getCorner()));
    }
    description = String("triangle ") + String::valueOf(selection.getIndex()) + SEPARATOR +
                  "vertices " + join(vertices) + SEPARATOR + "texture coordinates " +
                  join(texCoords);
    return of(pose, vertices, vertices, corners, description);
}

Md2ViewerSelectionGeometry *
Md2ViewerSelectionGeometry::command(const Md2Mesh *mesh, const Md2ViewerSelection &selection,
                                    const _Md2ViewerPose &pose)
{
    CommandList list = commandList(mesh, selection.getIndex());
    const ArrayList<int> &indices = list.isStrip() ?
        mesh->getGlCmdVertIndexStrip().get(list.getIndex()) :
        mesh->getGlCmdVertIndexFan().get(list.getIndex());
    ArrayList<int> triangleVertices;
    ArrayList<Md2ViewerCornerLabel> corners;
    String description;
    int count = (int)indices.size();
    int a;
    int b;
    int j;

    for ( j = 2; j < count; j++ ) {
        if ( list.isStrip() ) {
            a = (j & 1) == 0 ? j - 2 : j - 1;
            b = (j & 1) == 0 ? j - 1 : j - 2;
            triangleVertices.add(indices.get(a));
            triangleVertices.add(indices.get(b));
            triangleVertices.add(indices.get(j));
        }
        else {
            triangleVertices.add(indices.get(0));
            triangleVertices.add(indices.get(j - 1));
            triangleVertices.add(indices.get(j));
        }
    }
    if ( count <= MAX_COMMAND_LABELS ) {
        for ( j = 0; j < count; j++ ) {
            corners.add(Md2ViewerCornerLabel(pose.position(indices.get(j)),
                                             String::valueOf(j) + ": v " +
                                                 String::valueOf(indices.get(j)),
                                             FALSE));
        }
    }
    description = String("glCommand ") + String::valueOf(selection.getIndex()) + SEPARATOR +
                  "triangle ";
    if ( list.isStrip() ) {
        description += "strip";
    }
    else {
        description += "fan";
    }
    description += " of ";
    description += String::valueOf(count);
    description += " vertices";
    return of(pose, triangleVertices, indices, corners, description);
}

Md2ViewerSelectionGeometry *
Md2ViewerSelectionGeometry::of(const _Md2ViewerPose &pose, const ArrayList<int> &triangleVertices,
                               const ArrayList<int> &vertices,
                               const ArrayList<Md2ViewerCornerLabel> &corners,
                               const String &description)
{
    Md2ViewerSelectionGeometry *geometry = new Md2ViewerSelectionGeometry();
    Vector3Dd facing;
    Vector3Dd points[3];
    int triangle[3];
    long i;
    int j;

    if ( geometry == NULL ) {
        return NULL;
    }
    for ( i = 0; i + 2 < triangleVertices.size(); i += 3 ) {
        for ( j = 0; j < 3; j++ ) {
            triangle[j] = triangleVertices.get(i + j);
            points[j] = pose.position(triangle[j]);
        }
        for ( j = 0; j < 3; j++ ) {
            put(&geometry->triangles, points[j]);
            put(&geometry->edges, points[j]);
            put(&geometry->edges, points[(j + 1) % 3]);
        }
        facing = facing.add(outerNormal(pose, triangle, points));
    }
    for ( i = 0; i < vertices.size(); i++ ) {
        geometry->center = geometry->center.add(pose.position(vertices.get(i)));
    }
    if ( vertices.size() > 0 ) {
        geometry->center = geometry->center.multiply(1.0 / (double)vertices.size());
    }
    if ( facing.length() > MIN_NORMAL_LENGTH ) {
        geometry->normal = facing.normalized();
        geometry->withNormal = TRUE;
    }
    geometry->corners = corners;
    geometry->description = description;
    return geometry;
}

Vector3Dd
Md2ViewerSelectionGeometry::outerNormal(const _Md2ViewerPose &pose, const int triangle[3],
                                        const Vector3Dd points[3])
{
    Vector3Dd normal = points[1].subtract(points[0]).crossProduct(points[2].subtract(points[0]));
    Vector3Dd outward;
    int j;

    for ( j = 0; j < 3; j++ ) {
        outward = outward.add(pose.normal(triangle[j]));
    }
    if ( normal.dotProduct(outward) < 0 ) {
        return normal.multiply(-1);
    }
    return normal;
}

void
Md2ViewerSelectionGeometry::put(ArrayList<float> *target, const Vector3Dd &p)
{
    target->add((float)p.x());
    target->add((float)p.y());
    target->add((float)p.z());
}

String
Md2ViewerSelectionGeometry::join(const ArrayList<int> &values)
{
    String text;
    long i;

    for ( i = 0; i < values.size(); i++ ) {
        if ( i > 0 ) {
            text += ", ";
        }
        text += String::valueOf(values.get(i));
    }
    return text;
}
