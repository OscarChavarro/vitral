package vsdk.toolkit.render.jogl.volume;

import static vsdk.toolkit.render.jogl.Jogl4ShaderUniforms.*;
import java.nio.FloatBuffer;
import java.util.List;

import com.jogamp.common.nio.Buffers;
import com.jogamp.opengl.GL;
import com.jogamp.opengl.GL2GL3;
import com.jogamp.opengl.GL4;

import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.common.linealAlgebra.Matrix4x4d;
import vsdk.toolkit.common.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.camera.Camera;
import vsdk.toolkit.environment.geometry.volume.Arrow;
import vsdk.toolkit.environment.light.Light;
import vsdk.toolkit.environment.material.RendererConfiguration;
import vsdk.toolkit.environment.material.SimpleMaterial;
import vsdk.toolkit.render.GeometryTessellator;
import vsdk.toolkit.render.TriangleArrayBuilder;
import vsdk.toolkit.render.jogl.Jogl4RendererConfigurationShaderSelector;
import vsdk.toolkit.render.jogl.Jogl4Renderer;
import vsdk.toolkit.render.jogl.Jogl4MeshBuilder;
import vsdk.toolkit.render.jogl.Jogl4MeshRenderer;
import vsdk.toolkit.render.jogl.Jogl4MatrixRenderer;

/**
Renders an `Arrow` with the GL4 pipeline, in two ways: `draw` with its own
mesh of `SLICES` divisions (as needed by the gizmos, see
`GeometryTessellator.tessellateArrow`), and, through
`Jogl4GeometryRenderer`, from the mesh built by `GeometryTessellator` (cached by its
parameters), that honors every bit of the `RendererConfiguration` as the
other geometries.
*/
public class Jogl4ArrowRenderer extends Jogl4Renderer {
    private static final int SLICES = 16;
    private static final float SURFACE_POLYGON_OFFSET_FACTOR = 1.0f;
    private static final float SURFACE_POLYGON_OFFSET_UNITS = 1.0f;

    private static int vaoId;
    private static int positionVboId;
    private static int normalVboId;
    private static int uvVboId;
    private static int vertexCount;
    private static boolean initialized;
    private static double meshBaseRadius = Double.NaN;
    private static double meshHeadRadius = Double.NaN;
    private static double meshBaseLength = Double.NaN;
    private static double meshHeadLength = Double.NaN;

    /**
     * Draws a single arrow instance.
     *
     * @param gl         GL4 context
     * @param arrow      source geometry (defines radii and lengths for mesh generation)
     * @param modelMatrix object-to-world matrix (T×R×S)
     * @param projection  pre-computed view-projection matrix
     * @param camera      active camera
     * @param lights      scene lights
     * @param material    surface material
     * @param quality     renderer configuration flags
     */
    public static void draw(
        GL4 gl,
        Arrow arrow,
        Matrix4x4d modelMatrix,
        Matrix4x4d projection,
        Camera camera,
        List<Light> lights,
        SimpleMaterial material,
        RendererConfiguration quality)
    {
        if ( gl == null || arrow == null || modelMatrix == null || projection == null ) {
            return;
        }
        if ( camera == null || lights == null || lights.isEmpty() || material == null ) {
            return;
        }

        ensureMesh(gl, arrow);

        Matrix4x4d mvp = projection.multiply(modelMatrix);
        Matrix4x4d modelIt = modelMatrix.invert().transpose();

        int program = Jogl4RendererConfigurationShaderSelector.selectSurfaceShaderProgram(
                gl, quality, false, false);

        configureProgram(gl, program, mvp, modelMatrix, modelIt, camera, lights, material, quality);

        gl.glEnable(GL.GL_DEPTH_TEST);
        gl.glDepthMask(true);
        gl.glDepthFunc(GL.GL_LESS);
        gl.glEnable(GL.GL_CULL_FACE);
        gl.glCullFace(GL.GL_BACK);
        gl.glEnable(GL.GL_POLYGON_OFFSET_FILL);
        gl.glPolygonOffset(SURFACE_POLYGON_OFFSET_FACTOR, SURFACE_POLYGON_OFFSET_UNITS);
        gl.glPolygonMode(GL.GL_FRONT_AND_BACK, GL2GL3.GL_FILL);

        gl.glBindVertexArray(vaoId);
        gl.glDrawArrays(GL.GL_TRIANGLES, 0, vertexCount);
        gl.glBindVertexArray(0);

        gl.glDisable(GL.GL_POLYGON_OFFSET_FILL);
        gl.glDisable(GL.GL_CULL_FACE);

        Jogl4RendererConfigurationShaderSelector.deactivateShader(gl);
    }

    public static void dispose(GL4 gl) {
        int[] tmp = new int[1];

        if ( positionVboId != 0 ) {
            tmp[0] = positionVboId;
            gl.glDeleteBuffers(1, tmp, 0);
            positionVboId = 0;
        }
        if ( normalVboId != 0 ) {
            tmp[0] = normalVboId;
            gl.glDeleteBuffers(1, tmp, 0);
            normalVboId = 0;
        }
        if ( uvVboId != 0 ) {
            tmp[0] = uvVboId;
            gl.glDeleteBuffers(1, tmp, 0);
            uvVboId = 0;
        }
        if ( vaoId != 0 ) {
            tmp[0] = vaoId;
            gl.glDeleteVertexArrays(1, tmp, 0);
            vaoId = 0;
        }

        vertexCount = 0;
        meshBaseRadius = Double.NaN;
        meshHeadRadius = Double.NaN;
        meshBaseLength = Double.NaN;
        meshHeadLength = Double.NaN;
        initialized = false;
    }

    public static void ensureMesh(GL4 gl, Arrow arrow) {
        if ( initialized && matchesMesh(arrow) ) {
            return;
        }

        if ( initialized ) {
            dispose(gl);
        }

        TriangleArrayBuilder.TriangleArrays mesh =
            GeometryTessellator.tessellateArrow(arrow, SLICES, false);

        uploadMesh(gl, mesh);
        meshBaseRadius = arrow.getBaseRadius();
        meshHeadRadius = arrow.getHeadRadius();
        meshBaseLength = arrow.getBaseLength();
        meshHeadLength = arrow.getHeadLength();
        initialized = true;
    }

    private static boolean matchesMesh(Arrow arrow) {
        return Double.compare(meshBaseRadius, arrow.getBaseRadius()) == 0 &&
            Double.compare(meshHeadRadius, arrow.getHeadRadius()) == 0 &&
            Double.compare(meshBaseLength, arrow.getBaseLength()) == 0 &&
            Double.compare(meshHeadLength, arrow.getHeadLength()) == 0;
    }

    private static void configureProgram(
        GL4 gl,
        int programId,
        Matrix4x4d modelViewProjection,
        Matrix4x4d modelViewLocal,
        Matrix4x4d modelViewITLocal,
        Camera camera,
        List<Light> lights,
        SimpleMaterial material,
        RendererConfiguration quality)
    {
        ColorRgb kd = material.getDiffuse();
        Jogl4RendererConfigurationShaderSelector.activateShader(
                gl, programId, modelViewProjection, quality,
                (float)kd.r(), (float)kd.g(), (float)kd.b());

        setMatrix(gl, programId, "modelViewLocal", modelViewLocal);
        setMatrix(gl, programId, "modelViewITLocal", modelViewITLocal);
        setVector3(gl, programId, "cameraPositionGlobal", camera.getPosition());

        int lightCount = 0;
        for ( Light light : lights ) {
            if ( light == null ) {
                continue;
            }
            setVector3(gl, programId, "lightPositionsGlobal[" + lightCount + "]",
                    light.getPosition());
            setVector3(gl, programId, "lightColorsGlobal[" + lightCount + "]",
                    light.getEmission());
            lightCount++;
        }
        setInt(gl, programId, "numberOfLights", lightCount);
        setVector3(gl, programId, "ambientColor", material.getAmbient());
        setVector3(gl, programId, "diffuseColor", material.getDiffuse());
        setVector3(gl, programId, "specularColor", material.getSpecular());
        setFloat(gl, programId, "phongExponent", (float)material.getPhongExponent());
        setInt(gl, programId, "withTexture", 0);
        setInt(gl, programId, "withBumpMap", 0);
    }

    private static void uploadMesh(GL4 gl, TriangleArrayBuilder.TriangleArrays mesh) {
        int[] tmp = new int[1];

        gl.glGenVertexArrays(1, tmp, 0);
        vaoId = tmp[0];

        gl.glGenBuffers(1, tmp, 0);
        positionVboId = tmp[0];

        gl.glGenBuffers(1, tmp, 0);
        normalVboId = tmp[0];

        gl.glGenBuffers(1, tmp, 0);
        uvVboId = tmp[0];

        gl.glBindVertexArray(vaoId);

        uploadBuffer(gl, positionVboId, 0, 3, mesh.getPositions());
        uploadBuffer(gl, normalVboId, 1, 3, mesh.getNormals());
        uploadBuffer(gl, uvVboId, 2, 2, mesh.getUvs());

        gl.glBindBuffer(GL.GL_ARRAY_BUFFER, 0);
        gl.glBindVertexArray(0);

        vertexCount = mesh.getVertexCount();
    }

    private static void uploadBuffer(GL4 gl, int bufferId, int attrib, int size, float[] data) {
        FloatBuffer buf = Buffers.newDirectFloatBuffer(data);
        gl.glBindBuffer(GL.GL_ARRAY_BUFFER, bufferId);
        gl.glBufferData(GL.GL_ARRAY_BUFFER, (long)data.length * Float.BYTES, buf, GL.GL_STATIC_DRAW);
        gl.glEnableVertexAttribArray(attrib);
        gl.glVertexAttribPointer(attrib, size, GL.GL_FLOAT, false, 0, 0L);
    }
}
