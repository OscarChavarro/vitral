#include <cmath>

#include "java/lang/Double.h"
#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/environment/geometry/element/GeometryBounds.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"
#include "vsdk/toolkit/environment/geometry/element/RayHit.h"
#include "vsdk/toolkit/environment/geometry/element/Vertex.h"
#include "vsdk/toolkit/environment/geometry/surface/TriangleStripMesh.h"
#include "vsdk/toolkit/environment/geometry/surface/TriangleMesh.h"
TriangleStripMesh::TriangleStripMesh() : name("default") {}

double* TriangleStripMesh::calculateMinMaxPositions() const
{
    /// OWN: returned to the caller.
    double* minMax = new double[6];
    double minX = 1e308, minY = 1e308, minZ = 1e308;
    double maxX = -1e308, maxY = -1e308, maxZ = -1e308;

    for (long int i = 0; i < vertexes.size(); i++) {
        double x = vertexes.get(i).getPosition().x();
        double y = vertexes.get(i).getPosition().y();
        double z = vertexes.get(i).getPosition().z();
        if (x < minX) minX = x;
        if (y < minY) minY = y;
        if (z < minZ) minZ = z;
        if (x > maxX) maxX = x;
        if (y > maxY) maxY = y;
        if (z > maxZ) maxZ = z;
    }
    minMax[0]=minX; minMax[1]=minY; minMax[2]=minZ;
    minMax[3]=maxX; minMax[4]=maxY; minMax[5]=maxZ;
    return minMax;
}

void TriangleStripMesh::getBounds(GeometryBounds& result) const
{
    double minX = 0, minY = 0, minZ = 0, maxX = 0, maxY = 0, maxZ = 0;
    bool first = true;
    for (long int i = 0; i < strips.size(); i++) {
        const java::ArrayList<int>& strip = strips.get(i);
        for (long int j = 0; strip.size() > 2 && j < strip.size(); j++) {
            const int index = strip.get(j);
            // The indexes out of range are skipped, as in the intersections
            if (index < 0 || index >= vertexes.size()) continue;
            const Vector3Dd p = vertexes.get(index).getPosition();
            const double x = p.x(), y = p.y(), z = p.z();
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
    }
    if (first) result.setEmpty();
    else result.setFinite(Vector3Dd(minX, minY, minZ), Vector3Dd(maxX, maxY, maxZ));
}

double* TriangleStripMesh::getMinMax() const { return calculateMinMaxPositions(); }

const java::ArrayList<Vertex>& TriangleStripMesh::getVertexes() const { return vertexes; }
Vertex TriangleStripMesh::getVertexAt(int index) const { return vertexes.get(index); }
void TriangleStripMesh::setVertexes(const java::ArrayList<Vertex>& v) { vertexes = v; }
void TriangleStripMesh::setStrips(const java::ArrayList< java::ArrayList<int> >& indexes) { strips = indexes; }
java::ArrayList< java::ArrayList<int> >& TriangleStripMesh::getStrips() { return strips; }

static bool intersectTriangle(const Ray& ray, const Vector3Dd& v0, const Vector3Dd& v1, const Vector3Dd& v2, double& t)
{
    Vector3Dd e1 = v1.subtract(v0);
    Vector3Dd e2 = v2.subtract(v0);
    Vector3Dd h = ray.getDirection().crossProduct(e2);
    double a = e1.dotProduct(h);
    if (std::abs(a) < VSDK::EPSILON) return false;
    double f = 1.0 / a;
    Vector3Dd s = ray.getOrigin().subtract(v0);
    double u = f * s.dotProduct(h);
    if (u < 0.0 || u > 1.0) return false;
    Vector3Dd q = s.crossProduct(e1);
    double v = f * ray.getDirection().dotProduct(q);
    if (v < 0.0 || u + v > 1.0) return false;
    double tt = f * e2.dotProduct(q);
    if (tt > VSDK::EPSILON) { t = tt; return true; }
    return false;
}

Ray* TriangleStripMesh::doIntersectionFirstHit(const Ray& inOut_Ray) const
{
    RayHit hit;
    if (doIntersectionFirstHit(inOut_Ray, &hit) && hit.getRay() != nullptr) {
        return new Ray(*hit.getRay());
    }
    return nullptr;
}

bool TriangleStripMesh::findTriangle(const Ray& ray, double nearT, double& outT, Vector3Dd& outNormal) const
{
    bool found = false;
    double best = 1e308;

    for (long int s = 0; s < strips.size(); s++) {
        const java::ArrayList<int>& strip = strips.get(s);
        for (long int i = 2; i < strip.size(); i++) {
            // The order of exportToTriangleMesh, which gives the outer side
            const bool isEven = i % 2 == 0;
            const int i0 = isEven ? strip.get(i-2) : strip.get(i-1);
            const int i1 = isEven ? strip.get(i-1) : strip.get(i-2);
            const int i2 = strip.get(i);
            if (i0 < 0 || i1 < 0 || i2 < 0 ||
                i0 >= (int)vertexes.size() || i1 >= (int)vertexes.size() || i2 >= (int)vertexes.size()) continue;

            const Vector3Dd& v0 = vertexes.get(i0).getPosition();
            const Vector3Dd& v1 = vertexes.get(i1).getPosition();
            const Vector3Dd& v2 = vertexes.get(i2).getPosition();

            double t;
            if (intersectTriangle(ray, v0, v1, v2, t) && std::abs(t - nearT) < best) {
                best = std::abs(t - nearT);
                outT = t;
                outNormal = v1.subtract(v0).crossProduct(v2.subtract(v0)).normalized();
                found = true;
            }
        }
    }
    return found;
}

bool TriangleStripMesh::doIntersectionFirstHit(const Ray& inRay, RayHit* outHitRef) const
{
    double bestT = 0;
    Vector3Dd bestN;

    if (!findTriangle(inRay, 0, bestT, bestN)) return false;
    if (outHitRef != nullptr) {
        if (outHitRef->shouldStoreRay() || outHitRef->needsAnySurfaceData()) outHitRef->setRay(inRay.withT(bestT));
        else outHitRef->setHitDistance(bestT);
        if (outHitRef->needsPoint()) outHitRef->setPoint(inRay.getOrigin().add(inRay.getDirection().multiply(bestT)));
        if (outHitRef->needsNormal()) outHitRef->setNormal(bestN);
    }
    return true;
}

void TriangleStripMesh::doExtraInformation(const Ray& inRay, double inT, RayHit* outDataRef) const
{
    if (outDataRef == nullptr) return;
    outDataRef->setPoint(inRay.getOrigin().add(inRay.getDirection().multiply(inT)));
    double t = 0;
    Vector3Dd normal;
    if (outDataRef->needsNormal() && findTriangle(inRay, inT, t, normal)) outDataRef->setNormal(normal);
}

TriangleMesh* TriangleStripMesh::exportToTriangleMesh()
{
    // Java null arrays are the empty lists of the C++ port
    if ( vertexes.isEmpty() || strips.isEmpty() ) {
        return nullptr;
    }
    /// OWN: returned to the caller.
    TriangleMesh* mesh = new TriangleMesh();
    int count = 0;
    int i;
    int j;

    for ( i = 0; i < strips.size(); i++ ) {
        if ( strips.get(i).size() > 2 ) {
            count += (int)strips.get(i).size() - 2;
        }
    }
    mesh->initVertexPositionsArray((int)vertexes.size());
    java::ArrayList<double>& positions = mesh->getVertexPositions();
    for ( i = 0; i < vertexes.size(); i++ ) {
        positions.get(3*i) = vertexes.get(i).getPosition().x();
        positions.get(3*i+1) = vertexes.get(i).getPosition().y();
        positions.get(3*i+2) = vertexes.get(i).getPosition().z();
    }
    java::ArrayList<int> all;
    for ( i = 0; i < 3*count; i++ ) {
        all.add(0);
    }
    count = 0;
    for ( i = 0; i < strips.size(); i++ ) {
        const java::ArrayList<int>& strip = strips.get(i);
        for ( j = 2; j < strip.size(); j++ ) {
            int p0 = (j % 2 == 0) ? strip.get(j-2) : strip.get(j-1);
            int p1 = (j % 2 == 0) ? strip.get(j-1) : strip.get(j-2);
            int p2 = strip.get(j);
            if ( p0 == p1 || p1 == p2 || p0 == p2 ) {
                continue;
            }
            all.get(3*count) = p0;
            all.get(3*count+1) = p1;
            all.get(3*count+2) = p2;
            count++;
        }
    }
    mesh->initTriangleArrays(count);
    java::ArrayList<int>& indexes = mesh->getTriangleIndexes();
    for ( i = 0; i < 3*count; i++ ) {
        indexes.get(i) = all.get(i);
    }
    return mesh;
}
