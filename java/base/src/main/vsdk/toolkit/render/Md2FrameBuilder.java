package vsdk.toolkit.render;

// VSDK classes
import vsdk.toolkit.environment.geometry.surface.Md2Mesh;

/**
Builds the triangles of the current pose of an animated `Md2Mesh`, shared by
every adapter that draws it: the pose interpolates linearly the positions
and normals (from `Md2Mesh.anorms`) between the current key frame of the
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
    @param mesh an animated model
    @return the key frame of the pose, the next key frame and the fraction
    of the way between them (as a float), as {frame, nextFrame, t}
    */
    public static float[] selectFrames(Md2Mesh mesh)
    {
        short[] animStartEnd = new short[2];

        mesh.returnStartEndAnim(mesh.getCurrentAnimationInd(), animStartEnd);
        float t = mesh.getElapsedTimeSeg() / mesh.getFrameTimeSeg();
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
    @param mesh an animated model
    @return the triangles of its current pose, or null if it has no frames
    */
    public static Frame buildFrame(Md2Mesh mesh)
    {
        if ( mesh == null || mesh.getFrameVertices().isEmpty() ||
             mesh.getFrameNormalIndices().isEmpty() ) {
            return null;
        }
        float[] selection = selectFrames(mesh);
        int frame = (int)selection[0];
        int nextFrame = (int)selection[1];
        float t = selection[2];
        Interpolation in = new Interpolation(mesh.getFrameVertices().get(frame),
            mesh.getFrameVertices().get(nextFrame),
            mesh.getFrameNormalIndices().get(frame),
            mesh.getFrameNormalIndices().get(nextFrame), t,
            countVertices(mesh));

        if ( !mesh.getGlCmdVertIndexStrip().isEmpty() ||
             !mesh.getGlCmdVertIndexFan().isEmpty() ) {
            for ( int i = 0; i < mesh.getGlCmdVertIndexStrip().size(); i++ ) {
                int[] strip = mesh.getGlCmdVertIndexStrip().get(i);
                float[] uv = mesh.getGlCmdTexCoordsStrip().get(i);
                for ( int j = 2; j < strip.length; j++ ) {
                    // Every other triangle of a strip is turned around
                    int ia = ((j & 1) == 0) ? j - 2 : j - 1;
                    int ib = ((j & 1) == 0) ? j - 1 : j - 2;
                    in.add(strip[ia], uv[ia * 2], uv[ia * 2 + 1]);
                    in.add(strip[ib], uv[ib * 2], uv[ib * 2 + 1]);
                    in.add(strip[j], uv[j * 2], uv[j * 2 + 1]);
                }
            }
            for ( int i = 0; i < mesh.getGlCmdVertIndexFan().size(); i++ ) {
                int[] fan = mesh.getGlCmdVertIndexFan().get(i);
                float[] uv = mesh.getGlCmdTexCoordsFan().get(i);
                for ( int j = 2; j < fan.length; j++ ) {
                    in.add(fan[0], uv[0], uv[1]);
                    in.add(fan[j - 1], uv[(j - 1) * 2], uv[(j - 1) * 2 + 1]);
                    in.add(fan[j], uv[j * 2], uv[j * 2 + 1]);
                }
            }
        }
        else {
            for ( int i = 0; i < mesh.getNumTriangles(); i++ ) {
                for ( int j = 0; j < 3; j++ ) {
                    int vIndex = mesh.getTriangles()[i * 2][j];
                    int tIndex = mesh.getTriangles()[i * 2 + 1][j];
                    in.add(vIndex, mesh.getTexCoords()[tIndex * 2],
                        mesh.getTexCoords()[tIndex * 2 + 1]);
                }
            }
        }
        return new Frame(in.positions, in.normals, in.uvs);
    }

    /**
    @return number of vertices of the triangles of the model
    */
    private static int countVertices(Md2Mesh mesh)
    {
        int count = 0;

        if ( !mesh.getGlCmdVertIndexStrip().isEmpty() ||
             !mesh.getGlCmdVertIndexFan().isEmpty() ) {
            for ( int[] strip : mesh.getGlCmdVertIndexStrip() ) {
                count += Math.max(0, strip.length - 2) * 3;
            }
            for ( int[] fan : mesh.getGlCmdVertIndexFan() ) {
                count += Math.max(0, fan.length - 2) * 3;
            }
            return count;
        }
        return mesh.getNumTriangles() * 3;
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

        private void add(int vIndex, float u, float v)
        {
            int vi3 = vIndex * 3;
            float[] normal = Md2Mesh.anorms[normalIdx[vIndex]];
            float[] normalN = Md2Mesh.anorms[nextNormalIdx[vIndex]];

            for ( int k = 0; k < 3; k++ ) {
                positions[addedVertexCount * 3 + k] = verts[vi3 + k] +
                    interpolationFactor * (nextVerts[vi3 + k] - verts[vi3 + k]);
                normals[addedVertexCount * 3 + k] = normal[k] +
                    interpolationFactor * (normalN[k] - normal[k]);
            }
            uvs[addedVertexCount * 2] = u;
            uvs[addedVertexCount * 2 + 1] = 1.0f - v;
            addedVertexCount++;
        }
    }
}
