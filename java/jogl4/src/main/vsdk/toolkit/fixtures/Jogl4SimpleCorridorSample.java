package vsdk.toolkit.fixtures;

import java.nio.FloatBuffer;

import com.jogamp.common.nio.Buffers;
import com.jogamp.opengl.GL4;

import vsdk.toolkit.mathCore.linealAlgebra.Matrix4x4d;
import vsdk.toolkit.render.gizmo.Gizmo3DDrawList;
import vsdk.toolkit.render.jogl.Jogl4MatrixRenderer;
import vsdk.toolkit.render.jogl.Jogl4ShaderProgramUtil;

/**
Draws the `SimpleCorridorSample` of `base` with the GL4 pipeline, from one
vertex buffer of its triangles and their colors.
*/
public class Jogl4SimpleCorridorSample
{
    private final SimpleCorridorSample corridor;

    private boolean initialized;
    private int shaderProgramId;
    private int vertexArrayId;
    private int positionBufferId;
    private int colorBufferId;
    private int modelViewProjectionLocalLoc;
    private int withTextureLoc;
    private int withVertexColorsLoc;
    private int diffuseColorLoc;
    private int vertexCount;

    public Jogl4SimpleCorridorSample()
    {
        corridor = new SimpleCorridorSample();
    }

    public void drawGL(GL4 gl, Matrix4x4d modelViewProjection)
    {
        if ( !initialized ) {
            initialize(gl);
        }

        gl.glEnable(GL4.GL_CULL_FACE);
        gl.glCullFace(GL4.GL_BACK);

        gl.glUseProgram(shaderProgramId);
        gl.glUniformMatrix4fv(
            modelViewProjectionLocalLoc,
            1,
            false,
            Jogl4MatrixRenderer.toColumnMajorFloatArray(modelViewProjection),
            0);

        if ( withTextureLoc >= 0 ) {
            gl.glUniform1i(withTextureLoc, 0);
        }
        if ( withVertexColorsLoc >= 0 ) {
            gl.glUniform1i(withVertexColorsLoc, 1);
        }
        if ( diffuseColorLoc >= 0 ) {
            gl.glUniform3f(diffuseColorLoc, 1.0f, 1.0f, 1.0f);
        }

        gl.glBindVertexArray(vertexArrayId);
        gl.glDrawArrays(GL4.GL_TRIANGLES, 0, vertexCount);
        gl.glBindVertexArray(0);
        gl.glUseProgram(0);
    }

    public void dispose(GL4 gl)
    {
        int[] tmp = new int[1];

        if ( positionBufferId != 0 ) {
            tmp[0] = positionBufferId;
            gl.glDeleteBuffers(1, tmp, 0);
            positionBufferId = 0;
        }

        if ( colorBufferId != 0 ) {
            tmp[0] = colorBufferId;
            gl.glDeleteBuffers(1, tmp, 0);
            colorBufferId = 0;
        }

        if ( vertexArrayId != 0 ) {
            tmp[0] = vertexArrayId;
            gl.glDeleteVertexArrays(1, tmp, 0);
            vertexArrayId = 0;
        }

        if ( shaderProgramId != 0 ) {
            gl.glDeleteProgram(shaderProgramId);
            shaderProgramId = 0;
        }

        initialized = false;
        vertexCount = 0;
    }

    private void initialize(GL4 gl)
    {
        float[][] geometry = buildGeometry();
        float[] positions = geometry[0];
        float[] colors = geometry[1];

        shaderProgramId = Jogl4ShaderProgramUtil.createProgramFromFiles(
            gl,
            "constantVertexShader.glsl",
            "constantPixelShader.glsl");

        modelViewProjectionLocalLoc = gl.glGetUniformLocation(shaderProgramId, "modelViewProjectionLocal");
        if ( modelViewProjectionLocalLoc < 0 ) {
            throw new IllegalStateException("Missing modelViewProjectionLocal uniform");
        }
        withTextureLoc = gl.glGetUniformLocation(shaderProgramId, "withTexture");
        withVertexColorsLoc = gl.glGetUniformLocation(shaderProgramId, "withVertexColors");
        diffuseColorLoc = gl.glGetUniformLocation(shaderProgramId, "diffuseColor");

        int[] tmp = new int[1];

        gl.glGenVertexArrays(1, tmp, 0);
        vertexArrayId = tmp[0];
        gl.glBindVertexArray(vertexArrayId);

        gl.glGenBuffers(1, tmp, 0);
        positionBufferId = tmp[0];
        gl.glBindBuffer(GL4.GL_ARRAY_BUFFER, positionBufferId);
        FloatBuffer posBuffer = Buffers.newDirectFloatBuffer(positions);
        gl.glBufferData(
            GL4.GL_ARRAY_BUFFER,
            (long)positions.length * Float.BYTES,
            posBuffer,
            GL4.GL_STATIC_DRAW);
        gl.glEnableVertexAttribArray(0);
        gl.glVertexAttribPointer(0, 3, GL4.GL_FLOAT, false, 0, 0L);

        gl.glGenBuffers(1, tmp, 0);
        colorBufferId = tmp[0];
        gl.glBindBuffer(GL4.GL_ARRAY_BUFFER, colorBufferId);
        FloatBuffer colorBuffer = Buffers.newDirectFloatBuffer(colors);
        gl.glBufferData(
            GL4.GL_ARRAY_BUFFER,
            (long)colors.length * Float.BYTES,
            colorBuffer,
            GL4.GL_STATIC_DRAW);
        gl.glEnableVertexAttribArray(1);
        gl.glVertexAttribPointer(1, 3, GL4.GL_FLOAT, false, 0, 0L);

        gl.glBindBuffer(GL4.GL_ARRAY_BUFFER, 0);
        gl.glBindVertexArray(0);

        vertexCount = positions.length / 3;
        initialized = true;
    }

    /**
    @return the positions and the RGB colors of the triangles of the
    corridor (see `SimpleCorridorSample.paint`)
    */
    private float[][] buildGeometry()
    {
        Gizmo3DDrawList list = new Gizmo3DDrawList();
        int count = 0;

        corridor.paint(list);
        for ( Gizmo3DDrawList.Primitive p : list.getPrimitives() ) {
            count += p.getNumberOfVertices();
        }
        float[] positions = new float[count * 3];
        float[] colors = new float[count * 3];
        int offset = 0;
        for ( Gizmo3DDrawList.Primitive p : list.getPrimitives() ) {
            float[] pp = p.buildPositions();
            System.arraycopy(pp, 0, positions, offset, pp.length);
            System.arraycopy(p.buildRgbColors(), 0, colors, offset, pp.length);
            offset += pp.length;
        }
        return new float[][] { positions, colors };
    }
}
