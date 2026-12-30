package vsdk.toolkit.render.jogl.volume.polyhedralBoundedSolid;

import static vsdk.toolkit.render.jogl.Jogl4ShaderUniforms.*;
import java.nio.FloatBuffer;
import java.util.ArrayList;
import java.util.HashMap;
import java.util.List;

import com.jogamp.common.nio.Buffers;
import com.jogamp.opengl.GL4;
import com.jogamp.opengl.glu.GLU;
import com.jogamp.opengl.glu.GLUtessellator;
import com.jogamp.opengl.glu.GLUtessellatorCallbackAdapter;

import vsdk.toolkit.common.VSDK;
import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.mathCore.linealAlgebra.Matrix4x4d;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.camera.Camera;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolid;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidEdge;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidFace;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidHalfEdge;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidLoop;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidVertex;
import vsdk.toolkit.environment.light.Light;
import vsdk.toolkit.environment.material.RendererConfiguration;
import vsdk.toolkit.environment.material.SimpleMaterial;
import vsdk.toolkit.render.PolyhedralBoundedSolidShading;
import vsdk.toolkit.render.jogl.Jogl4LightRenderer;
import vsdk.toolkit.render.jogl.Jogl4MatrixRenderer;
import vsdk.toolkit.render.jogl.Jogl4Renderer;
import vsdk.toolkit.render.jogl.Jogl4RendererConfigurationShaderSelector;
import vsdk.toolkit.render.jogl.Jogl4SelectionCornersRenderer;
import vsdk.toolkit.render.jogl.Jogl4ShaderProgramUtil;
import vsdk.toolkit.render.jogl.Jogl4SimpleMaterialRenderer;
import vsdk.toolkit.render.jogl.Jogl4IlluminationUniforms;

public class Jogl4PolyhedralBoundedSolidRenderer extends Jogl4Renderer
{
    private static final float SURFACE_POLYGON_OFFSET_FACTOR = 2.0f;
    private static final float SURFACE_POLYGON_OFFSET_UNITS = 2.0f;

    private static boolean initialized;
    private static int meshVaoId;
    private static int meshPositionVboId;
    private static int meshNormalVboId;
    private static int meshUvVboId;
    private static int colorVaoId;
    private static int colorPositionVboId;
    private static int colorDataVboId;
    private static int colorProgramId;

    public static void draw(
        GL4 gl,
        PolyhedralBoundedSolid solid,
        Camera camera,
        RendererConfiguration quality,
        Matrix4x4d modelMatrix)
    {
        if ( gl == null ) {
            return;
        }
        Matrix4x4d local = modelMatrix != null
            ? modelMatrix
            : Matrix4x4d.identityMatrix();
        Matrix4x4d mvp = camera.calculateProjectionMatrix().multiply(local);
        draw(gl, solid, camera, quality, local, mvp);
    }

    /**
    Draws a brep with the given material and lights. This renderer takes
    them from the active ones, so they are activated only while the solid is
    drawn. Textures and normal maps are not supported. The bounding volume
    is drawn with the debug overlays, the selection corners here.

    @param gl OpenGL context
    @param solid solid to draw
    @param camera camera that views the solid
    @param lights lights of the scene, or null for none
    @param material material of the solid
    @param quality bits of rendering configuration
    @param modelMatrix transformation from solid space to world space
    */
    public static void draw(
        GL4 gl,
        PolyhedralBoundedSolid solid,
        Camera camera,
        List<Light> lights,
        SimpleMaterial material,
        RendererConfiguration quality,
        Matrix4x4d modelMatrix)
    {
        if ( gl == null || solid == null || quality == null ) {
            return;
        }
        Jogl4SimpleMaterialRenderer.activate(gl, material);
        Jogl4LightRenderer.deactivateAll(gl);
        if ( lights != null ) {
            for ( Light light : lights ) {
                Jogl4LightRenderer.activate(gl, light);
            }
        }

        draw(gl, solid, camera, quality, modelMatrix);

        Jogl4LightRenderer.deactivateAll(gl);
        Jogl4SimpleMaterialRenderer.activate(gl, null);

        if ( quality.isSelectionCornersSet() ) {
            Jogl4SelectionCornersRenderer.draw(gl, solid.getMinMax(), camera,
                modelMatrix);
        }
    }

    public static void drawDebugFaceBoundary(
        GL4 gl,
        PolyhedralBoundedSolid solid,
        int faceIndex,
        Matrix4x4d modelViewProjection)
    {
        Jogl4PolyhedralBoundedSolidDebugRenderer.drawDebugFaceBoundary(gl,
            solid, faceIndex, modelViewProjection);
    }

    public static void drawDebugFace(
        GL4 gl,
        PolyhedralBoundedSolid solid,
        int faceIndex,
        Matrix4x4d modelMatrix,
        Matrix4x4d modelViewProjection,
        Camera camera)
    {
        Jogl4PolyhedralBoundedSolidDebugRenderer.drawDebugFace(gl, solid,
            faceIndex, modelMatrix, modelViewProjection, camera);
    }

    public static void drawDebugEdges(
        GL4 gl,
        PolyhedralBoundedSolid solid,
        Camera camera,
        int edgeIndex,
        Matrix4x4d modelViewProjection)
    {
        Jogl4PolyhedralBoundedSolidDebugRenderer.drawDebugEdges(gl, solid,
            camera, edgeIndex, modelViewProjection);
    }

    private static void draw(
        GL4 gl,
        PolyhedralBoundedSolid solid,
        Camera camera,
        RendererConfiguration quality,
        Matrix4x4d modelMatrix,
        Matrix4x4d modelViewProjection)
    {
        if ( solid == null || quality == null || camera == null ||
             modelMatrix == null || modelViewProjection == null ) {
            return;
        }

        ensureInitialized(gl);

        Matrix4x4d modelViewITLocal = modelMatrix.invert().transpose();
        boolean smoothNormals =
            quality.getShadingType() != RendererConfiguration.SHADING_TYPE_FLAT &&
            quality.getShadingType() != RendererConfiguration.SHADING_TYPE_NOLIGHT;
        MeshData mesh = buildMesh(solid, smoothNormals, quality);
        SimpleMaterial material = Jogl4SimpleMaterialRenderer.getActiveMaterial();
        List<Light> activeLights = Jogl4LightRenderer.getActiveLights();
        Vector3Dd cameraPosition = camera.getPosition();

        if ( quality.isSurfacesSet() && mesh.getVertexCount() > 0 ) {
            gl.glEnable(GL4.GL_DEPTH_TEST);
            gl.glDepthMask(true);
            gl.glDepthFunc(GL4.GL_LESS);
            gl.glEnable(GL4.GL_POLYGON_OFFSET_FILL);
            gl.glPolygonOffset(SURFACE_POLYGON_OFFSET_FACTOR,
                SURFACE_POLYGON_OFFSET_UNITS);
            if ( material.isDoubleSided() ) {
                gl.glDisable(GL4.GL_CULL_FACE);
            }
            else {
                gl.glEnable(GL4.GL_CULL_FACE);
                gl.glCullFace(GL4.GL_BACK);
            }

            if ( quality.getShadingType() ==
                 RendererConfiguration.SHADING_TYPE_FLAT ) {
                PolyhedralBoundedSolidShading.FlatShadedTriangles flatSurfaces =
                    PolyhedralBoundedSolidShading.buildFlatShadedTriangles(
                        mesh.getPositions(), mesh.getNormals(), modelMatrix,
                        modelViewITLocal, material, activeLights,
                        cameraPosition);
                if ( flatSurfaces.getPositions().length > 0 ) {
                    drawColoredPrimitives(gl, modelViewProjection,
                        flatSurfaces.getPositions(), flatSurfaces.getColors(),
                        GL4.GL_TRIANGLES, 1.0f, 0.0f);
                }
            }
            else {
                int programId = Jogl4RendererConfigurationShaderSelector
                    .selectSurfaceShaderProgram(gl, quality, false, false);
                configureSurfaceProgram(gl, programId, modelViewProjection,
                    modelMatrix, modelViewITLocal, material, activeLights,
                    quality, cameraPosition);
                renderMesh(gl, mesh, GL4.GL_TRIANGLES);
                Jogl4RendererConfigurationShaderSelector.deactivateShader(gl);
            }

            gl.glDisable(GL4.GL_POLYGON_OFFSET_FILL);
        }

        Jogl4PolyhedralBoundedSolidDebugRenderer.drawDebugOverlays(gl, solid,
            camera, quality, modelViewProjection);
    }

    static void ensureInitialized(GL4 gl)
    {
        if ( initialized ) {
            return;
        }

        colorProgramId = Jogl4ShaderProgramUtil.createProgramFromFiles(gl,
            "lineVertexShader.glsl", "linePixelShader.glsl");

        int[] ids = new int[1];

        gl.glGenVertexArrays(1, ids, 0);
        meshVaoId = ids[0];
        gl.glGenBuffers(1, ids, 0);
        meshPositionVboId = ids[0];
        gl.glGenBuffers(1, ids, 0);
        meshNormalVboId = ids[0];
        gl.glGenBuffers(1, ids, 0);
        meshUvVboId = ids[0];

        gl.glGenVertexArrays(1, ids, 0);
        colorVaoId = ids[0];
        gl.glGenBuffers(1, ids, 0);
        colorPositionVboId = ids[0];
        gl.glGenBuffers(1, ids, 0);
        colorDataVboId = ids[0];

        initialized = true;
    }

    public static void release(GL4 gl)
    {
        if ( !initialized ) {
            return;
        }

        int[] ids = new int[1];

        if ( meshPositionVboId != 0 ) {
            ids[0] = meshPositionVboId;
            gl.glDeleteBuffers(1, ids, 0);
            meshPositionVboId = 0;
        }
        if ( meshNormalVboId != 0 ) {
            ids[0] = meshNormalVboId;
            gl.glDeleteBuffers(1, ids, 0);
            meshNormalVboId = 0;
        }
        if ( meshUvVboId != 0 ) {
            ids[0] = meshUvVboId;
            gl.glDeleteBuffers(1, ids, 0);
            meshUvVboId = 0;
        }
        if ( colorPositionVboId != 0 ) {
            ids[0] = colorPositionVboId;
            gl.glDeleteBuffers(1, ids, 0);
            colorPositionVboId = 0;
        }
        if ( colorDataVboId != 0 ) {
            ids[0] = colorDataVboId;
            gl.glDeleteBuffers(1, ids, 0);
            colorDataVboId = 0;
        }
        if ( meshVaoId != 0 ) {
            ids[0] = meshVaoId;
            gl.glDeleteVertexArrays(1, ids, 0);
            meshVaoId = 0;
        }
        if ( colorVaoId != 0 ) {
            ids[0] = colorVaoId;
            gl.glDeleteVertexArrays(1, ids, 0);
            colorVaoId = 0;
        }
        if ( colorProgramId != 0 ) {
            gl.glDeleteProgram(colorProgramId);
            colorProgramId = 0;
        }

        initialized = false;
    }

    static void configureSurfaceProgram(
        GL4 gl,
        int programId,
        Matrix4x4d modelViewProjection,
        Matrix4x4d modelViewLocal,
        Matrix4x4d modelViewITLocal,
        SimpleMaterial material,
        List<Light> lights,
        RendererConfiguration quality,
        Vector3Dd cameraPosition)
    {
        ColorRgb kd = material.getDiffuse();
        Jogl4RendererConfigurationShaderSelector.activateShader(gl, programId,
            modelViewProjection, quality, (float)kd.r(), (float)kd.g(),
            (float)kd.b());

        setMatrix(gl, programId, "modelViewLocal", modelViewLocal);
        setMatrix(gl, programId, "modelViewITLocal", modelViewITLocal);
        setVector3(gl, programId, "cameraPositionGlobal", cameraPosition);
        setVector3(gl, programId, "ambientColor", material.getAmbient());
        setVector3(gl, programId, "diffuseColor", material.getDiffuse());
        setVector3(gl, programId, "specularColor", material.getSpecular());
        setFloat(gl, programId, "phongExponent",
            (float)material.getPhongExponent());
        setInt(gl, programId, "withTexture", 0);
        setInt(gl, programId, "withBumpMap", 0);

        Jogl4IlluminationUniforms.setSceneLights(gl, programId, lights);
    }

    static void renderMesh(GL4 gl, MeshData mesh, int mode)
    {
        gl.glBindVertexArray(meshVaoId);

        gl.glBindBuffer(GL4.GL_ARRAY_BUFFER, meshPositionVboId);
        upload(gl, mesh.getPositions());
        gl.glEnableVertexAttribArray(0);
        gl.glVertexAttribPointer(0, 4, GL4.GL_FLOAT, false, 0, 0L);

        gl.glBindBuffer(GL4.GL_ARRAY_BUFFER, meshNormalVboId);
        upload(gl, mesh.getNormals());
        gl.glEnableVertexAttribArray(1);
        gl.glVertexAttribPointer(1, 3, GL4.GL_FLOAT, false, 0, 0L);

        gl.glBindBuffer(GL4.GL_ARRAY_BUFFER, meshUvVboId);
        upload(gl, mesh.getUvs());
        gl.glEnableVertexAttribArray(2);
        gl.glVertexAttribPointer(2, 2, GL4.GL_FLOAT, false, 0, 0L);

        gl.glDrawArrays(mode, 0, mesh.getVertexCount());

        gl.glDisableVertexAttribArray(0);
        gl.glDisableVertexAttribArray(1);
        gl.glDisableVertexAttribArray(2);
        gl.glBindBuffer(GL4.GL_ARRAY_BUFFER, 0);
        gl.glBindVertexArray(0);
    }

    static void drawColoredPrimitives(
        GL4 gl,
        Matrix4x4d mvp,
        float[] positions,
        float[] colors,
        int mode,
        float size,
        float depthBiasNdc)
    {
        if ( positions.length == 0 || colors.length == 0 ) {
            return;
        }

        gl.glUseProgram(colorProgramId);
        int mvpLoc = gl.glGetUniformLocation(colorProgramId,
            "modelViewProjectionLocal");
        if ( mvpLoc >= 0 ) {
            gl.glUniformMatrix4fv(mvpLoc, 1, false,
                Jogl4MatrixRenderer.toColumnMajorFloatArray(mvp), 0);
        }
        int depthBiasLoc = gl.glGetUniformLocation(colorProgramId,
            "depthBiasNdc");
        if ( depthBiasLoc >= 0 ) {
            gl.glUniform1f(depthBiasLoc, depthBiasNdc);
        }

        gl.glBindVertexArray(colorVaoId);

        gl.glBindBuffer(GL4.GL_ARRAY_BUFFER, colorPositionVboId);
        upload(gl, positions);
        gl.glEnableVertexAttribArray(0);
        gl.glVertexAttribPointer(0, 3, GL4.GL_FLOAT, false, 0, 0L);

        gl.glBindBuffer(GL4.GL_ARRAY_BUFFER, colorDataVboId);
        upload(gl, colors);
        gl.glEnableVertexAttribArray(1);
        gl.glVertexAttribPointer(1, 3, GL4.GL_FLOAT, false, 0, 0L);

        if ( mode == GL4.GL_POINTS ) {
            gl.glPointSize(size);
        }
        else if ( mode == GL4.GL_LINES ) {
            gl.glLineWidth(size);
        }
        gl.glDrawArrays(mode, 0, positions.length / 3);

        gl.glDisableVertexAttribArray(0);
        gl.glDisableVertexAttribArray(1);
        gl.glBindBuffer(GL4.GL_ARRAY_BUFFER, 0);
        gl.glBindVertexArray(0);
        gl.glUseProgram(0);
    }

    private static void upload(GL4 gl, float[] data)
    {
        FloatBuffer buffer = Buffers.newDirectFloatBuffer(data);
        gl.glBufferData(GL4.GL_ARRAY_BUFFER, (long)data.length * Float.BYTES,
            buffer, GL4.GL_STREAM_DRAW);
    }

    private static MeshData buildMesh(PolyhedralBoundedSolid solid,
                                      boolean smoothNormals,
                                      RendererConfiguration quality)
    {
        ArrayList<Float> positions = new ArrayList<Float>();
        ArrayList<Float> normals = new ArrayList<Float>();
        ArrayList<Float> uvs = new ArrayList<Float>();
        HashMap<String, ArrayList<Vector3Dd>> vertexNormals = smoothNormals
            ? PolyhedralBoundedSolidShading.buildSmoothedVertexNormals(solid)
            : null;

        for ( int i = 0; i < solid.getPolygonsList().size(); i++ ) {
            _PolyhedralBoundedSolidFace face = solid.getPolygonsList().get(i);
            appendFaceMesh(face, positions, normals, uvs, vertexNormals,
                quality.getVertexNormalSmoothingThresholdDegrees());
        }
        return new MeshData(toArray(positions), toArray(normals), toArray(uvs));
    }

    static MeshData buildFaceMesh(PolyhedralBoundedSolid solid,
                                  int faceIndex)
    {
        ArrayList<Float> positions = new ArrayList<Float>();
        ArrayList<Float> normals = new ArrayList<Float>();
        ArrayList<Float> uvs = new ArrayList<Float>();

        if ( faceIndex >= 0 && faceIndex < solid.getPolygonsList().size() ) {
            appendFaceMesh(solid.getPolygonsList().get(faceIndex), positions,
                normals, uvs, null, 0.0);
        }
        return new MeshData(toArray(positions), toArray(normals), toArray(uvs));
    }

    private static void appendFaceMesh(
        _PolyhedralBoundedSolidFace face,
        List<Float> positions,
        List<Float> normals,
        List<Float> uvs,
        HashMap<String, ArrayList<Vector3Dd>> vertexNormals,
        double smoothingThresholdDegrees)
    {
        if ( !PolyhedralBoundedSolidShading.isShadedFace(face) ) {
            return;
        }
        Vector3Dd normal = PolyhedralBoundedSolidShading.calculateFaceNormal(face);
        TessellatedFace faceTriangles = tessellateFace(face);
        for ( int i = 0; i + 3 < faceTriangles.positions.size(); i += 4 ) {
            float px = faceTriangles.positions.get(i);
            float py = faceTriangles.positions.get(i + 1);
            float pz = faceTriangles.positions.get(i + 2);
            Vector3Dd vertexNormal = PolyhedralBoundedSolidShading
                .resolveVertexNormal(vertexNormals, px, py, pz, normal,
                    smoothingThresholdDegrees);
            positions.add(faceTriangles.positions.get(i));
            positions.add(faceTriangles.positions.get(i + 1));
            positions.add(faceTriangles.positions.get(i + 2));
            positions.add(1.0f);
            normals.add((float)vertexNormal.x());
            normals.add((float)vertexNormal.y());
            normals.add((float)vertexNormal.z());
            uvs.add(0.0f);
            uvs.add(0.0f);
        }
    }

    private static TessellatedFace tessellateFace(_PolyhedralBoundedSolidFace face)
    {
        ArrayList<Float> out = new ArrayList<Float>();
        if ( face == null ) {
            return new TessellatedFace(out);
        }

        GLUtessellator tess = GLU.gluNewTess();
        FaceTessellationCollector collector = new FaceTessellationCollector(out);

        GLU.gluTessCallback(tess, GLU.GLU_TESS_BEGIN, collector);
        GLU.gluTessCallback(tess, GLU.GLU_TESS_VERTEX, collector);
        GLU.gluTessCallback(tess, GLU.GLU_TESS_END, collector);
        GLU.gluTessCallback(tess, GLU.GLU_TESS_COMBINE, collector);
        GLU.gluTessCallback(tess, GLU.GLU_TESS_ERROR, collector);

        GLU.gluTessBeginPolygon(tess, null);
        for ( int i = 0; i < face.getBoundariesList().size(); i++ ) {
            _PolyhedralBoundedSolidLoop loop = face.getBoundariesList().get(i);
            if ( loop == null || loop.getBoundaryStartHalfEdge() == null ) {
                continue;
            }
            GLU.gluTessBeginContour(tess);
            _PolyhedralBoundedSolidHalfEdge he = loop.getBoundaryStartHalfEdge();
            _PolyhedralBoundedSolidHalfEdge start = he;
            do {
                he = he.next();
                if ( he == null ) {
                    break;
                }
                Vector3Dd p = he.getStartingVertex().getPosition();
                double[] vertex = new double[] { p.x(), p.y(), p.z() };
                collector.keepReference(vertex);
                GLU.gluTessVertex(tess, vertex, 0, vertex);
            } while ( he != start );
            GLU.gluTessEndContour(tess);
        }
        GLU.gluTessEndPolygon(tess);
        GLU.gluDeleteTess(tess);
        return new TessellatedFace(out);
    }

    private static float[] toArray(List<Float> values)
    {
        float[] out = new float[values.size()];
        for ( int i = 0; i < values.size(); i++ ) {
            out[i] = values.get(i);
        }
        return out;
    }

    static final class MeshData
    {
        private final float[] positions;
        private final float[] normals;
        private final float[] uvs;
        private final int vertexCount;

        private MeshData(float[] positions, float[] normals, float[] uvs)
        {
            this.positions = positions;
            this.normals = normals;
            this.uvs = uvs;
            this.vertexCount = positions.length / 4;
        }

        public float[] getPositions()
        {
            return positions;
        }

        public float[] getNormals()
        {
            return normals;
        }

        public float[] getUvs()
        {
            return uvs;
        }

        public int getVertexCount()
        {
            return vertexCount;
        }
    }

    private static final class TessellatedFace
    {
        private final ArrayList<Float> positions;

        private TessellatedFace(ArrayList<Float> positions)
        {
            this.positions = positions;
        }
    }

    private static final class FaceTessellationCollector
        extends GLUtessellatorCallbackAdapter
    {
        private final ArrayList<double[]> kept = new ArrayList<double[]>();
        private final ArrayList<Float> out;
        private final ArrayList<double[]> pending = new ArrayList<double[]>();
        private int mode = -1;

        private FaceTessellationCollector(ArrayList<Float> out)
        {
            this.out = out;
        }

        private void keepReference(double[] value)
        {
            kept.add(value);
        }

        @Override
        public void begin(int type)
        {
            mode = type;
            pending.clear();
        }

        @Override
        public void vertex(Object vertexData)
        {
            if ( !(vertexData instanceof double[]) ) {
                return;
            }
            pending.add((double[])vertexData);
        }

        @Override
        public void end()
        {
            if ( mode == GL4.GL_TRIANGLES ) {
                for ( int i = 0; i + 2 < pending.size(); i += 3 ) {
                    emitTriangle(pending.get(i), pending.get(i + 1),
                        pending.get(i + 2));
                }
            }
            else if ( mode == GL4.GL_TRIANGLE_FAN ) {
                for ( int i = 1; i + 1 < pending.size(); i++ ) {
                    emitTriangle(pending.get(0), pending.get(i),
                        pending.get(i + 1));
                }
            }
            else if ( mode == GL4.GL_TRIANGLE_STRIP ) {
                for ( int i = 0; i + 2 < pending.size(); i++ ) {
                    if ( (i & 1) == 0 ) {
                        emitTriangle(pending.get(i), pending.get(i + 1),
                            pending.get(i + 2));
                    }
                    else {
                        emitTriangle(pending.get(i + 1), pending.get(i),
                            pending.get(i + 2));
                    }
                }
            }
            pending.clear();
        }

        @Override
        public void combine(double[] coords, Object[] data, float[] weight,
                            Object[] outData)
        {
            double[] combined = new double[] { coords[0], coords[1], coords[2] };
            kept.add(combined);
            outData[0] = combined;
        }

        @Override
        public void error(int errnum)
        {
            pending.clear();
        }

        private void emitTriangle(double[] a, double[] b, double[] c)
        {
            emitVertex(a);
            emitVertex(b);
            emitVertex(c);
        }

        private void emitVertex(double[] v)
        {
            out.add((float)v[0]);
            out.add((float)v[1]);
            out.add((float)v[2]);
            out.add(1.0f);
        }
    }
}
