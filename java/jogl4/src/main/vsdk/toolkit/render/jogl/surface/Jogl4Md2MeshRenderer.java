package vsdk.toolkit.render.jogl.surface;

import static vsdk.toolkit.render.jogl.Jogl4ShaderUniforms.*;
import java.nio.FloatBuffer;
import java.util.ArrayList;
import java.util.List;

import com.jogamp.common.nio.Buffers;
import com.jogamp.opengl.GL4;

import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.mathCore.linealAlgebra.Matrix4x4d;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.camera.Camera;
import vsdk.toolkit.environment.geometry.surface.Md2Mesh;
import vsdk.toolkit.environment.light.Light;
import vsdk.toolkit.environment.material.RendererConfiguration;
import vsdk.toolkit.environment.material.SimpleMaterial;
import vsdk.toolkit.media.image.Image;
import vsdk.toolkit.render.Md2FrameBuilder;
import vsdk.toolkit.render.jogl.Jogl4RendererConfigurationShaderSelector;
import vsdk.toolkit.render.jogl.Jogl4Renderer;
import vsdk.toolkit.render.jogl.Jogl4ImageRenderer;
import vsdk.toolkit.render.jogl.Jogl4MatrixRenderer;
import vsdk.toolkit.render.jogl.Jogl4IlluminationUniforms;

/**
Draws the current pose of an animated `Md2Mesh` (built by
`Md2FrameBuilder`) with the GL4 pipeline: surfaces, wires and points.
*/
public class Jogl4Md2MeshRenderer extends Jogl4Renderer
{
    private static final float SURFACE_POLYGON_OFFSET_FACTOR = 1.0f;
    private static final float SURFACE_POLYGON_OFFSET_UNITS = 1.0f;
    private static final float LINE_POLYGON_OFFSET_FACTOR = -1.0f;
    private static final float LINE_POLYGON_OFFSET_UNITS = -1.0f;

    private static int vaoId;
    private static int positionVboId;
    private static int normalVboId;
    private static int uvVboId;
    private static int vertexCount;
    private static int textureId;
    private static Image textureOwner;
    private static boolean initialized;

    public static void initGL(GL4 gl, Md2Mesh md2Mesh)
    {
        if ( initialized ) {
            return;
        }
        int[] arrays = new int[1];
        int[] buffers = new int[3];
        gl.glGenVertexArrays(1, arrays, 0);
        vaoId = arrays[0];
        gl.glGenBuffers(3, buffers, 0);
        positionVboId = buffers[0];
        normalVboId = buffers[1];
        uvVboId = buffers[2];
        initialized = true;
        textureId = 0;
        textureOwner = null;
        vertexCount = 0;
    }

    public static void draw(
        GL4 gl,
        Md2Mesh md2Mesh,
        Camera camera,
        Light light,
        RendererConfiguration quality,
        double xTranslation)
    {
        if ( md2Mesh == null || camera == null || light == null || quality == null ) {
            return;
        }
        initGL(gl, md2Mesh);

        Md2FrameBuilder.Frame frame = Md2FrameBuilder.buildFrame(md2Mesh);
        if ( frame == null || frame.getVertexCount() == 0 ) {
            return;
        }
        uploadFrame(gl, frame);

        textureId = updateTexture(gl, md2Mesh);
        boolean hasTexture = textureId > 0;
        boolean useTexture = quality.isTextureSet() && hasTexture;

        Matrix4x4d model = new Matrix4x4d();
        model = model.translation(xTranslation, 0.0, 0.0);
        Matrix4x4d projection = camera.calculateProjectionMatrix();
        Matrix4x4d mvp = projection.multiply(model);
        Matrix4x4d modelIT = model.invert().transpose();

        SimpleMaterial material = new SimpleMaterial();
        material = material.withAmbient(new ColorRgb(0.2, 0.2, 0.2));
        material = material.withDiffuse(new ColorRgb(0.8, 0.8, 0.8));
        material = material.withSpecular(new ColorRgb(1.0, 1.0, 1.0));
        material = material.withPhongExponent(32.0);

        if ( quality.isSurfacesSet() ) {
            int program = Jogl4RendererConfigurationShaderSelector
                .selectSurfaceShaderProgram(gl, quality, useTexture, false);
            configureProgram(gl, program, mvp, model, modelIT, camera, light,
                material, quality, useTexture);
            gl.glEnable(GL4.GL_DEPTH_TEST);
            gl.glDepthMask(true);
            gl.glDepthFunc(GL4.GL_LESS);
            gl.glEnable(GL4.GL_POLYGON_OFFSET_FILL);
            gl.glPolygonOffset(SURFACE_POLYGON_OFFSET_FACTOR, SURFACE_POLYGON_OFFSET_UNITS);
            gl.glDisable(GL4.GL_CULL_FACE);
            gl.glPolygonMode(GL4.GL_FRONT_AND_BACK, GL4.GL_FILL);
            render(gl);
            gl.glDisable(GL4.GL_POLYGON_OFFSET_FILL);
            Jogl4RendererConfigurationShaderSelector.deactivateShader(gl);
        }

        if ( quality.isWiresSet() ) {
            RendererConfiguration wireQuality = new RendererConfiguration();
            wireQuality.setTexture(false);
            wireQuality.setShadingType(RendererConfiguration.SHADING_TYPE_NOLIGHT);
            int program = Jogl4RendererConfigurationShaderSelector
                .selectSurfaceShaderProgram(gl, wireQuality, false, false);
            SimpleMaterial wireMaterial = new SimpleMaterial(material);
            wireMaterial = wireMaterial.withAmbient(new ColorRgb(0, 0, 0));
            wireMaterial = wireMaterial.withDiffuse(new ColorRgb(1, 1, 1));
            wireMaterial = wireMaterial.withSpecular(new ColorRgb(0, 0, 0));
            configureProgram(gl, program, mvp, model, modelIT, camera, light,
                wireMaterial, wireQuality, false);
            gl.glEnable(GL4.GL_DEPTH_TEST);
            gl.glDepthMask(false);
            gl.glDepthFunc(GL4.GL_LEQUAL);
            gl.glEnable(GL4.GL_POLYGON_OFFSET_LINE);
            gl.glPolygonOffset(LINE_POLYGON_OFFSET_FACTOR, LINE_POLYGON_OFFSET_UNITS);
            gl.glDisable(GL4.GL_CULL_FACE);
            gl.glPolygonMode(GL4.GL_FRONT_AND_BACK, GL4.GL_LINE);
            gl.glLineWidth(1.0f);
            render(gl);
            gl.glDisable(GL4.GL_POLYGON_OFFSET_LINE);
            Jogl4RendererConfigurationShaderSelector.deactivateShader(gl);
            gl.glPolygonMode(GL4.GL_FRONT_AND_BACK, GL4.GL_FILL);
        }

        if ( quality.isPointsSet() ) {
            RendererConfiguration pointQuality = new RendererConfiguration();
            pointQuality.setTexture(false);
            pointQuality.setShadingType(RendererConfiguration.SHADING_TYPE_NOLIGHT);
            int program = Jogl4RendererConfigurationShaderSelector
                .selectSurfaceShaderProgram(gl, pointQuality, false, false);
            SimpleMaterial pointMaterial = new SimpleMaterial(material);
            pointMaterial = pointMaterial.withAmbient(new ColorRgb(0, 0, 0));
            pointMaterial = pointMaterial.withDiffuse(new ColorRgb(1, 0, 0));
            pointMaterial = pointMaterial.withSpecular(new ColorRgb(0, 0, 0));
            configureProgram(gl, program, mvp, model, modelIT, camera, light,
                pointMaterial, pointQuality, false);
            gl.glEnable(GL4.GL_DEPTH_TEST);
            gl.glDepthMask(false);
            gl.glDepthFunc(GL4.GL_LEQUAL);
            gl.glDisable(GL4.GL_CULL_FACE);
            gl.glPointSize(4.0f);
            gl.glBindVertexArray(vaoId);
            gl.glDrawArrays(GL4.GL_POINTS, 0, vertexCount);
            gl.glBindVertexArray(0);
            Jogl4RendererConfigurationShaderSelector.deactivateShader(gl);
        }

        gl.glDepthMask(true);
        gl.glDepthFunc(GL4.GL_LESS);
        gl.glBindTexture(GL4.GL_TEXTURE_2D, 0);
    }

    public static void dispose(GL4 gl)
    {
        if ( textureOwner != null ) {
            Jogl4ImageRenderer.unload(gl, textureOwner);
            textureOwner = null;
            textureId = 0;
        }
        int[] ids = new int[1];
        if ( positionVboId != 0 ) {
            ids[0] = positionVboId;
            gl.glDeleteBuffers(1, ids, 0);
            positionVboId = 0;
        }
        if ( normalVboId != 0 ) {
            ids[0] = normalVboId;
            gl.glDeleteBuffers(1, ids, 0);
            normalVboId = 0;
        }
        if ( uvVboId != 0 ) {
            ids[0] = uvVboId;
            gl.glDeleteBuffers(1, ids, 0);
            uvVboId = 0;
        }
        if ( vaoId != 0 ) {
            ids[0] = vaoId;
            gl.glDeleteVertexArrays(1, ids, 0);
            vaoId = 0;
        }
        vertexCount = 0;
        initialized = false;
    }

    private static void configureProgram(
        GL4 gl,
        int program,
        Matrix4x4d mvp,
        Matrix4x4d model,
        Matrix4x4d modelIT,
        Camera camera,
        Light light,
        SimpleMaterial material,
        RendererConfiguration quality,
        boolean withTexture)
    {
        ColorRgb kd = material.getDiffuse();
        Jogl4RendererConfigurationShaderSelector.activateShader(
            gl,
            program,
            mvp,
            quality,
            (float)kd.r(),
            (float)kd.g(),
            (float)kd.b());

        setMatrix(gl, program, "modelViewLocal", model);
        setMatrix(gl, program, "modelViewITLocal", modelIT);
        setVector3(gl, program, "cameraPositionGlobal", camera.getPosition());
        List<Light> lights = new ArrayList<>();
        lights.add(light);
        Jogl4IlluminationUniforms.setSceneLights(gl, program, lights);
        setVector3(gl, program, "ambientColor", material.getAmbient());
        setVector3(gl, program, "diffuseColor", material.getDiffuse());
        setVector3(gl, program, "specularColor", material.getSpecular());
        setFloat(gl, program, "phongExponent", (float)material.getPhongExponent());
        setInt(gl, program, "withTexture", withTexture ? 1 : 0);
        setInt(gl, program, "withBumpMap", 0);

        if ( withTexture ) {
            gl.glActiveTexture(GL4.GL_TEXTURE0);
            gl.glBindTexture(GL4.GL_TEXTURE_2D, textureId);
        }
    }

    private static int updateTexture(GL4 gl, Md2Mesh md2Mesh)
    {
        if ( md2Mesh.getSkins() == null || md2Mesh.getSkins().length == 0 || md2Mesh.getSkins()[0] == null ) {
            textureOwner = null;
            textureId = 0;
            return 0;
        }
        Image current = md2Mesh.getSkins()[0];
        if ( current != textureOwner ) {
            textureOwner = current;
            textureId = Jogl4ImageRenderer.activate(gl, current);
        }
        return textureId;
    }

    private static void uploadFrame(GL4 gl, Md2FrameBuilder.Frame frame)
    {
        vertexCount = frame.getPositions().length / 3;
        gl.glBindVertexArray(vaoId);

        gl.glBindBuffer(GL4.GL_ARRAY_BUFFER, positionVboId);
        gl.glBufferData(
            GL4.GL_ARRAY_BUFFER,
            (long)frame.getPositions().length * Float.BYTES,
            toBuffer(frame.getPositions()),
            GL4.GL_STREAM_DRAW);
        gl.glEnableVertexAttribArray(0);
        gl.glVertexAttribPointer(0, 3, GL4.GL_FLOAT, false, 0, 0L);

        gl.glBindBuffer(GL4.GL_ARRAY_BUFFER, normalVboId);
        gl.glBufferData(
            GL4.GL_ARRAY_BUFFER,
            (long)frame.getNormals().length * Float.BYTES,
            toBuffer(frame.getNormals()),
            GL4.GL_STREAM_DRAW);
        gl.glEnableVertexAttribArray(1);
        gl.glVertexAttribPointer(1, 3, GL4.GL_FLOAT, false, 0, 0L);

        gl.glBindBuffer(GL4.GL_ARRAY_BUFFER, uvVboId);
        gl.glBufferData(
            GL4.GL_ARRAY_BUFFER,
            (long)frame.getUvs().length * Float.BYTES,
            toBuffer(frame.getUvs()),
            GL4.GL_STREAM_DRAW);
        gl.glEnableVertexAttribArray(2);
        gl.glVertexAttribPointer(2, 2, GL4.GL_FLOAT, false, 0, 0L);

        gl.glBindBuffer(GL4.GL_ARRAY_BUFFER, 0);
        gl.glBindVertexArray(0);
    }

    private static FloatBuffer toBuffer(float[] src)
    {
        return Buffers.newDirectFloatBuffer(src);
    }

    private static void render(GL4 gl)
    {
        gl.glBindVertexArray(vaoId);
        gl.glDrawArrays(GL4.GL_TRIANGLES, 0, vertexCount);
        gl.glBindVertexArray(0);
    }
}
