#include <cmath>
#include <cstdio>

#include "java/lang/Math.h"
#include "java/lang/Double.h"
#include "java/lang/String.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/memoryManagement/HeapArrayAllocator.h"
#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/media/image/Image.h"
#include "vsdk/toolkit/environment/material/SimpleMaterial.h"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"
#include "vsdk/toolkit/environment/geometry/element/RayHit.h"
#include "vsdk/toolkit/environment/geometry/element/GeometryBounds.h"
#include "vsdk/toolkit/environment/geometry/element/Triangle.h"
#include "vsdk/toolkit/environment/geometry/element/Vertex.h"
#include "vsdk/toolkit/environment/geometry/surface/InfinitePlane.h"
#include "vsdk/toolkit/environment/geometry/surface/TriangleMesh.h"
#include "vsdk/toolkit/environment/geometry/surface/TriangleMeshGroup.h"
/*
This class represents a "basic" triangle mesh. Its model is based in a set
of vertexes and triangles (the edges are not store explicitly, and there
can not be an edge not forming part of a triangle).

This basic triangle mesh model can be associated with one and only one
material (this could change in future), but can have multiple textures,
and each texture can be mapped to a different set of triangles.

As every model class or `Entity` in VSDK, this class only can represent
(store in memory) the mesh model. It doesn't provide persistence or rendering
functionality, as this could be found at `io` and `render` packages.
Nevertheles, this class will be highly coupled with both of those, so
making any change here will impact highly that code.

This class does not ensure nor impose data integrity, and this will be the
sole responsability of the cooperating utilities and applications.
*/

TriangleMesh::TriangleMesh() : name("default"), doubleSided(false),
    arrayAllocatorRef(HeapArrayAllocator::getInstance()) {}

TriangleMesh::TriangleMesh(const TriangleMesh& o)
    : name(o.name), doubleSided(o.doubleSided), vertexPositions(o.vertexPositions),
      vertexNormals(o.vertexNormals),
      vertexBinormals(o.vertexBinormals), vertexTangents(o.vertexTangents),
      vertexColors(o.vertexColors), vertexSelections(o.vertexSelections),
      vertexUvs(o.vertexUvs), incidentTrianglesPerVertexArray(o.incidentTrianglesPerVertexArray),
      triangleIndexes(o.triangleIndexes), triangleNormals(o.triangleNormals),
      materials(o.materials), textures(o.textures),
      textureRanges(o.textureRanges), materialRanges(o.materialRanges),
      accelerationStructure(o.accelerationStructure),
      arrayAllocatorRef(o.arrayAllocatorRef)
{
}

TriangleMesh::~TriangleMesh()
{
    deleteOwnedMaterials(nullptr);
}

TriangleMesh& TriangleMesh::operator=(const TriangleMesh& o)
{
    if (this == &o) {
        return *this;
    }
    deleteOwnedMaterials(&o.materials);
    name = o.name;
    doubleSided = o.doubleSided;
    vertexPositions = o.vertexPositions;
    vertexNormals = o.vertexNormals;
    vertexBinormals = o.vertexBinormals;
    vertexTangents = o.vertexTangents;
    vertexColors = o.vertexColors;
    vertexSelections = o.vertexSelections;
    vertexUvs = o.vertexUvs;
    incidentTrianglesPerVertexArray = o.incidentTrianglesPerVertexArray;
    triangleIndexes = o.triangleIndexes;
    triangleNormals = o.triangleNormals;
    materials = o.materials;
    textures = o.textures;
    textureRanges = o.textureRanges;
    materialRanges = o.materialRanges;
    accelerationStructure = o.accelerationStructure;
    arrayAllocatorRef = o.arrayAllocatorRef;
    return *this;
}

void TriangleMesh::deleteOwnedMaterials(const java::ArrayList<SimpleMaterial*>* keptRef)
{
    // A mesh without own materials is created and deleted for each ray query
    // of `QuadMesh`: it must not pay for the list.
    if ( ownedMaterials.isEmpty() ) {
        return;
    }
    java::ArrayList<SimpleMaterial*> kept;
    for (long int i = 0; i < ownedMaterials.size(); i++) {
        if (keptRef != nullptr && keptRef->contains(ownedMaterials.get(i))) {
            kept.add(ownedMaterials.get(i));
        }
        else {
            delete ownedMaterials.get(i);
        }
    }
    ownedMaterials = kept;
}

TriangleMesh* TriangleMesh::clone() const { return new TriangleMesh(*this); }

Geometry* TriangleMesh::copyGeometry() const
{
    /// OWN: returned to the caller.
    TriangleMesh* copy = new TriangleMesh(*this);
    copy->materials.clear();
    copy->textures.clear();
    copy->materialRanges.clear();
    copy->textureRanges.clear();
    return copy;
}

java::String TriangleMesh::getName() const { return name; }
void TriangleMesh::setName(const java::String& n) { name = n; }
bool TriangleMesh::isDoubleSided() const { return doubleSided; }
void TriangleMesh::setDoubleSided(bool inDoubleSided) { doubleSided = inDoubleSided; }

void TriangleMesh::getVertexAt(int i, Vertex& vertex) const
{
    vertex.setPosition(Vector3Dd(vertexPositions.get(i*3), vertexPositions.get(i*3+1), vertexPositions.get(i*3+2)));
    if ((int)vertexNormals.size() >= (i+1)*3) vertex.setUnnormalizedNormal(Vector3Dd(vertexNormals.get(i*3), vertexNormals.get(i*3+1), vertexNormals.get(i*3+2)));
    if ((int)vertexBinormals.size() >= (i+1)*3) vertex.setBinormal(Vector3Dd(vertexBinormals.get(i*3), vertexBinormals.get(i*3+1), vertexBinormals.get(i*3+2)));
    if ((int)vertexTangents.size() >= (i+1)*3) vertex.setTangent(Vector3Dd(vertexTangents.get(i*3), vertexTangents.get(i*3+1), vertexTangents.get(i*3+2)));
    if ((int)vertexUvs.size() >= (i+1)*2) { vertex.setU(vertexUvs.get(i*2)); vertex.setV(vertexUvs.get(i*2+1)); }
}

void TriangleMesh::initVertexPositionsArray(int n)
{
    accelerationStructure.reset(0);
    arrayAllocatorRef->allocateFloat64(vertexPositions, (long int)n*3);
    vertexSelections.clear(); vertexSelections.ensureCapacity((long int)n);
    for (long int i = 0; i < (long int)n; i++) vertexSelections.add(false);
}
void TriangleMesh::initVertexNormalsArray()
{
    long int nn = (long int)getNumVertices()*3;
    arrayAllocatorRef->allocateFloat64(vertexNormals, nn);
}
void TriangleMesh::initVertexBinormalsArray()
{
    long int nn = (long int)getNumVertices()*3;
    arrayAllocatorRef->allocateFloat64(vertexBinormals, nn);
}
void TriangleMesh::initVertexTangentsArray()
{
    long int nn = (long int)getNumVertices()*3;
    arrayAllocatorRef->allocateFloat64(vertexTangents, nn);
}
void TriangleMesh::initVertexColorsArray()
{
    long int nn = (long int)getNumVertices()*3;
    arrayAllocatorRef->allocateFloat64(vertexColors, nn);
}
void TriangleMesh::initVertexUvsArray()
{
    long int nn = (long int)getNumVertices()*2;
    arrayAllocatorRef->allocateFloat64(vertexUvs, nn);
}
void TriangleMesh::initIncidentTrianglesPerVertexArray()
{
    int nv = getNumVertices();
    incidentTrianglesPerVertexArray.clear(); incidentTrianglesPerVertexArray.ensureCapacity((long int)nv);
    for (int i = 0; i < nv; i++) incidentTrianglesPerVertexArray.add(java::ArrayList<int>());
}

void TriangleMesh::detachColors() { vertexColors.clear(); }
void TriangleMesh::detachNormals() { vertexNormals.clear(); }
void TriangleMesh::detachUvs() { vertexUvs.clear(); }

/*
This method provides a clear structured form of defining the mesh vertexes,
but it is inefficient. Its use is discouraged for applications manipulating
big meshes.
@param vertexes
@param withNormals
@param withBinormals
@param withTangents
@param withUvs
*/
void TriangleMesh::setVertexes(const java::ArrayList<Vertex>& vertexes, bool withNormals, bool withBinormals, bool withTangents, bool withUvs)
{
    initVertexPositionsArray((int)vertexes.size());
    if (withNormals) initVertexNormalsArray();
    if (withBinormals) initVertexBinormalsArray();
    if (withTangents) initVertexTangentsArray();
    if (withUvs) initVertexUvsArray();
    for (int i = 0; i < (int)vertexes.size(); i++) setVertexAt(i, vertexes.get(i));
}

void TriangleMesh::initTriangleArrays(int n)
{
    accelerationStructure.reset(0);
    arrayAllocatorRef->allocateInt32(triangleIndexes, (long int)n*3);
    arrayAllocatorRef->allocateFloat64(triangleNormals, (long int)n*3);
}

/*
This method provides a clear structured form of defining the mesh triangles,
but it is inefficient. Its use is discouraged for applications manipulating
big meshes.
@param triangles
*/
void TriangleMesh::setTriangles(const java::ArrayList<Triangle>& triangles)
{
    initTriangleArrays((int)triangles.size());
    for (int i = 0; i < (int)triangles.size(); i++) setTriangleAt(i, triangles.get(i));
}

void TriangleMesh::setTextures(const java::ArrayList<Image*>& t) { textures = t; }
void TriangleMesh::setMaterials(const java::ArrayList<SimpleMaterial*>& m)
{
    deleteOwnedMaterials(&m);
    materials = m;
}
void TriangleMesh::setOwnsMaterials(bool owns)
{
    if (!owns) {
        ownedMaterials.clear();
        return;
    }
    for (long int i = 0; i < materials.size(); i++) {
        if (materials.get(i) != nullptr && !ownedMaterials.contains(materials.get(i))) {
            ownedMaterials.add(materials.get(i));
        }
    }
}

/*
Given a vertex structure and an `i` position, this method copies
the information from the structure in to the i-th vertex arrays position.
PRE: 0 <= i < vertexPositions.length/3
@param i
@param vertex
*/
void TriangleMesh::setVertexAt(int i, const Vertex& v)
{
    accelerationStructure.reset(0);
    vertexPositions.get(i*3) = v.getPosition().x();
    vertexPositions.get(i*3+1) = v.getPosition().y();
    vertexPositions.get(i*3+2) = v.getPosition().z();
    if ((int)vertexNormals.size() >= (i+1)*3) {
        vertexNormals.get(i*3) = v.getNormal().x(); vertexNormals.get(i*3+1) = v.getNormal().y(); vertexNormals.get(i*3+2) = v.getNormal().z();
    }
    if ((int)vertexBinormals.size() >= (i+1)*3) {
        vertexBinormals.get(i*3) = v.getBinormal().x(); vertexBinormals.get(i*3+1) = v.getBinormal().y(); vertexBinormals.get(i*3+2) = v.getBinormal().z();
    }
    if ((int)vertexTangents.size() >= (i+1)*3) {
        vertexTangents.get(i*3) = v.getTangent().x(); vertexTangents.get(i*3+1) = v.getTangent().y(); vertexTangents.get(i*3+2) = v.getTangent().z();
    }
    if ((int)vertexUvs.size() >= (i+1)*2) {
        vertexUvs.get(i*2) = v.getU(); vertexUvs.get(i*2+1) = v.getV();
    }
}

/*
Given a triangle structure and an `i` position, this method copies
the information from the structure in to the i-th triangle arrays position.
PRE: 0 <= i < vertexPositions.length/3
@param i
@param triangle
*/
void TriangleMesh::setTriangleAt(int i, const Triangle& t)
{
    accelerationStructure.reset(0);
    triangleIndexes.get(i*3) = t.getPoint0();
    triangleIndexes.get(i*3+1) = t.getPoint1();
    triangleIndexes.get(i*3+2) = t.getPoint2();
    if ((int)triangleNormals.size() >= (i+1)*3) {
        triangleNormals.get(i*3) = t.getNormal().x();
        triangleNormals.get(i*3+1) = t.getNormal().y();
        triangleNormals.get(i*3+2) = t.getNormal().z();
    }
}

int TriangleMesh::getNumVertices() const { return (int)vertexPositions.size()/3; }
int TriangleMesh::getNumTriangles() const { return (int)triangleIndexes.size()/3; }

java::ArrayList<bool>& TriangleMesh::getVertexSelections()
{
    if ((int)vertexSelections.size() != getNumVertices()) {
        int nv = getNumVertices();
        vertexSelections.clear(); vertexSelections.ensureCapacity((long int)nv);
        for (int i = 0; i < nv; i++) vertexSelections.add(false);
    }
    return vertexSelections;
}
java::ArrayList<double>& TriangleMesh::getVertexPositions() { return vertexPositions; }
java::ArrayList<double>& TriangleMesh::getVertexNormals() { return vertexNormals; }
java::ArrayList<double>& TriangleMesh::getVertexBinormals() { return vertexBinormals; }
java::ArrayList<double>& TriangleMesh::getVertexTangents() { return vertexTangents; }
java::ArrayList<double>& TriangleMesh::getVertexColors() { return vertexColors; }
java::ArrayList<double>& TriangleMesh::getVertexUvs() { return vertexUvs; }
java::ArrayList<int>& TriangleMesh::getTriangleIndexes() { return triangleIndexes; }
java::ArrayList<double>& TriangleMesh::getTriangleNormals() { return triangleNormals; }

java::ArrayList<SimpleMaterial*>& TriangleMesh::getMaterials() { return materials; }
java::ArrayList<Image*>& TriangleMesh::getTextures() { return textures; }
Image* TriangleMesh::getTextureAt(int index) const { return (index>=0 && index<(int)textures.size()) ? textures.get(index) : nullptr; }
void TriangleMesh::setTextureAt(int index, Image* imageRef) { if (index>=0 && index<(int)textures.size()) textures.get(index) = imageRef; }

java::ArrayList< java::ArrayList<int> >& TriangleMesh::getTextureRanges() { return textureRanges; }
/*
Note this always returns an array with two (2) integers: the first one
is an index to `triangles` array, the second one is an index to the
`textures` array.
@param spanRange
@return an integer array for textures ranges indexes
*/
java::ArrayList<int> TriangleMesh::getTextureRangeAt(int spanRange) const { return textureRanges.get(spanRange); }
void TriangleMesh::setTextureRanges(const java::ArrayList< java::ArrayList<int> >& r) { textureRanges = r; }

java::ArrayList< java::ArrayList<int> >& TriangleMesh::getMaterialRanges() { return materialRanges; }
/*
Note this always returns an array with two (2) integers: the first one
is an index to `triangles` array, the second one is an index to the
`materials` array.
@param spanRange
@return a integer array with material ranges indexes
*/
java::ArrayList<int> TriangleMesh::getMaterialRangeAt(int spanRange) const { return materialRanges.get(spanRange); }
void TriangleMesh::setMaterialRanges(const java::ArrayList< java::ArrayList<int> >& r) { materialRanges = r; }

void TriangleMesh::calculateNormals()
{
    initVertexNormalsArray();
    {
        long int nn = (long int)getNumTriangles()*3;
        triangleNormals.clear(); triangleNormals.ensureCapacity(nn);
        for (long int i = 0; i < nn; i++) triangleNormals.add(0.0);
    }

    for (int i = 0; i < getNumTriangles(); i++) {
        int i0 = triangleIndexes.get(i*3), i1 = triangleIndexes.get(i*3+1), i2 = triangleIndexes.get(i*3+2);
        Vector3Dd v0(vertexPositions.get(i0*3), vertexPositions.get(i0*3+1), vertexPositions.get(i0*3+2));
        Vector3Dd v1(vertexPositions.get(i1*3), vertexPositions.get(i1*3+1), vertexPositions.get(i1*3+2));
        Vector3Dd v2(vertexPositions.get(i2*3), vertexPositions.get(i2*3+1), vertexPositions.get(i2*3+2));
        Vector3Dd n = v1.subtract(v0).crossProduct(v2.subtract(v0)).normalized();

        triangleNormals.get(i*3) = n.x(); triangleNormals.get(i*3+1) = n.y(); triangleNormals.get(i*3+2) = n.z();

        vertexNormals.get(i0*3) += n.x(); vertexNormals.get(i0*3+1) += n.y(); vertexNormals.get(i0*3+2) += n.z();
        vertexNormals.get(i1*3) += n.x(); vertexNormals.get(i1*3+1) += n.y(); vertexNormals.get(i1*3+2) += n.z();
        vertexNormals.get(i2*3) += n.x(); vertexNormals.get(i2*3+1) += n.y(); vertexNormals.get(i2*3+2) += n.z();
    }

    for (int i = 0; i < getNumVertices(); i++) {
        Vector3Dd n(vertexNormals.get(i*3), vertexNormals.get(i*3+1), vertexNormals.get(i*3+2));
        n = n.normalized();
        vertexNormals.get(i*3) = n.x(); vertexNormals.get(i*3+1) = n.y(); vertexNormals.get(i*3+2) = n.z();
    }
}

/*
Normal of a triangle: the one `calculateNormals` stored, or, on a mesh whose
normals were not computed (not prepared), the same expression evaluated
here, so that a query never completes the shared mesh.
*/
Vector3Dd TriangleMesh::faceNormal(int tri) const
{
    if ((int)triangleNormals.size() >= getNumTriangles()*3) {
        return Vector3Dd(triangleNormals.get(tri*3), triangleNormals.get(tri*3+1), triangleNormals.get(tri*3+2));
    }
    int i0 = triangleIndexes.get(tri*3), i1 = triangleIndexes.get(tri*3+1), i2 = triangleIndexes.get(tri*3+2);
    Vector3Dd v0(vertexPositions.get(i0*3), vertexPositions.get(i0*3+1), vertexPositions.get(i0*3+2));
    Vector3Dd v1(vertexPositions.get(i1*3), vertexPositions.get(i1*3+1), vertexPositions.get(i1*3+2));
    Vector3Dd v2(vertexPositions.get(i2*3), vertexPositions.get(i2*3+1), vertexPositions.get(i2*3+2));
    return v1.subtract(v0).crossProduct(v2.subtract(v0)).normalized();
}

bool TriangleMesh::isPrepared() const
{
    if ((int)triangleNormals.size() < getNumTriangles()*3) return false;
    /// BORROW: result of `TriangleAccelerationStructureSlot::get`; valid in this function; never
    /// deleted here.
    const TriangleAccelerationStructure* structureRef = accelerationStructure.get();
    return structureRef == 0 || structureRef->matches(getNumVertices(), getNumTriangles());
}

/*
In the triangle meshes the vector normal directions must be consistent with
the triangle normal, which direction depends on triangle order (clockwise
or counterclockwise).

This method checks for inverted normals, and invert them to make it
consistent with triangle orientation order.

Note that this methods recalculate triangle surface normals.
*/
void TriangleMesh::reorientateNormals()
{
    const bool withTriangleNormals = triangleNormals.size() >= triangleIndexes.size();
    for (int i = 0; i < getNumTriangles(); i++) {
        const Vector3Dd n = faceNormal(i);
        if (withTriangleNormals) {
            triangleNormals.get(i*3) = n.x(); triangleNormals.get(i*3+1) = n.y(); triangleNormals.get(i*3+2) = n.z();
        }
        for (int corner = 0; corner < 3; corner++) {
            const int v = triangleIndexes.get(i*3+corner);
            const Vector3Dd vn(vertexNormals.get(v*3), vertexNormals.get(v*3+1), vertexNormals.get(v*3+2));
            if (n.dotProduct(vn) < 0) {
                for (int k = 0; k < 3; k++) vertexNormals.get(v*3+k) = -vertexNormals.get(v*3+k);
            }
        }
    }
}

double* TriangleMesh::calculateMinMaxPositions() const
{
    /// OWN: returned to the caller.
    double* m = new double[6];
    double minX=1e308,minY=1e308,minZ=1e308,maxX=-1e308,maxY=-1e308,maxZ=-1e308;
    for (int i = 0; i < getNumVertices(); i++) {
        double x=vertexPositions.get(i*3), y=vertexPositions.get(i*3+1), z=vertexPositions.get(i*3+2);
        minX=java::Math::min(minX,x); minY=java::Math::min(minY,y); minZ=java::Math::min(minZ,z);
        maxX=java::Math::max(maxX,x); maxY=java::Math::max(maxY,y); maxZ=java::Math::max(maxZ,z);
    }
    m[0]=minX; m[1]=minY; m[2]=minZ; m[3]=maxX; m[4]=maxY; m[5]=maxZ;
    return m;
}

void TriangleMesh::getBounds(GeometryBounds& result) const
{
    if (triangleIndexes.size() % 3 != 0 || vertexPositions.size() % 3 != 0) {
        result.setIndeterminate(); return;
    }
    if (getNumTriangles() == 0) { result.setEmpty(); return; }
    Vector3Dd minimum, maximum;
    bool first = true;
    for (long int i = 0; i < triangleIndexes.size(); ++i) {
        const int index = triangleIndexes.get(i);
        if (index < 0 || index >= getNumVertices()) { result.setIndeterminate(); return; }
        const double x = vertexPositions.get(index*3), y = vertexPositions.get(index*3+1);
        const double z = vertexPositions.get(index*3+2);
        if (!java::Double::isFinite(x) || !java::Double::isFinite(y) || !java::Double::isFinite(z)) {
            result.setIndeterminate(); return;
        }
        if (first) { minimum = maximum = Vector3Dd(x,y,z); first = false; }
        else {
            minimum = Vector3Dd(java::Math::min(minimum.x(),x), java::Math::min(minimum.y(),y), java::Math::min(minimum.z(),z));
            maximum = Vector3Dd(java::Math::max(maximum.x(),x), java::Math::max(maximum.y(),y), java::Math::max(maximum.z(),z));
        }
    }
    if (first) result.setEmpty();
    else result.setFinite(minimum, maximum);
}

bool TriangleMesh::getTrianglePoints(int index, Vector3Dd& p0, Vector3Dd& p1, Vector3Dd& p2) const
{
    if (index < 0 || index >= getNumTriangles() || vertexPositions.size() % 3 != 0 ||
        triangleIndexes.size() % 3 != 0) return false;
    const int a = triangleIndexes.get(index*3), b = triangleIndexes.get(index*3+1), c = triangleIndexes.get(index*3+2);
    if (a < 0 || b < 0 || c < 0 || a >= getNumVertices() || b >= getNumVertices() || c >= getNumVertices())
        return false;
    p0 = Vector3Dd(vertexPositions.get(a*3), vertexPositions.get(a*3+1), vertexPositions.get(a*3+2));
    p1 = Vector3Dd(vertexPositions.get(b*3), vertexPositions.get(b*3+1), vertexPositions.get(b*3+2));
    p2 = Vector3Dd(vertexPositions.get(c*3), vertexPositions.get(c*3+1), vertexPositions.get(c*3+2));
    return true;
}

void TriangleMesh::fillTypedDetail(const Ray& ray, double t, int face, double u, double v,
    const Vector3Dd& p0, const Vector3Dd& p1, const Vector3Dd& p2,
    bool normalReversed, RayHit* hitRef) const
{
    if (!hitRef || !hitRef->needsAnySurfaceData()) return;
    hitRef->beginDetailEvaluation();
    if (hitRef->needsPoint()) {
        hitRef->setPoint(ray.getOrigin().add(ray.getDirection().multiply(t)));
        hitRef->markDetailAvailable(RayHit::DETAIL_POINT);
    }
    if (hitRef->needsNormal()) {
        const Vector3Dd normal = p1.subtract(p0).crossProduct(p2.subtract(p0));
        const double squared = normal.dotProduct(normal);
        if (java::Double::isFinite(squared) && squared > 0) {
            hitRef->setNormal(squared < VSDK::EPSILON ? normal.multiply(1.0/java::Math::sqrt(squared)) : normal.normalized());
            if (normalReversed) hitRef->setNormal(hitRef->getNormal().multiply(-1));
            hitRef->markDetailAvailable(RayHit::DETAIL_NORMAL);
        }
    }
    if (hitRef->needsTextureCoordinates() && vertexUvs.size() >= (long)getNumVertices()*2) {
        const int a = triangleIndexes.get(face*3), b = triangleIndexes.get(face*3+1), c = triangleIndexes.get(face*3+2);
        const double w = 1.0-u-v;
        const double texU = w*vertexUvs.get(a*2) + u*vertexUvs.get(b*2) + v*vertexUvs.get(c*2);
        const double texV = w*vertexUvs.get(a*2+1) + u*vertexUvs.get(b*2+1) + v*vertexUvs.get(c*2+1);
        if (java::Double::isFinite(texU) && java::Double::isFinite(texV)) {
            hitRef->setU(texU); hitRef->setV(texV); hitRef->markDetailAvailable(RayHit::DETAIL_UV);
        }
    }
}

RayFirstHitStatus TriangleMesh::queryFirstHit(const Ray& ray, const RayCrossingQuery& query,
    RayHit* hitRef, RayBoundary* boundaryRef) const
{
    if (hitRef) hitRef->clear();
    if (boundaryRef) *boundaryRef = RayBoundary();
    if (triangleIndexes.size() % 3 != 0 || vertexPositions.size() % 3 != 0)
        return RayFirstHitStatus::Indeterminate;
    double t = 0, u = 0, v = 0;
    if (getNumTriangles() == 0) {
        const Vector3Dd zero;
        return Triangle::queryIntersection(ray, zero, zero, zero, query, t, u, v);
    }
    int best = -1;
    double bestT = 0, bestU = 0, bestV = 0;
    Vector3Dd bestP0, bestP1, bestP2;
    for (int i = 0; i < getNumTriangles(); ++i) {
        Vector3Dd p0, p1, p2;
        if (!getTrianglePoints(i, p0, p1, p2)) return RayFirstHitStatus::Indeterminate;
        const RayFirstHitStatus status = Triangle::queryIntersection(ray, p0, p1, p2, query, t, u, v);
        if (status != RayFirstHitStatus::Hit && status != RayFirstHitStatus::Miss) return status;
        if (status == RayFirstHitStatus::Hit && (best < 0 || t < bestT)) {
            best = i; bestT = t; bestU = u; bestV = v; bestP0 = p0; bestP1 = p1; bestP2 = p2;
        }
    }
    if (best < 0) return RayFirstHitStatus::Miss;
    const Vector3Dd point = ray.getOrigin().add(ray.getDirection().multiply(bestT));
    if (!java::Double::isFinite(point.x()) || !java::Double::isFinite(point.y()) ||
        !java::Double::isFinite(point.z())) return RayFirstHitStatus::Indeterminate;
    if (boundaryRef) *boundaryRef = RayBoundary(bestT, this, false, best);
    if (hitRef) {
        hitRef->setHitDistance(bestT);
        if (hitRef->shouldStoreRay()) hitRef->setRay(ray.withT(bestT));
        fillTypedDetail(ray, bestT, best, bestU, bestV, bestP0, bestP1, bestP2, false, hitRef);
    }
    return RayFirstHitStatus::Hit;
}

RayFirstHitStatus TriangleMesh::querySurfaceDetail(const Ray& ray, const RayBoundary& boundary,
    RayHit* hitRef) const
{
    if (hitRef) hitRef->clear();
    if (!hitRef || boundary.getGeometry() != this || boundary.getSurfaceIndex() < 0 ||
        boundary.getSurfaceIndex() >= getNumTriangles() || !java::Double::isFinite(boundary.getT()))
        return RayFirstHitStatus::InvalidInput;
    if (boundary.getInstanceCount() != 0) return RayFirstHitStatus::Unsupported;
    const int face = (int)boundary.getSurfaceIndex();
    Vector3Dd p0, p1, p2;
    if (!getTrianglePoints(face, p0, p1, p2)) return RayFirstHitStatus::Indeterminate;
    double t = 0, u = 0, v = 0;
    const RayFirstHitStatus status = Triangle::queryIntersection(ray, p0, p1, p2,
        RayCrossingQuery(boundary.getT(), boundary.getT()), t, u, v);
    if (status != RayFirstHitStatus::Hit) return status;
    const Vector3Dd point = ray.getOrigin().add(ray.getDirection().multiply(t));
    if (!java::Double::isFinite(point.x()) || !java::Double::isFinite(point.y()) ||
        !java::Double::isFinite(point.z())) return RayFirstHitStatus::Indeterminate;
    hitRef->setHitDistance(t);
    if (hitRef->shouldStoreRay()) hitRef->setRay(ray.withT(t));
    fillTypedDetail(ray, t, face, u, v, p0, p1, p2, boundary.isNormalReversed(), hitRef);
    return RayFirstHitStatus::Hit;
}

RayCrossingSupport TriangleMesh::emitRayCrossings(const Ray& ray, const RayCrossingQuery& query,
    RayCrossingSink& sink) const
{
    if (triangleIndexes.size() % 3 != 0 || vertexPositions.size() % 3 != 0)
        return RayCrossingSupport::Indeterminate;
    java::ArrayList<double> depths;
    java::ArrayList<int> faces;
    double t = 0, u = 0, v = 0;
    if (getNumTriangles() == 0) {
        const Vector3Dd zero;
        const RayFirstHitStatus status = Triangle::queryIntersection(ray, zero, zero, zero, query, t, u, v);
        if (status == RayFirstHitStatus::Unsupported) return RayCrossingSupport::Unsupported;
        if (status == RayFirstHitStatus::InvalidInput) return RayCrossingSupport::InvalidInput;
        if (status == RayFirstHitStatus::Indeterminate) return RayCrossingSupport::Indeterminate;
        return RayCrossingSupport::Supported;
    }
    for (int i = 0; i < getNumTriangles(); ++i) {
        Vector3Dd p0, p1, p2;
        if (!getTrianglePoints(i, p0, p1, p2)) return RayCrossingSupport::Indeterminate;
        const RayFirstHitStatus status = Triangle::queryIntersection(ray, p0, p1, p2, query, t, u, v);
        if (status == RayFirstHitStatus::Unsupported) return RayCrossingSupport::Unsupported;
        if (status == RayFirstHitStatus::InvalidInput) return RayCrossingSupport::InvalidInput;
        if (status == RayFirstHitStatus::Indeterminate) return RayCrossingSupport::Indeterminate;
        if (status == RayFirstHitStatus::Hit) {
            const Vector3Dd point = ray.getOrigin().add(ray.getDirection().multiply(t));
            if (!java::Double::isFinite(point.x()) || !java::Double::isFinite(point.y()) ||
                !java::Double::isFinite(point.z())) return RayCrossingSupport::Indeterminate;
            long int at = 0;
            while (at < depths.size() && depths.get(at) <= t) ++at;
            if (at == depths.size()) { depths.add(t); faces.add(i); }
            else { depths.add(at, t); faces.add(at, i); }
        }
    }
    for (long int i = 0; i < depths.size(); ++i) {
        RayCrossing event(depths.get(i), this, RayCrossing::Kind::Unclassified);
        event.setSurfaceIndex(faces.get(i));
        sink.crossing(event);
    }
    return RayCrossingSupport::Supported;
}

void TriangleMesh::prepareAccelerationStructure(TriangleMeshAccelerationMethod method)
{
    // Done here, single threaded, instead of lazily from the tracing threads.
    if ((int)triangleNormals.size() < getNumTriangles()*3) calculateNormals();
    if (method == TriangleMeshAccelerationMethod::BRUTE_FORCE) {
        if (accelerationStructure.get() != 0) accelerationStructure.reset(0);
        return;
    }
    /// BORROW: result of `TriangleAccelerationStructureSlot::get`; valid in this function; never
    /// deleted here.
    const TriangleAccelerationStructure* currentRef = accelerationStructure.get();
    if (currentRef != 0 && currentRef->getMethod() == method &&
        currentRef->matches(getNumVertices(), getNumTriangles())) return;
    /// OWN: handed to `structure`.
    TriangleAccelerationStructure* structure = TriangleAccelerationStructure::create(method);
    if (structure != 0) {
        structure->setArrayAllocator(arrayAllocatorRef);
        structure->build(vertexPositions, triangleIndexes);
    }
    accelerationStructure.reset(structure);
}

void TriangleMesh::releaseAccelerationStructure() { accelerationStructure.reset(0); }

/// BORROW: `allocatorRef`: valid during the call; never deleted here.
static void moveDoubles(ArrayAllocator *allocatorRef, java::ArrayList<double> &values)
{
    java::ArrayList<double> moved;
    allocatorRef->allocateFloat64(moved, values.size());
    for (long int i = 0; i < values.size(); i++) {
        moved.get(i) = values.get(i);
    }
    values = moved;
}

void TriangleMesh::setArrayAllocator(ArrayAllocator *inArrayAllocatorRef)
{
    arrayAllocatorRef = inArrayAllocatorRef;
    moveDoubles(arrayAllocatorRef, vertexPositions);
    moveDoubles(arrayAllocatorRef, vertexNormals);
    moveDoubles(arrayAllocatorRef, vertexBinormals);
    moveDoubles(arrayAllocatorRef, vertexTangents);
    moveDoubles(arrayAllocatorRef, vertexColors);
    moveDoubles(arrayAllocatorRef, vertexUvs);
    moveDoubles(arrayAllocatorRef, triangleNormals);
    java::ArrayList<int> movedIndexes;
    arrayAllocatorRef->allocateInt32(movedIndexes, triangleIndexes.size());
    for (long int i = 0; i < triangleIndexes.size(); i++) {
        movedIndexes.get(i) = triangleIndexes.get(i);
    }
    triangleIndexes = movedIndexes;
}

ArrayAllocator *TriangleMesh::getArrayAllocator() const
{
    return arrayAllocatorRef;
}

static int sizeOf(const java::ArrayList<double> &values)
{
    return (int)values.size() * Entity::DOUBLE_SIZE_IN_BYTES;
}

int TriangleMesh::getSizeInBytes() const
{
    int size = 17 * POINTER_SIZE_IN_BYTES + BYTE_SIZE_IN_BYTES;
    size += sizeOf(vertexPositions) + sizeOf(vertexNormals) +
        sizeOf(vertexBinormals) + sizeOf(vertexTangents) +
        sizeOf(vertexColors) + sizeOf(vertexUvs) + sizeOf(triangleNormals);
    size += (int)triangleIndexes.size() * INT_SIZE_IN_BYTES;
    size += (int)vertexSelections.size() * BYTE_SIZE_IN_BYTES;
    /// BORROW: result of `TriangleAccelerationStructureSlot::get`; valid in this function; never
    /// deleted here.
    const TriangleAccelerationStructure *structureRef = accelerationStructure.get();
    if ( structureRef != nullptr ) {
        size += structureRef->getSizeInBytes();
    }
    return size;
}

const TriangleAccelerationStructure* TriangleMesh::getAccelerationStructure() const
{
    return accelerationStructure.get();
}

bool TriangleMesh::getPreparedMinMax(double* outMinMaxRef) const
{
    /// BORROW: result of `TriangleAccelerationStructureSlot::get`; valid in this function; never
    /// deleted here.
    const TriangleAccelerationStructure* structureRef = accelerationStructure.get();
    if (structureRef == 0 || !structureRef->matches(getNumVertices(), getNumTriangles())) return false;
    structureRef->getVertexBounds(outMinMaxRef);
    return true;
}

Ray* TriangleMesh::doIntersectionFirstHit(const Ray& inOut_Ray) const
{
    RayHit hit;
    if (doIntersectionFirstHit(inOut_Ray, &hit) && hit.getRay() != 0) return new Ray(*hit.getRay());
    return 0;
}

void TriangleMesh::interpolateTriangleData(int tri, double u, double v, RayHit* outHitRef, const Vector3Dd& rayDirection) const
{
    if (outHitRef == 0) return;
    int i0 = triangleIndexes.get(tri*3), i1 = triangleIndexes.get(tri*3+1), i2 = triangleIndexes.get(tri*3+2);
    double w = 1.0 - u - v;

    if (outHitRef->needsNormal()) {
        if ((int)vertexNormals.size() >= getNumVertices()*3 && (int)vertexUvs.size() >= getNumVertices()*2) {
            Vector3Dd n(
                w*vertexNormals.get(i0*3) + u*vertexNormals.get(i1*3) + v*vertexNormals.get(i2*3),
                w*vertexNormals.get(i0*3+1) + u*vertexNormals.get(i1*3+1) + v*vertexNormals.get(i2*3+1),
                w*vertexNormals.get(i0*3+2) + u*vertexNormals.get(i1*3+2) + v*vertexNormals.get(i2*3+2));
            outHitRef->setNormal(n.normalized());
        }
        else {
            outHitRef->setNormal(faceNormal(tri).normalized());
        }
        if (outHitRef->getNormal().dotProduct(rayDirection) >= 0) outHitRef->setNormal(outHitRef->getNormal().multiply(-1));
    }

    if (outHitRef->needsTextureCoordinates() && (int)vertexUvs.size() >= getNumVertices()*2) {
        outHitRef->setU(w*vertexUvs.get(i0*2) + u*vertexUvs.get(i1*2) + v*vertexUvs.get(i2*2));
        outHitRef->setV(w*vertexUvs.get(i0*2+1) + u*vertexUvs.get(i1*2+1) + v*vertexUvs.get(i2*2+1));
    }
}

/*
Index of the material or texture of a triangle in a table of ranges: row i is
the pair {end, index}, for the triangles from the end of the row i-1 (0 for
the first row) up to end-1.
@return the index, or -1 if the triangle is after the last range
*/
static int findRangeIndex(const java::ArrayList< java::ArrayList<int> >& ranges, int triangleIndex)
{
    for (long int i = 0; i < ranges.size(); i++) {
        if (ranges.get(i).size() >= 2 && triangleIndex < ranges.get(i).get(0)) return ranges.get(i).get(1);
    }
    return -1;
}

int TriangleMesh::getMaterialIndexOfTriangle(int triangleIndex) const
{
    if (materials.size() == 0) return -1;
    const int index = findRangeIndex(materialRanges, triangleIndex);
    return index >= 0 && index < (int)materials.size() ? index : 0;
}

Image* TriangleMesh::getTextureOfTriangle(int triangleIndex) const
{
    // Texture indexes start at 1: 0 is for triangles without texture
    const int index = findRangeIndex(textureRanges, triangleIndex) - 1;
    return index >= 0 && index < (int)textures.size() ? textures.get(index) : 0;
}

bool TriangleMesh::doIntersectionInternal(const Ray& inRay, RayHit* outHitRef, int* outTriangleIndexRef,
    RayQueryWorkspace* workspaceRef) const
{
    if (getNumTriangles() == 0) {
        if (outHitRef != 0) outHitRef->setTriangleIndex(-1);
        if (outTriangleIndexRef != 0) *outTriangleIndexRef = -1;
        return false;
    }

    double bestT = 1e308;
    int bestTri = -1;
    double bestU = 0, bestV = 0;
    bool found;

    /// BORROW: result of `TriangleAccelerationStructureSlot::get`; valid in this function; never
    /// deleted here.
    const TriangleAccelerationStructure* structureRef = accelerationStructure.get();
    if (structureRef != 0 && structureRef->matches(getNumVertices(), getNumTriangles())) {
        found = structureRef->firstHit(inRay, vertexPositions, triangleIndexes,
            bestT, bestU, bestV, bestTri, workspaceRef);
    }
    else {
        found = TriangleAccelerationStructure::firstHitBruteForce(inRay,
            vertexPositions, triangleIndexes, bestT, bestU, bestV, bestTri,
            workspaceRef);
    }

    if (!found) {
        if (outHitRef != 0) outHitRef->setTriangleIndex(-1);
        if (outTriangleIndexRef != 0) *outTriangleIndexRef = -1;
        return false;
    }
    if (outTriangleIndexRef != 0) *outTriangleIndexRef = bestTri;
    if (outHitRef != 0) fillTriangleHit(inRay, bestTri, bestT, bestU, bestV, outHitRef);
    return true;
}

/*
Surface data of a hit on a known triangle, at distance t and barycentric
coordinates (u, v) along inRay.
*/
void TriangleMesh::fillTriangleHit(const Ray& inRay, int triangle, double t, double u, double v, RayHit* outHitRef) const
{
    outHitRef->setTriangleIndex(triangle);
    outHitRef->setRay(inRay.withT(t));
    outHitRef->setPoint(inRay.getOrigin().add(inRay.getDirection().multiply(t)));
    outHitRef->setNormal(faceNormal(triangle).normalized());
    outHitRef->setTangent(Vector3Dd());
    outHitRef->setU(0);
    outHitRef->setV(0);
    interpolateTriangleData(triangle, u, v, outHitRef, inRay.getDirection());
    outHitRef->setMaterialIndex(getMaterialIndexOfTriangle(triangle));
}

bool TriangleMesh::doIntersectionFirstHit(const Ray& inRay, RayHit* outHitRef) const
{
    return doIntersectionInternal(inRay, outHitRef, 0, nullptr);
}

bool TriangleMesh::doIntersectionFirstHit(const Ray& inRay, RayHit* outHitRef,
    RayQueryWorkspace* workspaceRef) const
{
    return doIntersectionInternal(inRay, outHitRef, 0, workspaceRef);
}

bool TriangleMesh::doIntersectionFirstHit(const Ray& inRay, RayHit* outHitRef, int* outTriangleIndexRef,
    RayQueryWorkspace* workspaceRef) const
{
    return doIntersectionInternal(inRay, outHitRef, outTriangleIndexRef, workspaceRef);
}

/*
Check the general interface contract in superclass method
Geometry.doExtraInformation. When outData carries the triangle of the
first-hit query (RayHit::getTriangleIndex) only that triangle is tested;
otherwise, or if the ray misses it, the first-hit query runs again. The
triangle test is the one of every acceleration structure
(Triangle::intersectRay), so both ways give the same data.
*/
void TriangleMesh::doExtraInformation(const Ray& inRay, double inT, RayHit* outDataRef) const
{
    if (outDataRef == 0) return;
    const Ray ray = inRay.withT(inT);
    RayHit hit;
    const int triangle = outDataRef->getTriangleIndex();
    double t, u, v;
    if (triangle >= 0 && triangle < getNumTriangles() &&
        TriangleAccelerationStructure::testTriangle(ray, vertexPositions, triangleIndexes, triangle, t, u, v)) {
        fillTriangleHit(ray, triangle, t, u, v, &hit);
        outDataRef->clone(hit);
        return;
    }
    if (doIntersectionFirstHit(ray, &hit)) outDataRef->clone(hit);
}

int TriangleMesh::doContainmentTest(const Vector3Dd& p, double distanceTolerance)
{
    for (int i = 0; i < getNumTriangles(); i++) {
        Vector3Dd p0(vertexPositions.get(3*triangleIndexes.get(3*i+0)+0), vertexPositions.get(3*triangleIndexes.get(3*i+0)+1), vertexPositions.get(3*triangleIndexes.get(3*i+0)+2));
        Vector3Dd p1(vertexPositions.get(3*triangleIndexes.get(3*i+1)+0), vertexPositions.get(3*triangleIndexes.get(3*i+1)+1), vertexPositions.get(3*triangleIndexes.get(3*i+1)+2));
        Vector3Dd p2(vertexPositions.get(3*triangleIndexes.get(3*i+2)+0), vertexPositions.get(3*triangleIndexes.get(3*i+2)+1), vertexPositions.get(3*triangleIndexes.get(3*i+2)+2));
        int status = Triangle::containmentTest(p0, p1, p2, p, distanceTolerance);
        if (status != OUTSIDE) return LIMIT;
    }
    return OUTSIDE;
}

double* TriangleMesh::getMinMax() const { return calculateMinMaxPositions(); }

TriangleMeshGroup* TriangleMesh::exportToTriangleMeshGroup()
{
    /// OWN: returned to the caller.
    TriangleMeshGroup* g = new TriangleMeshGroup();
    g->addMesh(*this);
    return g;
}

/*
This method does the following:
1. Detect all triangles with "incorrect" vertex indices and removes them.
2. Detect all vertices without incident triangles.
3. Reacomodate mesh representation arrays to fit the new situation. This
   can imply that some triangle indices gets updated.
The attributes of the remaining vertices and triangles, and the material and
texture ranges, are kept.
*/
void TriangleMesh::compact()
{
    accelerationStructure.reset(0);

    int n = getNumVertices();
    int nt = getNumTriangles();
    int i;
    int j;
    int k;

    // Valid triangles, and vertices they use
    java::ArrayList<bool> used;
    used.ensureCapacity((long int)n);
    for (i = 0; i < n; i++) used.add(false);

    // Number of valid triangles before each triangle, and their total
    java::ArrayList<int> triangleMap;
    triangleMap.ensureCapacity((long int)nt + 1);
    j = 0;
    for (i = 0; i < nt; i++) {
        int a = triangleIndexes.get(3*i+0);
        int b = triangleIndexes.get(3*i+1);
        int c = triangleIndexes.get(3*i+2);
        triangleMap.add(j);
        if (a >= 0 && a < n && b >= 0 && b < n && c >= 0 && c < n) {
            used.get(a) = true;
            used.get(b) = true;
            used.get(c) = true;
            j++;
        }
    }
    triangleMap.add(j);

    // New index of each vertex
    java::ArrayList<int> map;
    map.ensureCapacity((long int)n);
    j = 0;
    for (i = 0; i < n; i++) map.add(used.get(i) ? j++ : -1);

    compactVertexArray(vertexPositions, 3, used, j);
    compactVertexArray(vertexNormals, 3, used, j);
    compactVertexArray(vertexBinormals, 3, used, j);
    compactVertexArray(vertexTangents, 3, used, j);
    compactVertexArray(vertexColors, 3, used, j);
    compactVertexArray(vertexUvs, 2, used, j);

    java::ArrayList<bool> oldSelections = vertexSelections;
    vertexSelections.clear();
    for (i = 0; i < n && i < (int)oldSelections.size(); i++) {
        if (used.get(i)) vertexSelections.add(oldSelections.get(i));
    }

    // New triangle arrays
    java::ArrayList<int> oldIndexes = triangleIndexes;
    java::ArrayList<double> oldNormals = triangleNormals;
    initTriangleArrays(triangleMap.get(nt));
    for (i = 0; i < nt; i++) {
        j = triangleMap.get(i);
        // Is this triangle not copied?
        if (triangleMap.get(i+1) == j) continue;
        for (k = 0; k < 3; k++) {
            triangleIndexes.get(3*j+k) = map.get(oldIndexes.get(3*i+k));
            if (3*i+k < (int)oldNormals.size()) triangleNormals.get(3*j+k) = oldNormals.get(3*i+k);
        }
    }
    moveRanges(materialRanges, triangleMap);
    moveRanges(textureRanges, triangleMap);
}

/*
Keeps the attributes of the used vertices (`n` of them), with `size` numbers
per vertex. The array is emptied if it has not the attributes of all vertices.
*/
void TriangleMesh::compactVertexArray(java::ArrayList<double>& values, int size,
                                      const java::ArrayList<bool>& used, int n)
{
    if (values.size() != size*used.size()) {
        values.clear();
        return;
    }

    java::ArrayList<double> oldValues = values;
    long int j = 0;
    arrayAllocatorRef->allocateFloat64(values, (long int)size*n);
    for (long int i = 0; i < used.size(); i++) {
        if (!used.get(i)) continue;
        for (int k = 0; k < size; k++) values.get(j++) = oldValues.get(size*i+k);
    }
}

/*
@param triangleMap new position of each old triangle, and, at the end, the new
number of triangles
*/
void TriangleMesh::moveRanges(java::ArrayList< java::ArrayList<int> >& ranges, const java::ArrayList<int>& triangleMap)
{
    for (long int i = 0; i < ranges.size(); i++) {
        if (ranges.get(i).size() == 0) continue;
        int end = ranges.get(i).get(0);
        if (end < 0) end = 0;
        if (end > (int)triangleMap.size() - 1) end = (int)triangleMap.size() - 1;
        ranges.get(i).get(0) = triangleMap.get(end);
    }
}

void TriangleMesh::removeSelectedVertices()
{
    accelerationStructure.reset(0);
    if (vertexSelections.size() == 0) return;

    vertexNormals.clear();
    vertexBinormals.clear();
    vertexTangents.clear();

    int n = getNumVertices();
    for (int i = 0; i < (int)triangleIndexes.size()/3; i++) {
        int a = triangleIndexes.get(3*i+0);
        int b = triangleIndexes.get(3*i+1);
        int c = triangleIndexes.get(3*i+2);
        if (a < 0 || a >= n || b < 0 || b >= n || c < 0 || c >= n ||
            vertexSelections.get(a) || vertexSelections.get(b) || vertexSelections.get(c)) {
            triangleIndexes.get(3*i+0) = -1;
            triangleIndexes.get(3*i+1) = -1;
            triangleIndexes.get(3*i+2) = -1;
        }
    }

    compact();
    vertexSelections.clear();
    calculateNormals();
}

/*
@param cutEdges pairs of old vertices, one for each new vertex
@param cutParameters position of each new vertex in its pair, from 0 at the
first vertex to 1 at the second one
The interpolated attributes of the new vertices are added at the end. The
array is emptied if it has not the attributes of the `n` old vertices.
*/
void TriangleMesh::appendCutVertices(java::ArrayList<double>& values, int size, int n,
                                     const java::ArrayList<int>& cutEdges,
                                     const java::ArrayList<double>& cutParameters)
{
    if (values.size() != (long int)size*n) {
        values.clear();
        return;
    }

    java::ArrayList<double> oldValues = values;
    long int i;
    arrayAllocatorRef->allocateFloat64(values, size*(n + cutParameters.size()));
    for (i = 0; i < oldValues.size(); i++) values.get(i) = oldValues.get(i);
    for (i = 0; i < cutParameters.size(); i++) {
        double t = cutParameters.get(i);
        for (int k = 0; k < size; k++) {
            double a = oldValues.get((long int)size*cutEdges.get(2*i) + k);
            double b = oldValues.get((long int)size*cutEdges.get(2*i+1) + k);
            values.get(size*(n+i) + k) = a + (b - a)*t;
        }
    }
}

/*
Given current mesh and a plane p, this method modifies the current mesh,
leaving on it only the triangles which lies on the INSIDE part of the plane
`p`. For triangles cutting the plane, new triangles are generated, with the
same orientation, colors, texture coordinates, material and texture. Triangles
on the plane are kept, except the ones with the normal of the plane. The
normals are calculated again, and the tangents and binormals are removed.
@param p
*/
void TriangleMesh::slice(InfinitePlane& p)
{
    accelerationStructure.reset(0);

    int nv = getNumVertices();
    int nt = getNumTriangles();
    int i;
    int k;
    Vector3Dd corners[3];
    int sides[3];
    int part[4];
    // Number of new triangles before each old triangle, and their total
    java::ArrayList<int> triangleMap;
    java::ArrayList<int> newTriangles;
    java::ArrayList<int> cutEdges;
    java::ArrayList<double> cutParameters;

    // Clip each triangle
    for (i = 0; i < nt; i++) {
        int numInside = 0;
        int numOutside = 0;
        int numCorners = 0;

        triangleMap.add((int)(newTriangles.size()/3));
        if (!getTrianglePoints(i, corners[0], corners[1], corners[2])) continue;
        for (k = 0; k < 3; k++) {
            sides[k] = p.doContainmentTestHalfSpace(corners[k], VSDK::EPSILON);
            if (sides[k] == INSIDE) numInside++;
            if (sides[k] == OUTSIDE) numOutside++;
        }
        if (numInside == 0 && numOutside > 0) continue;
        if (numInside == 0 && corners[1].subtract(corners[0])
                .crossProduct(corners[2].subtract(corners[0]))
                .dotProduct(p.getNormal()) > 0) continue;

        for (k = 0; k < 3; k++) {
            int next = (k+1) % 3;

            if (sides[k] != OUTSIDE) part[numCorners++] = triangleIndexes.get(3*i+k);
            if ((sides[k] == INSIDE && sides[next] == OUTSIDE) ||
                (sides[k] == OUTSIDE && sides[next] == INSIDE)) {
                // Always from the inside to the outside, so the two triangles
                // of an edge are cut at the same point
                int in = sides[k] == INSIDE ? k : next;
                int out = sides[k] == INSIDE ? next : k;
                double din = p.pointDistance(corners[in]);
                double dout = p.pointDistance(corners[out]);

                part[numCorners++] = nv + (int)cutParameters.size();
                cutEdges.add(triangleIndexes.get(3*i+in));
                cutEdges.add(triangleIndexes.get(3*i+out));
                cutParameters.add(din / (din - dout));
            }
        }
        for (k = 2; k < numCorners; k++) {
            newTriangles.add(part[0]);
            newTriangles.add(part[k-1]);
            newTriangles.add(part[k]);
        }
    }
    triangleMap.add((int)(newTriangles.size()/3));

    // Build the new arrays
    appendCutVertices(vertexPositions, 3, nv, cutEdges, cutParameters);
    appendCutVertices(vertexColors, 3, nv, cutEdges, cutParameters);
    appendCutVertices(vertexUvs, 2, nv, cutEdges, cutParameters);
    vertexNormals.clear();
    vertexBinormals.clear();
    vertexTangents.clear();
    vertexSelections.clear();
    initTriangleArrays(triangleMap.get(nt));
    for (i = 0; i < (int)newTriangles.size(); i++) triangleIndexes.get(i) = newTriangles.get(i);
    moveRanges(materialRanges, triangleMap);
    moveRanges(textureRanges, triangleMap);

    compact();
    calculateNormals();
}

static java::String doubleToStr(double val) {
    char buf[64];
    snprintf(buf, sizeof(buf), "%g", val);
    return java::String(buf);
}

static java::String intToStr(int val) {
    char buf[32];
    snprintf(buf, sizeof(buf), "%d", val);
    return java::String(buf);
}

java::String TriangleMesh::toString() const
{
    java::String msg;
    msg += "- TriangleMesh ------------------------------------------------------------\n";
    msg += "  - Number of triangles:";
    msg += intToStr(getNumTriangles());
    msg += "\n";
    msg += "  - Number of vertexes:";
    msg += intToStr(getNumVertices());
    msg += "\n";

    /// BORROW: this object; valid in this function; never deleted here.
    TriangleMesh* selfRef = const_cast<TriangleMesh*>(this);
    /// OWN: deleted in this function.
    double* mm = selfRef->getMinMax();
    msg += "  - MINMAX: (";
    msg += doubleToStr(mm[0]);
    msg += ", ";
    msg += doubleToStr(mm[1]);
    msg += ", ";
    msg += doubleToStr(mm[2]);
    msg += ") - (";
    msg += doubleToStr(mm[3]);
    msg += ", ";
    msg += doubleToStr(mm[4]);
    msg += ", ";
    msg += doubleToStr(mm[5]);
    msg += ")\n";
    delete [] mm;

    if (materials.size() == 0) msg += "  - No materials available!\n";
    else {
        msg += "  - ";
        msg += intToStr((int)materials.size());
        msg += " materials\n";
    }

    if (materialRanges.size() == 0) msg += "  - No material ranges association table available!\n";
    else {
        msg += "  - ";
        msg += intToStr((int)materialRanges.size());
        msg += " material spans:\n";
        for (long int i = 0; i < materialRanges.size(); i++) {
            java::ArrayList<int> mr = materialRanges.get(i);
            if (mr.size() >= 2) {
                msg += "    . ";
                msg += intToStr(mr.get(0));
                msg += " -> ";
                msg += intToStr(mr.get(1));
                msg += "\n";
            }
        }
    }

    if (textures.size() == 0) msg += "  - No textures available!\n";
    else {
        msg += "  - ";
        msg += intToStr((int)textures.size());
        msg += " textures\n";
    }

    if (textureRanges.size() == 0) msg += "  - No texture ranges association table available!\n";
    else {
        msg += "  - ";
        msg += intToStr((int)textureRanges.size());
        msg += " texture spans:\n";
        for (long int i = 0; i < textureRanges.size(); i++) {
            java::ArrayList<int> tr = textureRanges.get(i);
            if (tr.size() >= 2) {
                msg += "    . ";
                msg += intToStr(tr.get(0));
                msg += " -> ";
                msg += intToStr(tr.get(1));
                msg += "\n";
            }
        }
    }

    msg += "---------------------------------------------------------------------------\n";
    return msg;
}
