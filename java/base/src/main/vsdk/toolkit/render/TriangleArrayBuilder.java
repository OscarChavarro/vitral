package vsdk.toolkit.render;

// Java basic classes
import java.util.ArrayList;

// VSDK classes
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;

/**
Accumulates the triangles of a tessellated surface, for presentation, and
builds the vertex arrays every renderer uploads (`buildArrays`): positions,
normals and texture coordinates and, when asked for (the shader pipelines,
for bump mapping), tangents and binormals derived from the normal of each
vertex.

The adapters build their meshes from the arrays (`Jogl4MeshBuilder`,
`Jogl2MeshBuilder`, `OpenGL4MeshBuilder`, `OpenGL1MeshBuilder`,
`WebGLMeshBuilder`). The builder can be built more than once, and more
triangles can be added between builds.
*/
public class TriangleArrayBuilder
{
    /// Smallest length or radius taken as non zero
    private static final double EPSILON = 1e-12;

    /**
    The vertex arrays of the triangles of a builder: three consecutive
    vertices make a triangle, counterclockwise seen from the side the
    normals point to.
    */
    public static final class TriangleArrays
    {
        private final float[] positions;
        private final float[] normals;
        private final float[] uvs;
        private final float[] tangents;
        private final float[] biNormals;
        private final int frontVertexCount;
        private final double characteristicSize;

        public TriangleArrays(float[] positions, float[] normals, float[] uvs,
                              float[] tangents, float[] biNormals,
                              int frontVertexCount, double characteristicSize)
        {
            this.positions = positions;
            this.normals = normals;
            this.uvs = uvs;
            this.tangents = tangents;
            this.biNormals = biNormals;
            this.frontVertexCount = frontVertexCount;
            this.characteristicSize = characteristicSize;
        }

        /** @return x, y, z of each vertex */
        public float[] getPositions()
        {
            return positions;
        }

        /** @return unit normal of each vertex */
        public float[] getNormals()
        {
            return normals;
        }

        /** @return u, v of each vertex */
        public float[] getUvs()
        {
            return uvs;
        }

        /** @return tangent of each vertex, or null if not built */
        public float[] getTangents()
        {
            return tangents;
        }

        /** @return binormal of each vertex, or null if not built */
        public float[] getBiNormals()
        {
            return biNormals;
        }

        public int getVertexCount()
        {
            return positions.length / 3;
        }

        /**
        @return number of vertices of the sides the geometry defines; the
        rest (if any) are the back sides added to see open surfaces from
        both sides
        */
        public int getFrontVertexCount()
        {
            return frontVertexCount;
        }

        /** @return approximate size of the mesh */
        public double getCharacteristicSize()
        {
            return characteristicSize;
        }
    }

    private final ArrayList<float[]> vertices = new ArrayList<float[]>();
    private final double characteristicSize;
    private final boolean withTangentFrames;
    private boolean doubleSided;

    /**
    @param characteristicSize approximate size of the mesh (see
    `characteristicSize(double[])`)
    @param withTangentFrames true to build the tangents and binormals
    */
    public TriangleArrayBuilder(double characteristicSize,
                                boolean withTangentFrames)
    {
        this.characteristicSize = characteristicSize;
        this.withTangentFrames = withTangentFrames;
        this.doubleSided = false;
    }

    /**
    @param minmaxRef bounding box as given by `Geometry.getMinMax()`, or null
    @return the longest side of the box (1 if there is no box), to be used as
    the characteristic size of a mesh
    */
    /// BORROW: `minmaxRef`: valid during the call.
    public static double characteristicSize(double[] minmaxRef)
    {
        double size = 1.0;
        if ( minmaxRef != null && minmaxRef.length >= 6 ) {
            size = Math.max(Math.abs(minmaxRef[3] - minmaxRef[0]),
                Math.max(Math.abs(minmaxRef[4] - minmaxRef[1]), Math.abs(minmaxRef[5] - minmaxRef[2])));
        }
        return size;
    }

    /**
    Adds one triangle; vertices are given counterclockwise seen from the side
    the normals point to.
    */
    public void addTriangle(
        Vector3Dd p0, Vector3Dd n0, double u0, double v0,
        Vector3Dd p1, Vector3Dd n1, double u1, double v1,
        Vector3Dd p2, Vector3Dd n2, double u2, double v2)
    {
        addVertex(p0, n0, u0, v0);
        addVertex(p1, n1, u1, v1);
        addVertex(p2, n2, u2, v2);
    }

    /**
    Adds a quad as two triangles; vertices are given counterclockwise seen from
    the side the normals point to.
    */
    public void addQuad(
        Vector3Dd p0, Vector3Dd n0, double u0, double v0,
        Vector3Dd p1, Vector3Dd n1, double u1, double v1,
        Vector3Dd p2, Vector3Dd n2, double u2, double v2,
        Vector3Dd p3, Vector3Dd n3, double u3, double v3)
    {
        addTriangle(p0, n0, u0, v0, p1, n1, u1, v1, p2, n2, u2, v2);
        addTriangle(p0, n0, u0, v0, p2, n2, u2, v2, p3, n3, u3, v3);
    }

    /**
    Adds the side of a frustum of cone around the Z axis, from the ring
    (z0, r0) to the ring (z1, r1). A ring of zero radius is an apex, joined
    to the other ring with one triangle per slice; nothing is added for a
    profile of zero length or with both radii zero.

    @param z0 height of the first ring
    @param r0 radius of the first ring
    @param z1 height of the second ring
    @param r1 radius of the second ring
    @param slices number of divisions around the axis
    */
    public void addFrustum(double z0, double r0, double z1, double r1, int slices)
    {
        double dz = z1 - z0;
        double dr = r0 - r1;
        double normalLength = Math.sqrt(dz * dz + dr * dr);

        if ( normalLength < EPSILON || (r0 < EPSILON && r1 < EPSILON) ) {
            return;
        }
        double nz = dr / normalLength;
        double nr = dz / normalLength;

        for ( int i = 0; i < slices; i++ ) {
            double a0 = 2 * Math.PI * i / slices;
            double a1 = 2 * Math.PI * (i + 1) / slices;
            double c0 = Math.cos(a0);
            double s0 = Math.sin(a0);
            double c1 = Math.cos(a1);
            double s1 = Math.sin(a1);
            Vector3Dd n0 = new Vector3Dd(nr * c0, nr * s0, nz);
            Vector3Dd n1 = new Vector3Dd(nr * c1, nr * s1, nz);
            double u0 = (double)i / slices;
            double u1 = (double)(i + 1) / slices;

            if ( r1 < EPSILON ) {
                Vector3Dd apex = new Vector3Dd(0, 0, z1);
                Vector3Dd nApex = new Vector3Dd(nr * Math.cos((a0 + a1) / 2),
                    nr * Math.sin((a0 + a1) / 2), nz);
                addTriangle(
                    new Vector3Dd(r0 * c0, r0 * s0, z0), n0, u0, 0,
                    new Vector3Dd(r0 * c1, r0 * s1, z0), n1, u1, 0,
                    apex, nApex, (u0 + u1) / 2, 1);
            }
            else if ( r0 < EPSILON ) {
                Vector3Dd apex = new Vector3Dd(0, 0, z0);
                Vector3Dd nApex = new Vector3Dd(nr * Math.cos((a0 + a1) / 2),
                    nr * Math.sin((a0 + a1) / 2), nz);
                addTriangle(apex, nApex, (u0 + u1) / 2, 0,
                    new Vector3Dd(r1 * c1, r1 * s1, z1), n1, u1, 1,
                    new Vector3Dd(r1 * c0, r1 * s0, z1), n0, u0, 1);
            }
            else {
                addQuad(
                    new Vector3Dd(r0 * c0, r0 * s0, z0), n0, u0, 0,
                    new Vector3Dd(r0 * c1, r0 * s1, z0), n1, u1, 0,
                    new Vector3Dd(r1 * c1, r1 * s1, z1), n1, u1, 1,
                    new Vector3Dd(r1 * c0, r1 * s0, z1), n0, u0, 1);
            }
        }
    }

    /**
    Adds a flat ring (or disk, when the inner radius is zero) perpendicular
    to the Z axis. Nothing is added for a ring of zero area.

    @param z height of the ring
    @param innerRadius inner radius
    @param outerRadius outer radius
    @param facingUp true if the normal is +Z, false for -Z
    @param slices number of divisions around the axis
    */
    public void addDisk(double z, double innerRadius, double outerRadius,
                        boolean facingUp, int slices)
    {
        if ( outerRadius <= innerRadius || outerRadius < EPSILON ) {
            return;
        }
        Vector3Dd n = new Vector3Dd(0, 0, facingUp ? 1 : -1);

        for ( int i = 0; i < slices; i++ ) {
            double a0 = 2 * Math.PI * i / slices;
            double a1 = 2 * Math.PI * (i + 1) / slices;
            double c0 = Math.cos(a0);
            double s0 = Math.sin(a0);
            double c1 = Math.cos(a1);
            double s1 = Math.sin(a1);
            Vector3Dd o0 = new Vector3Dd(outerRadius * c0, outerRadius * s0, z);
            Vector3Dd o1 = new Vector3Dd(outerRadius * c1, outerRadius * s1, z);
            double uo0 = 0.5 + 0.5 * c0;
            double vo0 = 0.5 + 0.5 * s0;
            double uo1 = 0.5 + 0.5 * c1;
            double vo1 = 0.5 + 0.5 * s1;

            if ( innerRadius < EPSILON ) {
                Vector3Dd center = new Vector3Dd(0, 0, z);
                if ( facingUp ) {
                    addTriangle(center, n, 0.5, 0.5, o0, n, uo0, vo0, o1, n, uo1, vo1);
                }
                else {
                    addTriangle(center, n, 0.5, 0.5, o1, n, uo1, vo1, o0, n, uo0, vo0);
                }
            }
            else {
                Vector3Dd i0 = new Vector3Dd(innerRadius * c0, innerRadius * s0, z);
                Vector3Dd i1 = new Vector3Dd(innerRadius * c1, innerRadius * s1, z);
                if ( facingUp ) {
                    addQuad(i0, n, 0.5, 0.5, o0, n, uo0, vo0, o1, n, uo1, vo1, i1, n, 0.5, 0.5);
                }
                else {
                    addQuad(i0, n, 0.5, 0.5, i1, n, 0.5, 0.5, o1, n, uo1, vo1, o0, n, uo0, vo0);
                }
            }
        }
    }

    /**
    Makes the built arrays visible from both sides, as needed by open
    surfaces (i.e. a patch or a height field): each triangle gets a back side
    copy with the opposite winding and vectors, so it is lit and culled as
    the front one is, with no special shader support.
    @param doubleSided true to add the back sides when building
    */
    public void setDoubleSided(boolean doubleSided)
    {
        this.doubleSided = doubleSided;
    }

    /**
    @return the arrays of the triangles added (and their back sides, if
    double sided)
    */
    public TriangleArrays buildArrays()
    {
        ArrayList<float[]> all = new ArrayList<float[]>(vertices);
        int frontCount = vertices.size();

        if ( doubleSided ) {
            addBackSides(all, frontCount);
        }

        int count = all.size();
        float[] positions = new float[count * 3];
        float[] normals = new float[count * 3];
        float[] uvs = new float[count * 2];
        float[] tangents = withTangentFrames ? new float[count * 3] : null;
        float[] biNormals = withTangentFrames ? new float[count * 3] : null;

        for ( int i = 0; i < count; i++ ) {
            float[] v = all.get(i);

            System.arraycopy(v, 0, positions, i * 3, 3);
            System.arraycopy(v, 3, normals, i * 3, 3);
            System.arraycopy(v, 6, uvs, i * 2, 2);
            if ( withTangentFrames ) {
                System.arraycopy(v, 8, tangents, i * 3, 3);
                System.arraycopy(v, 11, biNormals, i * 3, 3);
            }
        }
        return new TriangleArrays(positions, normals, uvs, tangents, biNormals,
            frontCount, characteristicSize);
    }

    /**
    Keeps a vertex: x y z, nx ny nz, u v and, with tangent frames,
    tx ty tz, bx by bz.
    */
    private void addVertex(Vector3Dd p, Vector3Dd n, double u, double v)
    {
        Vector3Dd normal = n.normalized();

        if ( !withTangentFrames ) {
            vertices.add(new float[] {
                (float)p.x(), (float)p.y(), (float)p.z(),
                (float)normal.x(), (float)normal.y(), (float)normal.z(),
                (float)u, (float)v
            });
            return;
        }
        Vector3Dd reference = Math.abs(normal.z()) < 0.9 ? new Vector3Dd(0, 0, 1) : new Vector3Dd(1, 0, 0);
        Vector3Dd tangent = reference.crossProduct(normal).normalized();
        Vector3Dd binormal = normal.crossProduct(tangent).normalized();

        vertices.add(new float[] {
            (float)p.x(), (float)p.y(), (float)p.z(),
            (float)normal.x(), (float)normal.y(), (float)normal.z(),
            (float)u, (float)v,
            (float)tangent.x(), (float)tangent.y(), (float)tangent.z(),
            (float)binormal.x(), (float)binormal.y(), (float)binormal.z()
        });
    }

    /**
    Appends a back side copy of the first triangles: vertices in reverse order
    and all vectors (normal and, if any, tangent and binormal) negated.
    @param all vertices being built
    @param frontCount number of vertices of the front sides
    */
    private static void addBackSides(ArrayList<float[]> all, int frontCount)
    {
        for ( int t = 0; t + 2 < frontCount; t += 3 ) {
            for ( int k = 2; k >= 0; k-- ) {
                float[] v = all.get(t + k).clone();

                for ( int c = 3; c < 6; c++ ) {
                    v[c] = -v[c];
                }
                for ( int c = 8; c < v.length; c++ ) {
                    v[c] = -v[c];
                }
                all.add(v);
            }
        }
    }
}
