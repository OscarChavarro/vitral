package vsdk.toolkit.render;

// VSDK classes
import vsdk.toolkit.environment.geometry.surface.Md2Mesh;
import vsdk.toolkit.environment.geometry.surface.QuantizedVertexNormals;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;

/**
Builds the triangles of the current pose of an animated `Md2Mesh`, shared by
every adapter that draws it: the pose interpolates linearly the positions
and normals (from `QuantizedVertexNormals`) between the current key frame of the
current animation and the next one (the animation loops), at the fraction
of the frame given by the elapsed time.

The triangles come from the OpenGL commands of the model (its strips first,
then its fans) when it has them, else from its triangle list. The texture
coordinate v is flipped (1 - v), as images are stored top down.
*/
public final class Md2FrameBuilder
{
    /**
    Vertex arrays of a pose: three consecutive vertices make a triangle.
    */
    public static final class Frame
    {
        private final float[] positions;
        private final float[] normals;
        private final float[] uvs;

        public Frame(float[] positions, float[] normals, float[] uvs)
        {
            this.positions = positions;
            this.normals = normals;
            this.uvs = uvs;
        }

        /** @return x, y, z of each vertex */
        public float[] getPositions()
        {
            return positions;
        }

        /** @return interpolated (not normalized) normal of each vertex */
        public float[] getNormals()
        {
            return normals;
        }

        /** @return u, v of each vertex */
        public float[] getUvs()
        {
            return uvs;
        }

        public int getVertexCount()
        {
            return positions.length / 3;
        }
    }

    private Md2FrameBuilder()
    {
    }

    /**
    @param meshRef an animated model
    @return the key frame of the pose, the next key frame and the fraction
    of the way between them (as a float), as {frame, nextFrame, t}
    */
    /// BORROW: `meshRef`: valid during the call.
    public static float[] selectFrames(Md2Mesh meshRef)
    {
        short[] animStartEnd = new short[2];

        meshRef.returnStartEndAnim(meshRef.getCurrentAnimationInd(), animStartEnd);
        float t = meshRef.getElapsedTimeSeg() / meshRef.getFrameTimeSeg();
        int length = (animStartEnd[1] - animStartEnd[0] + 1);
        if ( length <= 0 ) {
            length = 1;
        }
        int frame = ((int)t % length) + animStartEnd[0];
        t = t - (int)t;
        int nextFrame = (frame == animStartEnd[1]) ? animStartEnd[0] : frame + 1;
        return new float[] { frame, nextFrame, t };
    }

    /**
    @param meshRef an animated model
    @return the triangles of its current pose, or null if it has no frames
    */
    /// BORROW: `meshRef`: valid during the call.
    /// OWN (return): new object; the caller holds it.
    public static Frame buildFrame(Md2Mesh meshRef)
    {
        if ( meshRef == null || meshRef.getFrameVertices().isEmpty() ||
             meshRef.getFrameNormalIndices().isEmpty() ) {
            return null;
        }
        float[] selection = selectFrames(meshRef);
        int frame = (int)selection[0];
        int nextFrame = (int)selection[1];
        float t = selection[2];
        Interpolation in = new Interpolation(meshRef.getFrameVertices().get(frame),
            meshRef.getFrameVertices().get(nextFrame),
            meshRef.getFrameNormalIndices().get(frame),
            meshRef.getFrameNormalIndices().get(nextFrame), t,
            countVertices(meshRef));

        if ( !meshRef.getGlCmdVertIndexStrip().isEmpty() ||
             !meshRef.getGlCmdVertIndexFan().isEmpty() ) {
            for ( int i = 0; i < meshRef.getGlCmdVertIndexStrip().size(); i++ ) {
                int[] strip = meshRef.getGlCmdVertIndexStrip().get(i);
                float[] uv = meshRef.getGlCmdTexCoordsStrip().get(i);
                for ( int j = 2; j < strip.length; j++ ) {
                    // Every other triangle of a strip is turned around
                    int ia = ((j & 1) == 0) ? j - 2 : j - 1;
                    int ib = ((j & 1) == 0) ? j - 1 : j - 2;
                    in.add(strip[ia], uv[ia * 2], uv[ia * 2 + 1]);
                    in.add(strip[ib], uv[ib * 2], uv[ib * 2 + 1]);
                    in.add(strip[j], uv[j * 2], uv[j * 2 + 1]);
                }
            }
            for ( int i = 0; i < meshRef.getGlCmdVertIndexFan().size(); i++ ) {
                int[] fan = meshRef.getGlCmdVertIndexFan().get(i);
                float[] uv = meshRef.getGlCmdTexCoordsFan().get(i);
                for ( int j = 2; j < fan.length; j++ ) {
                    in.add(fan[0], uv[0], uv[1]);
                    in.add(fan[j - 1], uv[(j - 1) * 2], uv[(j - 1) * 2 + 1]);
                    in.add(fan[j], uv[j * 2], uv[j * 2 + 1]);
                }
            }
        }
        else {
            for ( int i = 0; i < meshRef.getNumTriangles(); i++ ) {
                for ( int j = 0; j < 3; j++ ) {
                    int vIndex = meshRef.getTriangles()[i * 2][j];
                    int tIndex = meshRef.getTriangles()[i * 2 + 1][j];
                    in.add(vIndex, meshRef.getTexCoords()[tIndex * 2],
                        meshRef.getTexCoords()[tIndex * 2 + 1]);
                }
            }
        }
        return new Frame(in.positions, in.normals, in.uvs);
    }

    /**
    @return number of vertices of the triangles of the model
    */
    /// BORROW: `meshRef`: valid during the call.
    private static int countVertices(Md2Mesh meshRef)
    {
        int count = 0;

        if ( !meshRef.getGlCmdVertIndexStrip().isEmpty() ||
             !meshRef.getGlCmdVertIndexFan().isEmpty() ) {
            for ( int[] strip : meshRef.getGlCmdVertIndexStrip() ) {
                count += Math.max(0, strip.length - 2) * 3;
            }
            for ( int[] fan : meshRef.getGlCmdVertIndexFan() ) {
                count += Math.max(0, fan.length - 2) * 3;
            }
            return count;
        }
        return meshRef.getNumTriangles() * 3;
    }

    /**
    Fills the arrays of a pose, one vertex at a time.
    */
    private static final class Interpolation
    {
        private final float[] verts;
        private final float[] nextVerts;
        private final short[] normalIdx;
        private final short[] nextNormalIdx;
        private final float interpolationFactor;
        private final float[] positions;
        private final float[] normals;
        private final float[] uvs;
        private int addedVertexCount;

        private Interpolation(float[] verts, float[] nextVerts,
                              short[] normalIdx, short[] nextNormalIdx,
                              float interpolationFactor, int vertexCount)
        {
            this.verts = verts;
            this.nextVerts = nextVerts;
            this.normalIdx = normalIdx;
            this.nextNormalIdx = nextNormalIdx;
            this.interpolationFactor = interpolationFactor;
            this.positions = new float[vertexCount * 3];
            this.normals = new float[vertexCount * 3];
            this.uvs = new float[vertexCount * 2];
            this.addedVertexCount = 0;
        }

        private float interpolate(float from, float to)
        {
            return from + interpolationFactor * (to - from);
        }

        private void add(int vIndex, float u, float v)
        {
            int vi3 = vIndex * 3;
            final Vector3Dd normal = QuantizedVertexNormals.get(normalIdx[vIndex]);
            final Vector3Dd nextNormal = QuantizedVertexNormals.get(nextNormalIdx[vIndex]);

            for ( int k = 0; k < 3; k++ ) {
                positions[addedVertexCount * 3 + k] = verts[vi3 + k] +
                    interpolationFactor * (nextVerts[vi3 + k] - verts[vi3 + k]);
            }
            normals[addedVertexCount * 3] = interpolate((float)normal.x(), (float)nextNormal.x());
            normals[addedVertexCount * 3 + 1] = interpolate((float)normal.y(), (float)nextNormal.y());
            normals[addedVertexCount * 3 + 2] = interpolate((float)normal.z(), (float)nextNormal.z());
            uvs[addedVertexCount * 2] = u;
            uvs[addedVertexCount * 2 + 1] = 1.0f - v;
            addedVertexCount++;
        }
    }
}
