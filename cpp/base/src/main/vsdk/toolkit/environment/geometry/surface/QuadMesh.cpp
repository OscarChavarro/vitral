#include <cstdio>

#include "java/lang/Double.h"
#include "java/lang/Math.h"
#include "java/lang/String.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"
#include "vsdk/toolkit/environment/geometry/element/RayHit.h"
#include "vsdk/toolkit/environment/geometry/element/GeometryBounds.h"
#include "vsdk/toolkit/environment/geometry/element/Vertex.h"
#include "vsdk/toolkit/environment/geometry/surface/QuadMesh.h"
#include "vsdk/toolkit/environment/geometry/surface/TriangleMesh.h"
#include "vsdk/toolkit/environment/geometry/surface/TriangleMeshGroup.h"
QuadMesh::QuadMesh() : name("default")
{
}

java::String QuadMesh::getName() const
{
    return name;
}

void QuadMesh::setName(const java::String& inName)
{
    name = inName;
}

void QuadMesh::getVertexAt(int i, Vertex& vertex) const
{
    vertex.setPosition(Vector3Dd(vertexPositions.get(3*i), vertexPositions.get(3*i+1), vertexPositions.get(3*i+2)));
    if ((int)vertexNormals.size() >= (i+1)*3) {
        vertex.setUnnormalizedNormal(Vector3Dd(vertexNormals.get(3*i), vertexNormals.get(3*i+1), vertexNormals.get(3*i+2)));
    }
    if ((int)vertexBinormals.size() >= (i+1)*3) {
        vertex.setBinormal(Vector3Dd(vertexBinormals.get(3*i), vertexBinormals.get(3*i+1), vertexBinormals.get(3*i+2)));
    }
    if ((int)vertexTangents.size() >= (i+1)*3) {
        vertex.setTangent(Vector3Dd(vertexTangents.get(3*i), vertexTangents.get(3*i+1), vertexTangents.get(3*i+2)));
    }
    if ((int)vertexUvs.size() >= (i+1)*2) {
        vertex.setU(vertexUvs.get(2*i));
        vertex.setV(vertexUvs.get(2*i+1));
    }
}

void QuadMesh::initVertexPositionsArray(int n)
{
    vertexPositions.clear(); vertexPositions.ensureCapacity((long int)n*3);
    for (long int i = 0; i < (long int)n*3; i++) vertexPositions.add(0.0);
    incidentQuadsPerVertexArray.clear(); incidentQuadsPerVertexArray.ensureCapacity((long int)n);
    for (long int i = 0; i < (long int)n; i++) incidentQuadsPerVertexArray.add(java::ArrayList<int>());
}

void QuadMesh::initVertexColorsArray()
{
    long int nn = (long int)getNumVertices()*3;
    vertexColors.clear(); vertexColors.ensureCapacity(nn);
    for (long int i = 0; i < nn; i++) vertexColors.add(0.0);
}

void QuadMesh::initVertexNormalsArray()
{
    long int nn = (long int)getNumVertices()*3;
    vertexNormals.clear(); vertexNormals.ensureCapacity(nn);
    for (long int i = 0; i < nn; i++) vertexNormals.add(0.0);
}

void QuadMesh::setVertexes(const java::ArrayList<Vertex>& vertexes)
{
    initVertexPositionsArray((int)vertexes.size());
    initVertexNormalsArray();
    for (int i = 0; i < (int)vertexes.size(); i++) {
        Vertex v = vertexes.get(i);
        vertexPositions.get(3*i) = v.getPosition().x();
        vertexPositions.get(3*i+1) = v.getPosition().y();
        vertexPositions.get(3*i+2) = v.getPosition().z();
        vertexNormals.get(3*i) = v.getNormal().x();
        vertexNormals.get(3*i+1) = v.getNormal().y();
        vertexNormals.get(3*i+2) = v.getNormal().z();
    }
}

void QuadMesh::initQuadArrays(int n)
{
    quadIndices.clear(); quadIndices.ensureCapacity((long int)n*4);
    for (long int i = 0; i < (long int)n*4; i++) quadIndices.add(0);
}

void QuadMesh::setVertexAt(int i, const Vertex& vertex)
{
    vertexPositions.get(3*i) = vertex.getPosition().x();
    vertexPositions.get(3*i+1) = vertex.getPosition().y();
    vertexPositions.get(3*i+2) = vertex.getPosition().z();
    if ((int)vertexNormals.size() >= (i+1)*3) {
        vertexNormals.get(3*i) = vertex.getNormal().x();
        vertexNormals.get(3*i+1) = vertex.getNormal().y();
        vertexNormals.get(3*i+2) = vertex.getNormal().z();
    }
    if ((int)vertexBinormals.size() >= (i+1)*3) {
        vertexBinormals.get(3*i) = vertex.getBinormal().x();
        vertexBinormals.get(3*i+1) = vertex.getBinormal().y();
        vertexBinormals.get(3*i+2) = vertex.getBinormal().z();
    }
    if ((int)vertexTangents.size() >= (i+1)*3) {
        vertexTangents.get(3*i) = vertex.getTangent().x();
        vertexTangents.get(3*i+1) = vertex.getTangent().y();
        vertexTangents.get(3*i+2) = vertex.getTangent().z();
    }
    if ((int)vertexUvs.size() >= (i+1)*2) {
        vertexUvs.get(2*i) = vertex.getU();
        vertexUvs.get(2*i+1) = vertex.getV();
    }
}

void QuadMesh::setQuadAt(int i, int p0, int p1, int p2, int p3)
{
    quadIndices.get(4*i) = p0;
    quadIndices.get(4*i+1) = p1;
    quadIndices.get(4*i+2) = p2;
    quadIndices.get(4*i+3) = p3;
}

int QuadMesh::getNumVertices() const
{
    return (int)vertexPositions.size()/3;
}

int QuadMesh::getNumQuads() const
{
    return (int)quadIndices.size()/4;
}

java::ArrayList<double>& QuadMesh::getVertexPositions() { return vertexPositions; }
java::ArrayList<double>& QuadMesh::getVertexNormals() { return vertexNormals; }
java::ArrayList<double>& QuadMesh::getVertexBinormals() { return vertexBinormals; }
java::ArrayList<double>& QuadMesh::getVertexTangents() { return vertexTangents; }
java::ArrayList<double>& QuadMesh::getVertexColors() { return vertexColors; }
java::ArrayList<double>& QuadMesh::getVertexUvs() { return vertexUvs; }
java::ArrayList<int>& QuadMesh::getQuadIndices() { return quadIndices; }

void QuadMesh::calculateNormals()
{
    initVertexNormalsArray();
    for (int i = 0; i < getNumQuads(); i++) {
        int i0 = quadIndices.get(4*i);
        int i1 = quadIndices.get(4*i+1);
        int i2 = quadIndices.get(4*i+2);
        int i3 = quadIndices.get(4*i+3);
        if (i0 < 0 || i1 < 0 || i2 < 0 || i3 < 0 ||
            i0 >= getNumVertices() || i1 >= getNumVertices() ||
            i2 >= getNumVertices() || i3 >= getNumVertices()) {
            continue;
        }

        Vector3Dd v0(vertexPositions.get(3*i0), vertexPositions.get(3*i0+1), vertexPositions.get(3*i0+2));
        Vector3Dd v1(vertexPositions.get(3*i1), vertexPositions.get(3*i1+1), vertexPositions.get(3*i1+2));
        Vector3Dd v2(vertexPositions.get(3*i2), vertexPositions.get(3*i2+1), vertexPositions.get(3*i2+2));
        Vector3Dd v3(vertexPositions.get(3*i3), vertexPositions.get(3*i3+1), vertexPositions.get(3*i3+2));

        Vector3Dd n1 = v1.subtract(v0).crossProduct(v2.subtract(v0)).normalized();
        Vector3Dd n2 = v2.subtract(v0).crossProduct(v3.subtract(v0)).normalized();
        Vector3Dd n = n1.add(n2).normalized();

        int ids[4] = {i0, i1, i2, i3};
        for (int k = 0; k < 4; k++) {
            int idx = ids[k];
            vertexNormals.get(3*idx) += n.x();
            vertexNormals.get(3*idx+1) += n.y();
            vertexNormals.get(3*idx+2) += n.z();
        }
    }

    for (int i = 0; i < getNumVertices(); i++) {
        Vector3Dd n(vertexNormals.get(3*i), vertexNormals.get(3*i+1), vertexNormals.get(3*i+2));
        n = n.normalized();
        vertexNormals.get(3*i) = n.x();
        vertexNormals.get(3*i+1) = n.y();
        vertexNormals.get(3*i+2) = n.z();
    }
}

double* QuadMesh::calculateMinMaxPositions() const
{
    /// OWN: returned to the caller.
    double* minMax = new double[6];
    if (getNumVertices() == 0) {
        minMax[0] = minMax[1] = minMax[2] = 0.0;
        minMax[3] = minMax[4] = minMax[5] = 0.0;
        return minMax;
    }

    double minX = 1e308, minY = 1e308, minZ = 1e308;
    double maxX = -1e308, maxY = -1e308, maxZ = -1e308;

    for (int i = 0; i < getNumVertices(); i++) {
        double x = vertexPositions.get(3*i);
        double y = vertexPositions.get(3*i+1);
        double z = vertexPositions.get(3*i+2);
        minX = java::Math::min(minX, x);
        minY = java::Math::min(minY, y);
        minZ = java::Math::min(minZ, z);
        maxX = java::Math::max(maxX, x);
        maxY = java::Math::max(maxY, y);
        maxZ = java::Math::max(maxZ, z);
    }

    minMax[0] = minX; minMax[1] = minY; minMax[2] = minZ;
    minMax[3] = maxX; minMax[4] = maxY; minMax[5] = maxZ;
    return minMax;
}

void QuadMesh::getBounds(GeometryBounds& result) const
{
    double minX = 0, minY = 0, minZ = 0, maxX = 0, maxY = 0, maxZ = 0;
    bool first = true;
    for (long int i = 0; i < quadIndices.size(); i++) {
        const int index = quadIndices.get(i);
        if (index < 0 || index >= getNumVertices()) { result.setIndeterminate(); return; }
        const double x = vertexPositions.get(3*index);
        const double y = vertexPositions.get(3*index+1);
        const double z = vertexPositions.get(3*index+2);
        if (!java::Double::isFinite(x) || !java::Double::isFinite(y) || !java::Double::isFinite(z)) {
            result.setIndeterminate(); return;
        }
        if (first) {
            minX = maxX = x; minY = maxY = y; minZ = maxZ = z;
            first = false;
        }
        minX = java::Math::min(minX, x); minY = java::Math::min(minY, y); minZ = java::Math::min(minZ, z);
        maxX = java::Math::max(maxX, x); maxY = java::Math::max(maxY, y); maxZ = java::Math::max(maxZ, z);
    }
    if (first) result.setEmpty();
    else result.setFinite(Vector3Dd(minX, minY, minZ), Vector3Dd(maxX, maxY, maxZ));
}

double* QuadMesh::getMinMax() const
{
    return calculateMinMaxPositions();
}

TriangleMeshGroup* QuadMesh::exportToTriangleMeshGroup() const
{
    TriangleMesh mesh;
    mesh.setName(name);
    mesh.getVertexPositions() = vertexPositions;
    mesh.getVertexNormals() = vertexNormals;
    mesh.getVertexBinormals() = vertexBinormals;
    mesh.getVertexTangents() = vertexTangents;
    mesh.getVertexColors() = vertexColors;
    mesh.getVertexUvs() = vertexUvs;

    mesh.initTriangleArrays(getNumQuads()*2);
    java::ArrayList<int>& tri = mesh.getTriangleIndexes();

    int t = 0;
    for (int i = 0; i < getNumQuads(); i++) {
        int p0 = quadIndices.get(4*i);
        int p1 = quadIndices.get(4*i+1);
        int p2 = quadIndices.get(4*i+2);
        int p3 = quadIndices.get(4*i+3);
        tri.get(3*t) = p0; tri.get(3*t+1) = p1; tri.get(3*t+2) = p2; t++;
        tri.get(3*t) = p0; tri.get(3*t+1) = p2; tri.get(3*t+2) = p3; t++;
    }
    mesh.calculateNormals();

    /// OWN: returned to the caller.
    TriangleMeshGroup* g = new TriangleMeshGroup();
    g->addMesh(mesh);
    return g;
}

Ray* QuadMesh::doIntersectionFirstHit(const Ray& inOut_Ray) const
{
    /// OWN: deleted in this function.
    TriangleMeshGroup* g = exportToTriangleMeshGroup();
    /// OWN: returned to the caller.
    Ray* out = g->doIntersectionFirstHit(inOut_Ray);
    delete g;
    return out;
}

bool QuadMesh::doIntersectionFirstHit(const Ray& inRay, RayHit* outHitRef) const
{
    /// OWN: deleted in this function.
    TriangleMeshGroup* g = exportToTriangleMeshGroup();
    bool out = g->doIntersectionFirstHit(inRay, outHitRef);
    delete g;
    return out;
}

void QuadMesh::doExtraInformation(const Ray& inRay, double inT, RayHit* outDataRef) const
{
    /// OWN: deleted in this function.
    TriangleMeshGroup* g = exportToTriangleMeshGroup();
    g->doExtraInformation(inRay, inT, outDataRef);
    delete g;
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

java::String QuadMesh::toString() const
{
    java::String msg;
    /// BORROW: this object; valid in this function; never deleted here.
    QuadMesh* selfRef = const_cast<QuadMesh*>(this);
    /// OWN: deleted in this function.
    double* mm = selfRef->getMinMax();
    msg += "- QuadMesh ------------------------------------------------------------\n";
    msg += "  - Number of quads:";
    msg += intToStr(getNumQuads());
    msg += "\n";
    msg += "  - Number of vertexes:";
    msg += intToStr(getNumVertices());
    msg += "\n";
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
    msg += "---------------------------------------------------------------------------\n";
    delete [] mm;
    return msg;
}
