#include <math.h>

#include "vsdk/toolkit/common/VSDK.h"

#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/render/TriangleArrayBuilder.h"

/// Smallest length or radius taken as non zero
static const double TRIANGLE_ARRAY_EPSILON = 1e-12;
/// Floats of a vertex without and with tangent frames
enum { BASIC_VERTEX_SIZE = 8, FULL_VERTEX_SIZE = 14 };

TriangleArrayBuilder::TriangleArrays::TriangleArrays(
    const ArrayList<float>& positions,
    const ArrayList<float>& normals, const ArrayList<float>& uvs,
    const ArrayList<float>& tangents,
    const ArrayList<float>& biNormals, int frontVertexCount,
    double characteristicSize)
    : positions(positions), normals(normals), uvs(uvs), tangents(tangents),
      biNormals(biNormals), frontVertexCount(frontVertexCount),
      characteristicSize(characteristicSize)
{
}

TriangleArrayBuilder::TriangleArrayBuilder(double inCharacteristicSize,
                                           BOOLEAN inWithTangentFrames)
    : meshCharacteristicSize(inCharacteristicSize),
      withTangentFrames(inWithTangentFrames), doubleSided(FALSE)
{
}

double TriangleArrayBuilder::characteristicSize(const double* minmaxRef)
{
    double size = 1.0;
    if ( minmaxRef != NULL ) {
        size = Math::max(Math::abs(minmaxRef[3] - minmaxRef[0]),
            Math::max(Math::abs(minmaxRef[4] - minmaxRef[1]),
                      Math::abs(minmaxRef[5] - minmaxRef[2])));
    }
    return size;
}

int TriangleArrayBuilder::vertexSize() const
{
    return withTangentFrames ? FULL_VERTEX_SIZE : BASIC_VERTEX_SIZE;
}

void TriangleArrayBuilder::addTriangle(
    const Vector3Dd& p0, const Vector3Dd& n0, double u0, double v0,
    const Vector3Dd& p1, const Vector3Dd& n1, double u1, double v1,
    const Vector3Dd& p2, const Vector3Dd& n2, double u2, double v2)
{
    addVertex(p0, n0, u0, v0);
    addVertex(p1, n1, u1, v1);
    addVertex(p2, n2, u2, v2);
}

void TriangleArrayBuilder::addQuad(
    const Vector3Dd& p0, const Vector3Dd& n0, double u0, double v0,
    const Vector3Dd& p1, const Vector3Dd& n1, double u1, double v1,
    const Vector3Dd& p2, const Vector3Dd& n2, double u2, double v2,
    const Vector3Dd& p3, const Vector3Dd& n3, double u3, double v3)
{
    addTriangle(p0, n0, u0, v0, p1, n1, u1, v1, p2, n2, u2, v2);
    addTriangle(p0, n0, u0, v0, p2, n2, u2, v2, p3, n3, u3, v3);
}

void TriangleArrayBuilder::addFrustum(double z0, double r0, double z1,
                                      double r1, int slices)
{
    double dz = z1 - z0;
    double dr = r0 - r1;
    double normalLength = sqrt(dz * dz + dr * dr);

    if ( normalLength < TRIANGLE_ARRAY_EPSILON || (r0 < TRIANGLE_ARRAY_EPSILON && r1 < TRIANGLE_ARRAY_EPSILON) ) {
        return;
    }
    double nz = dr / normalLength;
    double nr = dz / normalLength;

    for ( int i = 0; i < slices; i++ ) {
        double a0 = 2 * M_PI * i / slices;
        double a1 = 2 * M_PI * (i + 1) / slices;
        double c0 = cos(a0);
        double s0 = sin(a0);
        double c1 = cos(a1);
        double s1 = sin(a1);
        Vector3Dd n0(nr * c0, nr * s0, nz);
        Vector3Dd n1(nr * c1, nr * s1, nz);
        double u0 = (double)i / slices;
        double u1 = (double)(i + 1) / slices;

        if ( r1 < TRIANGLE_ARRAY_EPSILON ) {
            Vector3Dd apex(0, 0, z1);
            Vector3Dd nApex(nr * cos((a0 + a1) / 2),
                            nr * sin((a0 + a1) / 2), nz);
            addTriangle(
                Vector3Dd(r0 * c0, r0 * s0, z0), n0, u0, 0,
                Vector3Dd(r0 * c1, r0 * s1, z0), n1, u1, 0,
                apex, nApex, (u0 + u1) / 2, 1);
        }
        else if ( r0 < TRIANGLE_ARRAY_EPSILON ) {
            Vector3Dd apex(0, 0, z0);
            Vector3Dd nApex(nr * cos((a0 + a1) / 2),
                            nr * sin((a0 + a1) / 2), nz);
            addTriangle(apex, nApex, (u0 + u1) / 2, 0,
                Vector3Dd(r1 * c1, r1 * s1, z1), n1, u1, 1,
                Vector3Dd(r1 * c0, r1 * s0, z1), n0, u0, 1);
        }
        else {
            addQuad(
                Vector3Dd(r0 * c0, r0 * s0, z0), n0, u0, 0,
                Vector3Dd(r0 * c1, r0 * s1, z0), n1, u1, 0,
                Vector3Dd(r1 * c1, r1 * s1, z1), n1, u1, 1,
                Vector3Dd(r1 * c0, r1 * s0, z1), n0, u0, 1);
        }
    }
}

void TriangleArrayBuilder::addDisk(double z, double innerRadius,
                                   double outerRadius, BOOLEAN facingUp,
                                   int slices)
{
    if ( outerRadius <= innerRadius || outerRadius < TRIANGLE_ARRAY_EPSILON ) {
        return;
    }
    Vector3Dd n(0, 0, facingUp ? 1 : -1);

    for ( int i = 0; i < slices; i++ ) {
        double a0 = 2 * M_PI * i / slices;
        double a1 = 2 * M_PI * (i + 1) / slices;
        double c0 = cos(a0);
        double s0 = sin(a0);
        double c1 = cos(a1);
        double s1 = sin(a1);
        Vector3Dd o0(outerRadius * c0, outerRadius * s0, z);
        Vector3Dd o1(outerRadius * c1, outerRadius * s1, z);
        double uo0 = 0.5 + 0.5 * c0;
        double vo0 = 0.5 + 0.5 * s0;
        double uo1 = 0.5 + 0.5 * c1;
        double vo1 = 0.5 + 0.5 * s1;

        if ( innerRadius < TRIANGLE_ARRAY_EPSILON ) {
            Vector3Dd center(0, 0, z);
            if ( facingUp ) {
                addTriangle(center, n, 0.5, 0.5, o0, n, uo0, vo0, o1, n, uo1, vo1);
            }
            else {
                addTriangle(center, n, 0.5, 0.5, o1, n, uo1, vo1, o0, n, uo0, vo0);
            }
        }
        else {
            Vector3Dd i0(innerRadius * c0, innerRadius * s0, z);
            Vector3Dd i1(innerRadius * c1, innerRadius * s1, z);
            if ( facingUp ) {
                addQuad(i0, n, 0.5, 0.5, o0, n, uo0, vo0, o1, n, uo1, vo1,
                        i1, n, 0.5, 0.5);
            }
            else {
                addQuad(i0, n, 0.5, 0.5, i1, n, 0.5, 0.5, o1, n, uo1, vo1,
                        o0, n, uo0, vo0);
            }
        }
    }
}

void TriangleArrayBuilder::setDoubleSided(BOOLEAN inDoubleSided)
{
    doubleSided = inDoubleSided;
}

TriangleArrayBuilder::TriangleArrays TriangleArrayBuilder::buildArrays() const
{
    int size = vertexSize();
    int frontCount = (int)(vertices.size() / size);
    int count = doubleSided ? 2 * (frontCount / 3) * 3 + frontCount % 3 : frontCount;
    ArrayList<float> positions;
    ArrayList<float> normals;
    ArrayList<float> uvs;
    ArrayList<float> tangents;
    ArrayList<float> biNormals;

    positions.ensureCapacity((long)count * 3);
    normals.ensureCapacity((long)count * 3);
    uvs.ensureCapacity((long)count * 2);
    if ( withTangentFrames ) {
        tangents.ensureCapacity((long)count * 3);
        biNormals.ensureCapacity((long)count * 3);
    }

    // The front sides, then (if double sided) a back side copy of the
    // triangles: vertices in reverse order and all vectors negated
    int pass;
    int j;
    int c;

    for ( pass = 0; pass < (doubleSided ? 2 : 1); pass++ ) {
        float sign = pass == 0 ? 1.0f : -1.0f;
        int n = pass == 0 ? frontCount : (frontCount / 3) * 3;

        for ( j = 0; j < n; j++ ) {
            int i = pass == 0 ? j : (j / 3) * 3 + 2 - j % 3;
            /// BORROW: `get`; valid in this function; never deleted here.
            const float* vRef = &vertices.get((long)i * size);

            for ( c = 0; c < 3; c++ ) {
                positions.add(vRef[c]);
            }
            for ( c = 3; c < 6; c++ ) {
                normals.add(sign * vRef[c]);
            }
            uvs.add(vRef[6]);
            uvs.add(vRef[7]);
            if ( withTangentFrames ) {
                for ( c = 8; c < 11; c++ ) {
                    tangents.add(sign * vRef[c]);
                }
                for ( c = 11; c < 14; c++ ) {
                    biNormals.add(sign * vRef[c]);
                }
            }
        }
    }
    return TriangleArrays(positions, normals, uvs, tangents, biNormals,
        frontCount, meshCharacteristicSize);
}

/**
Keeps a vertex: x y z, nx ny nz, u v and, with tangent frames,
tx ty tz, bx by bz.
*/
void TriangleArrayBuilder::addVertex(const Vector3Dd& p, const Vector3Dd& n,
                                     double u, double v)
{
    Vector3Dd normal = n.normalized();

    vertices.add((float)p.x());
    vertices.add((float)p.y());
    vertices.add((float)p.z());
    vertices.add((float)normal.x());
    vertices.add((float)normal.y());
    vertices.add((float)normal.z());
    vertices.add((float)u);
    vertices.add((float)v);
    if ( !withTangentFrames ) {
        return;
    }
    Vector3Dd reference = Math::abs(normal.z()) < 0.9 ?
        Vector3Dd(0, 0, 1) : Vector3Dd(1, 0, 0);
    Vector3Dd tangent = reference.crossProduct(normal).normalized();
    Vector3Dd binormal = normal.crossProduct(tangent).normalized();

    vertices.add((float)tangent.x());
    vertices.add((float)tangent.y());
    vertices.add((float)tangent.z());
    vertices.add((float)binormal.x());
    vertices.add((float)binormal.y());
    vertices.add((float)binormal.z());
}
