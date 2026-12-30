#include <stddef.h>
#include <math.h>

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
#include "vsdk/toolkit/common/Cpp98Support.h"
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
    BOOLEAN first = TRUE;
    for (long int i = 0; i < strips.size(); i++) {
        const ArrayList<int>& strip = strips.get(i);
        for (long int j = 0; strip.size() > 2 && j < strip.size(); j++) {
            const int index = strip.get(j);
            // The indexes out of range are skipped, as in the intersections
            if (index < 0 || index >= vertexes.size()) continue;
            const Vector3Dd p = vertexes.get(index).getPosition();
            const double x = p.x(), y = p.y(), z = p.z();
            if (!Double::isFinite(x) || !Double::isFinite(y) || !Double::isFinite(z)) {
                result.setIndeterminate(); return;
            }
            if (first) {
                minX = maxX = x; minY = maxY = y; minZ = maxZ = z;
                first = FALSE;
            }
            minX = Math::min(minX, x); minY = Math::min(minY, y); minZ = Math::min(minZ, z);
            maxX = Math::max(maxX, x); maxY = Math::max(maxY, y); maxZ = Math::max(maxZ, z);
        }
    }
    if (first) result.setEmpty();
    else result.setFinite(Vector3Dd(minX, minY, minZ), Vector3Dd(maxX, maxY, maxZ));
}

double* TriangleStripMesh::getMinMax() const { return calculateMinMaxPositions(); }

const ArrayList<Vertex>& TriangleStripMesh::getVertexes() const { return vertexes; }
Vertex TriangleStripMesh::getVertexAt(int index) const { return vertexes.get(index); }
void TriangleStripMesh::setVertexes(const ArrayList<Vertex>& v) { vertexes = v; }
void TriangleStripMesh::setStrips(const ArrayList< ArrayList<int> >& indexes) { strips = indexes; }
ArrayList< ArrayList<int> >& TriangleStripMesh::getStrips() { return strips; }

static BOOLEAN intersectTriangle(const Ray& ray, const Vector3Dd& v0, const Vector3Dd& v1, const Vector3Dd& v2, double& t)
{
    Vector3Dd e1 = v1.subtract(v0);
    Vector3Dd e2 = v2.subtract(v0);
    Vector3Dd h = ray.getDirection().crossProduct(e2);
    double a = e1.dotProduct(h);
    if (Cpp98Support::abs(a) < VSDK::EPSILON) return FALSE;
    double f = 1.0 / a;
    Vector3Dd s = ray.getOrigin().subtract(v0);
    double u = f * s.dotProduct(h);
    if (u < 0.0 || u > 1.0) return FALSE;
    Vector3Dd q = s.crossProduct(e1);
    double v = f * ray.getDirection().dotProduct(q);
    if (v < 0.0 || u + v > 1.0) return FALSE;
    double tt = f * e2.dotProduct(q);
    if (tt > VSDK::EPSILON) { t = tt; return TRUE; }
    return FALSE;
}

Ray* TriangleStripMesh::doIntersectionFirstHit(const Ray& inOut_Ray) const
{
    RayHit hit;
    if (doIntersectionFirstHit(inOut_Ray, &hit) && hit.getRay() != NULL) {
        return new Ray(*hit.getRay());
    }
    return NULL;
}

BOOLEAN TriangleStripMesh::findTriangle(const Ray& ray, double nearT, double& outT, Vector3Dd& outNormal) const
{
    BOOLEAN found = FALSE;
    double best = 1e308;

    for (long int s = 0; s < strips.size(); s++) {
        const ArrayList<int>& strip = strips.get(s);
        for (long int i = 2; i < strip.size(); i++) {
            // The order of exportToTriangleMesh, which gives the outer side
            const BOOLEAN isEven = i % 2 == 0;
            const int i0 = isEven ? strip.get(i-2) : strip.get(i-1);
            const int i1 = isEven ? strip.get(i-1) : strip.get(i-2);
            const int i2 = strip.get(i);
            if (i0 < 0 || i1 < 0 || i2 < 0 ||
                i0 >= (int)vertexes.size() || i1 >= (int)vertexes.size() || i2 >= (int)vertexes.size()) continue;

            const Vector3Dd& v0 = vertexes.get(i0).getPosition();
            const Vector3Dd& v1 = vertexes.get(i1).getPosition();
            const Vector3Dd& v2 = vertexes.get(i2).getPosition();

            double t;
            if (intersectTriangle(ray, v0, v1, v2, t) && Cpp98Support::abs(t - nearT) < best) {
                best = Cpp98Support::abs(t - nearT);
                outT = t;
                outNormal = v1.subtract(v0).crossProduct(v2.subtract(v0)).normalized();
                found = TRUE;
            }
        }
    }
    return found;
}

BOOLEAN TriangleStripMesh::doIntersectionFirstHit(const Ray& inRay, RayHit* outHitRef) const
{
    double bestT = 0;
    Vector3Dd bestN;

    if (!findTriangle(inRay, 0, bestT, bestN)) return FALSE;
    if (outHitRef != NULL) {
        if (outHitRef->shouldStoreRay() || outHitRef->needsAnySurfaceData()) outHitRef->setRay(inRay.withT(bestT));
        else outHitRef->setHitDistance(bestT);
        if (outHitRef->needsPoint()) outHitRef->setPoint(inRay.getOrigin().add(inRay.getDirection().multiply(bestT)));
        if (outHitRef->needsNormal()) outHitRef->setNormal(bestN);
    }
    return TRUE;
}

void TriangleStripMesh::doExtraInformation(const Ray& inRay, double inT, RayHit* outDataRef) const
{
    if (outDataRef == NULL) return;
    outDataRef->setPoint(inRay.getOrigin().add(inRay.getDirection().multiply(inT)));
    double t = 0;
    Vector3Dd normal;
    if (outDataRef->needsNormal() && findTriangle(inRay, inT, t, normal)) outDataRef->setNormal(normal);
}

/**
C++ port note: the lists of the mesh are never null, so the ones that are
not set yet are empty.
*/
TriangleMesh* TriangleStripMesh::exportToTriangleMesh() const
{
    if ( vertexes.size() == 0 || strips.size() == 0 ) {
        return NULL;
    }
    /// OWN: returned to the caller.
    TriangleMesh* mesh = new TriangleMesh();
    long count = 0;
    long i;
    long j;

    for ( i = 0; i < strips.size(); i++ ) {
        if ( strips.get(i).size() > 2 ) {
            count += strips.get(i).size() - 2;
        }
    }
    mesh->initVertexPositionsArray((int)vertexes.size());
    ArrayList<double>& positions = mesh->getVertexPositions();
    for ( i = 0; i < vertexes.size(); i++ ) {
        positions.get(3*i) = vertexes.get(i).getPosition().x();
        positions.get(3*i+1) = vertexes.get(i).getPosition().y();
        positions.get(3*i+2) = vertexes.get(i).getPosition().z();
    }
    ArrayList<int> all;
    count = 0;
    for ( i = 0; i < strips.size(); i++ ) {
        const ArrayList<int>& strip = strips.get(i);
        for ( j = 2; j < strip.size(); j++ ) {
            int p0 = (j % 2 == 0) ? strip.get(j-2) : strip.get(j-1);
            int p1 = (j % 2 == 0) ? strip.get(j-1) : strip.get(j-2);
            int p2 = strip.get(j);
            if ( p0 == p1 || p1 == p2 || p0 == p2 ) {
                continue;
            }
            all.add(p0);
            all.add(p1);
            all.add(p2);
            count++;
        }
    }
    mesh->initTriangleArrays((int)count);
    ArrayList<int>& indexes = mesh->getTriangleIndexes();
    for ( i = 0; i < 3*count; i++ ) {
        indexes.get(i) = all.get(i);
    }
    return mesh;
}

const Class TriangleStripMesh::CLASS = { "TriangleStripMesh", &Surface::CLASS };

const Class *
TriangleStripMesh::getClass() const
{
    return &CLASS;
}
