#include "java/util/ArrayList.txx"
#include "java/util/HashMap.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/environment/geometry/element/Triangle.h"
#include "vsdk/toolkit/environment/geometry/element/Vertex.h"
#include "vsdk/toolkit/io/geometry/obj/_ReaderObjMeshBuilder.h"

static ArrayList<int> pairOf(int first, int second)
{
    ArrayList<int> pair;
    pair.add(first);
    pair.add(second);
    return pair;
}

_ReaderObjMeshBuilder::_ReaderObjMeshBuilder(const String& inName) : name(inName)
{
    textureSelections.add(1);
}

String _ReaderObjMeshBuilder::getName() const
{
    return name;
}

void _ReaderObjMeshBuilder::setName(const String& newName)
{
    name = newName;
}

void _ReaderObjMeshBuilder::releaseMaterials()
{
    for ( long int i = 0; i < materials.size(); i++ ) {
        delete materials.get(i);
    }
    materials.clear();
}

int _ReaderObjMeshBuilder::numTriangles() const
{
    return (int)(corners.size() / 3);
}

void _ReaderObjMeshBuilder::addPolygon(const ArrayList<_ReaderObjVertex>& polygon)
{
    long int i;
    for ( i = 2; i < polygon.size(); i++ ) {
        corners.add(polygon.get(0));
        corners.add(polygon.get(i - 1));
        corners.add(polygon.get(i));
    }
}

void _ReaderObjMeshBuilder::useMaterial(const SimpleMaterial* materialRef)
{
    materials.add(materialRef == 0 ? (SimpleMaterial*)0 : new SimpleMaterial(*materialRef));
    materialSelections.add(pairOf(numTriangles(), (int)materials.size() - 1));
}

void _ReaderObjMeshBuilder::useFirstMaterialOf(const _ReaderObjMaterialLibrary& library)
{
    if ( materials.size() == 0 && !library.isEmpty() ) {
        materials.add(new SimpleMaterial(library.first()));
        materialSelections.add(pairOf(0, 0));
    }
}

void _ReaderObjMeshBuilder::useTexture(Image* textureRef)
{
    int index = 0;
    if ( textureRef != 0 ) {
        index = (int)textures.indexOf(textureRef) + 1;
        if ( index == 0 ) {
            textures.add(textureRef);
            textureSelections.add(0);
            index = (int)textures.size();
        }
    }
    textureSelections.set(index, textureSelections.get(index) + 1);
}

// The vertex of a corner; a position out of the file is its first one, and
// a missing normal or texture coordinate is 0.
static Vertex vertexOf(const _ReaderObjVertex& corner, const Matrix4x4d& yUpToZUp,
                       const ArrayList<Vector3Dd>& positions, const ArrayList<Vector3Dd>& normals,
                       const ArrayList<Vector3Dd>& textureCoordinates)
{
    int position = _ReaderObjVertex::resolve(corner.getPosition(), (int)positions.size());
    Vertex result(yUpToZUp.multiply(positions.get(position < 0 ? 0 : position)));
    int normal = _ReaderObjVertex::resolve(corner.getNormal(), (int)normals.size());
    if ( normal < 0 ) {
        result.setNormal(Vector3Dd(0, 0, 0));
    }
    else {
        result.setNormal(yUpToZUp.multiply(normals.get(normal)));
    }
    int uv = _ReaderObjVertex::resolve(corner.getTextureCoordinate(), (int)textureCoordinates.size());
    if ( uv >= 0 ) {
        result.setU(textureCoordinates.get(uv).x());
        result.setV(textureCoordinates.get(uv).y());
    }
    return result;
}

TriangleMesh _ReaderObjMeshBuilder::build(const ArrayList<Vector3Dd>& positions,
                                          const ArrayList<Vector3Dd>& normals,
                                          const ArrayList<Vector3Dd>& textureCoordinates)
{
    const double pi = 3.14159265358979323846;
    Matrix4x4d yUpToZUp;
    yUpToZUp = yUpToZUp.axisRotation(90.0 * pi / 180.0, Vector3Dd(1, 0, 0));

    HashMap<String, int> vertexIndexes;
    ArrayList<Vertex> vertexes;
    ArrayList<int> points;
    long int i;
    for ( i = 0; i < corners.size(); i++ ) {
        String key = corners.get(i).key();
        /// BORROW: result of `HashMap::get`; valid in this function; never deleted here.
        const int* indexRef = vertexIndexes.get(key);
        if ( indexRef != 0 ) {
            points.add(*indexRef);
            continue;
        }
        vertexIndexes.put(key, (int)vertexes.size());
        points.add((int)vertexes.size());
        vertexes.add(vertexOf(corners.get(i), yUpToZUp, positions, normals, textureCoordinates));
    }
    ArrayList<Triangle> triangles;
    for ( i = 0; i + 2 < points.size(); i += 3 ) {
        triangles.add(Triangle(points.get(i), points.get(i + 1), points.get(i + 2)));
    }

    TriangleMesh mesh;
    mesh.setName(name);
    mesh.setVertexes(vertexes, TRUE, FALSE, FALSE, TRUE);
    mesh.setTriangles(triangles);
    if ( materials.size() == 0 ) {
        materials.add(new SimpleMaterial(
            SimpleMaterial().withName("default obj material").withDoubleSided(FALSE)));
    }
    for ( i = 0; i < materials.size(); i++ ) {
        if ( materials.get(i) == 0 ) {
            materials.set(i, new SimpleMaterial(SimpleMaterial().withDoubleSided(FALSE)));
        }
    }
    mesh.setMaterials(materials);
    mesh.setMaterialRanges(materialRanges());
    mesh.setTextures(textures);
    mesh.setTextureRanges(textureRanges());
    materials.clear();
    return mesh;
}

ArrayList< ArrayList<int> > _ReaderObjMeshBuilder::materialRanges() const
{
    ArrayList< ArrayList<int> > selections = materialSelections;
    selections.add(pairOf(numTriangles(), (int)materials.size() - 1));
    ArrayList< ArrayList<int> > ranges;
    ranges.add(pairOf(0, 0));
    long int i;
    for ( i = 1; i < selections.size(); i++ ) {
        ranges.add(pairOf(selections.get(i).get(0), selections.get(i - 1).get(1)));
    }
    return ranges;
}

ArrayList< ArrayList<int> > _ReaderObjMeshBuilder::textureRanges() const
{
    ArrayList< ArrayList<int> > ranges;
    long int texture;
    for ( texture = 0; texture < textureSelections.size(); texture++ ) {
        int i;
        for ( i = 0; i < textureSelections.get(texture); i++ ) {
            ranges.add(pairOf(0, (int)texture));
        }
    }
    return ranges;
}
