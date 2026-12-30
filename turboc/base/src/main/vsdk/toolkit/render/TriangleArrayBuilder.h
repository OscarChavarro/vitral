#ifndef __TRIANGLE_ARRAY_BUILDER__
#define __TRIANGLE_ARRAY_BUILDER__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/ArrayList.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"

/**
Accumulates the triangles of a tessellated surface, for presentation, and
builds the vertex arrays every renderer uploads (`buildArrays`): positions,
normals and texture coordinates and, when asked for (the shader pipelines,
for bump mapping), tangents and binormals derived from the normal of each
vertex.

The adapters build their meshes from the arrays (`OpenGL4MeshBuilder`,
`OpenGL1MeshBuilder`). The builder can be built more than once, and more
triangles can be added between builds.

C++ counterpart of Java's `vsdk.toolkit.render.TriangleArrayBuilder`.
*/
class TriangleArrayBuilder {
public:
    /**
    The vertex arrays of the triangles of a builder: three consecutive
    vertices make a triangle, counterclockwise seen from the side the
    normals point to.

    C++ port note: the arrays Java leaves null (tangents and binormals
    without tangent frames) are empty.
    */
    class TriangleArrays {
    private:
        ArrayList<float> positions;
        ArrayList<float> normals;
        ArrayList<float> uvs;
        ArrayList<float> tangents;
        ArrayList<float> biNormals;
        int frontVertexCount;
        double characteristicSize;

    public:
        TriangleArrays(const ArrayList<float>& positions,
                       const ArrayList<float>& normals,
                       const ArrayList<float>& uvs,
                       const ArrayList<float>& tangents,
                       const ArrayList<float>& biNormals,
                       int frontVertexCount, double characteristicSize);

        /** @return x, y, z of each vertex */
        const ArrayList<float>& getPositions() const { return positions; }
        /** @return unit normal of each vertex */
        const ArrayList<float>& getNormals() const { return normals; }
        /** @return u, v of each vertex */
        const ArrayList<float>& getUvs() const { return uvs; }
        /** @return tangent of each vertex, empty if not built */
        const ArrayList<float>& getTangents() const { return tangents; }
        /** @return binormal of each vertex, empty if not built */
        const ArrayList<float>& getBiNormals() const { return biNormals; }
        int getVertexCount() const { return (int)(positions.size() / 3); }
        /**
        @return number of vertices of the sides the geometry defines; the
        rest (if any) are the back sides added to see open surfaces from
        both sides
        */
        int getFrontVertexCount() const { return frontVertexCount; }
        /** @return approximate size of the mesh */
        double getCharacteristicSize() const { return characteristicSize; }
    };

    /**
    @param characteristicSize approximate size of the mesh (see
    `characteristicSize(const double*)`)
    @param withTangentFrames TRUE to build the tangents and binormals
    */
    TriangleArrayBuilder(double characteristicSize, BOOLEAN withTangentFrames);
    virtual ~TriangleArrayBuilder() {}

    /**
    @param minmaxRef bounding box as given by `Geometry::getMinMax()`, or null
    @return the longest side of the box (1 if there is no box), to be used as
    the characteristic size of a mesh

    C++ port note: the box is deleted here, as `getMinMax` returns a new
    array.
    */
    /// BORROW: `minmaxRef`: valid during the call; never deleted here.
    static double characteristicSize(const double* minmaxRef);

    /**
    Adds one triangle; vertices are given counterclockwise seen from the side
    the normals point to.
    */
    void addTriangle(
        const Vector3Dd& p0, const Vector3Dd& n0, double u0, double v0,
        const Vector3Dd& p1, const Vector3Dd& n1, double u1, double v1,
        const Vector3Dd& p2, const Vector3Dd& n2, double u2, double v2);

    /**
    Adds a quad as two triangles; vertices are given counterclockwise seen
    from the side the normals point to.
    */
    void addQuad(
        const Vector3Dd& p0, const Vector3Dd& n0, double u0, double v0,
        const Vector3Dd& p1, const Vector3Dd& n1, double u1, double v1,
        const Vector3Dd& p2, const Vector3Dd& n2, double u2, double v2,
        const Vector3Dd& p3, const Vector3Dd& n3, double u3, double v3);

    /**
    Adds the side of a frustum of cone around the Z axis, from the ring
    (z0, r0) to the ring (z1, r1). A ring of zero radius is an apex, joined
    to the other ring with one triangle per slice; nothing is added for a
    profile of zero length or with both radii zero.
    */
    void addFrustum(double z0, double r0, double z1, double r1, int slices);

    /**
    Adds a flat ring (or disk, when the inner radius is zero) perpendicular
    to the Z axis. Nothing is added for a ring of zero area.
    */
    void addDisk(double z, double innerRadius, double outerRadius,
                 BOOLEAN facingUp, int slices);

    /**
    Makes the built arrays visible from both sides, as needed by open
    surfaces (i.e. a patch or a height field): each triangle gets a back side
    copy with the opposite winding and vectors.
    */
    void setDoubleSided(BOOLEAN doubleSided);

    /**
    @return the arrays of the triangles added (and their back sides, if
    double sided)
    */
    TriangleArrays buildArrays() const;

private:
    /// x y z, nx ny nz, u v (and tx ty tz, bx by bz with tangent frames) of
    /// each vertex
    ArrayList<float> vertices;
    /// C++ port note: Java's `characteristicSize` field, renamed as it
    /// would clash with the static method of the same name
    double meshCharacteristicSize;
    BOOLEAN withTangentFrames;
    BOOLEAN doubleSided;

    int vertexSize() const;
    void addVertex(const Vector3Dd& p, const Vector3Dd& n, double u, double v);
};

#endif
