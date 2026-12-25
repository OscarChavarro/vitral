import {
    Camera,
    ColorRgb,
    Light,
    Matrix4x4d,
    MonotoneDecompositionTriangulator,
    PolyhedralBoundedSolidShading,
    Polygon2D,
    RendererConfiguration,
    SimpleMaterial,
    Vector3Dd,
    type InfinitePlane,
    type PolyhedralBoundedSolid,
    type _PolyhedralBoundedSolidFace,
    type _PolyhedralBoundedSolidHalfEdge,
    type _PolyhedralBoundedSolidLoop,
} from "@vitral/base";
import { WebGLShaderUniforms } from "../../WebGLShaderUniforms.js";
import { WebGLIlluminationUniforms } from "../../WebGLIlluminationUniforms.js";
import { WebGLLightRenderer } from "../../WebGLLightRenderer.js";
import { WebGLRendererConfigurationShaderSelector } from "../../WebGLRendererConfigurationShaderSelector.js";
import { WebGLSelectionCornersRenderer } from "../../WebGLSelectionCornersRenderer.js";
import { WebGLShaderProgramUtil } from "../../WebGLShaderProgramUtil.js";
import { WebGLSimpleMaterialRenderer } from "../../WebGLSimpleMaterialRenderer.js";
import { WebGLPolyhedralBoundedSolidDebugRenderer } from "./WebGLPolyhedralBoundedSolidDebugRenderer.js";
import { _WebGLContextCache } from "../../_WebGLContextCache.js";

interface PolyhedralBoundedSolidRendererResources {
    meshVaoId: WebGLVertexArrayObject;
    meshPositionVboId: WebGLBuffer;
    meshNormalVboId: WebGLBuffer;
    meshUvVboId: WebGLBuffer;
    colorVaoId: WebGLVertexArrayObject;
    colorPositionVboId: WebGLBuffer;
    colorDataVboId: WebGLBuffer;
    colorProgramId: WebGLProgram;
}

/**
Port of
`vsdk.toolkit.render.jogl.volume.polyhedralBoundedSolid.Jogl4PolyhedralBoundedSolidRenderer`.

The surface pass is the Java one: a mesh built every call from the faces of the
solid, skipping the degenerate ones, with vertex normals smoothed across the
faces that meet at a quantized vertex position within the configured angle when
the shading type asks for it; drawn with polygon offset and back-face culling
unless the material is double sided; either through the shader the
configuration selects, with the material and the active lights as uniforms, or,
under flat shading, as per-triangle colours lit on the host by the same
ambient-plus-Phong sum. The debug overlays that follow are
`WebGLPolyhedralBoundedSolidDebugRenderer`'s.

The runtime boundaries are this package's recurring ones — the buffers and the
colour program Java keeps in static fields are kept per context in a `WeakMap`;
a shader source arrives over `fetch`, so every method that can reach a program
is asynchronous; `glGetUniformLocation`'s negative sentinel is `null`; WebGL has
no `glPointSize`, so a point size travels as the `pointSizeLocal` uniform
`WebGLShaderPreprocessor` installs; and the active material and lights are read
for the context being drawn into — plus one that is specific to this renderer:

  - Java triangulates each face with the GLU tessellator, `GLU.gluNewTess()`,
    which a browser cannot reach, as `WebGLPolygon2DRenderer` records. What this
    renderer asks of it is different from what that one asks, though: here the
    triangles carry smoothed vertex normals looked up by the exact position of
    each emitted vertex, so they have to be made of the face's own vertices, as
    GLU's are — GLU hands its `GLU_TESS_VERTEX` callback the very coordinate
    arrays it was given, and a face of a valid solid has no crossing contours
    that would make it synthesize others. `tessellateFace` therefore projects
    the loops onto an orthonormal basis of the face plane, the one
    `_StlFaceTriangulator` builds, triangulates them with the ported
    `MonotoneDecompositionTriangulator`, which fills the
    contours of odd nesting depth — the region `GLU_TESS_WINDING_ODD`, the
    tessellator default Java leaves in place, fills — and lifts every triangle
    back to the original 3D vertices. GLU emits triangles wound like the
    contours it was given, which for a B-rep face is counter-clockwise about
    its outward normal; each triangle is wound that way here, against the
    face's containing plane. And where GLU reports `GLU_TESS_ERROR` and the
    collector drops the face, a triangulation that throws drops the face here.
    The triangles themselves are not GLU's; the covered region, the vertices
    and the winding are.
*/
export class WebGLPolyhedralBoundedSolidRenderer {
    private static readonly SURFACE_POLYGON_OFFSET_FACTOR = 2.0;
    private static readonly SURFACE_POLYGON_OFFSET_UNITS = 2.0;

    private static readonly resources = new _WebGLContextCache<PolyhedralBoundedSolidRendererResources>();

    private constructor() {}

    /**
    Compiles, ahead of the first frame, the colour program and the surface
    program of every shading type the renderer configuration can select, which
    Java compiles lazily on first use; see the drawing-buffer rule recorded for
    the WebGL example programs.
    */
    public static async prepare(gl: WebGL2RenderingContext): Promise<void> {
        await WebGLPolyhedralBoundedSolidRenderer.ensureInitialized(gl);
        const shadingTypes: readonly number[] = [
            RendererConfiguration.SHADING_TYPE_NOLIGHT,
            RendererConfiguration.SHADING_TYPE_GOURAUD,
            RendererConfiguration.SHADING_TYPE_PHONG,
            RendererConfiguration.SHADING_TYPE_COOK_TERRANCE,
        ];
        for (const shadingType of shadingTypes) {
            const quality = new RendererConfiguration();
            quality.setShadingType(shadingType);
            await WebGLRendererConfigurationShaderSelector.selectSurfaceShaderProgram(gl, quality, false, false);
        }
    }

    /**
    Java overloads `draw(GL4, PolyhedralBoundedSolid, Camera,
    RendererConfiguration, Matrix4x4d)` and `draw(GL4, PolyhedralBoundedSolid,
    Camera, List<Light>, SimpleMaterial, RendererConfiguration, Matrix4x4d)`,
    taken by the number of arguments.

    The second one draws a brep with the given material and lights. This
    renderer takes them from the active ones, so they are activated only while
    the solid is drawn. Textures and normal maps are not supported. The
    bounding volume is drawn with the debug overlays, the selection corners
    here.

    @param gl WebGL context
    @param solid solid to draw
    @param camera camera that views the solid
    @param lights light or lights of the scene, or null for none
    @param material material of the solid
    @param quality bits of rendering configuration
    @param modelMatrix transformation from solid space to world space
    */
    public static async draw(
        gl: WebGL2RenderingContext | null,
        solid: PolyhedralBoundedSolid | null,
        camera: Camera,
        quality: RendererConfiguration | null,
        modelMatrix: Matrix4x4d | null,
    ): Promise<void>;
    public static async draw(
        gl: WebGL2RenderingContext | null,
        solid: PolyhedralBoundedSolid | null,
        camera: Camera,
        lights: Light | Iterable<Light | null> | null,
        material: SimpleMaterial | null,
        quality: RendererConfiguration | null,
        modelMatrix: Matrix4x4d | null,
    ): Promise<void>;
    public static async draw(
        gl: WebGL2RenderingContext | null,
        solid: PolyhedralBoundedSolid | null,
        camera: Camera,
        ...rest:
            | [RendererConfiguration | null, Matrix4x4d | null]
            | [
                  Light | Iterable<Light | null> | null,
                  SimpleMaterial | null,
                  RendererConfiguration | null,
                  Matrix4x4d | null,
              ]
    ): Promise<void> {
        if (rest.length === 4) {
            const [lights, material, quality, modelMatrix] = rest;
            if (gl === null || solid === null || quality === null) {
                return;
            }
            WebGLSimpleMaterialRenderer.activate(gl, material);
            WebGLLightRenderer.deactivateAll(gl);
            // Java's single light overload of the callers arrives here as a
            // light instead of a list of one light
            if (lights instanceof Light) {
                WebGLLightRenderer.activate(gl, lights);
            } else if (lights !== null) {
                for (const light of lights) {
                    WebGLLightRenderer.activate(gl, light);
                }
            }

            await WebGLPolyhedralBoundedSolidRenderer.draw(gl, solid, camera, quality, modelMatrix);

            WebGLLightRenderer.deactivateAll(gl);
            WebGLSimpleMaterialRenderer.activate(gl, null);

            if (quality.isSelectionCornersSet()) {
                await WebGLSelectionCornersRenderer.drawMinMax(gl, solid.getMinMax(), camera, modelMatrix);
            }
            return;
        }
        const [quality, modelMatrix] = rest;
        if (gl === null) {
            return;
        }
        const local: Matrix4x4d = modelMatrix !== null ? modelMatrix : Matrix4x4d.identityMatrix();
        const mvp: Matrix4x4d = camera.calculateProjectionMatrix().multiply(local);
        await WebGLPolyhedralBoundedSolidRenderer.drawWithModelViewProjection(gl, solid, camera, quality, local, mvp);
    }

    public static async drawDebugFaceBoundary(
        gl: WebGL2RenderingContext | null,
        solid: PolyhedralBoundedSolid | null,
        faceIndex: number,
        modelViewProjection: Matrix4x4d | null,
    ): Promise<void> {
        await WebGLPolyhedralBoundedSolidDebugRenderer.drawDebugFaceBoundary(gl, solid, faceIndex, modelViewProjection);
    }

    public static async drawDebugFace(
        gl: WebGL2RenderingContext | null,
        solid: PolyhedralBoundedSolid | null,
        faceIndex: number,
        modelMatrix: Matrix4x4d | null,
        modelViewProjection: Matrix4x4d | null,
        camera: Camera | null,
    ): Promise<void> {
        await WebGLPolyhedralBoundedSolidDebugRenderer.drawDebugFace(
            gl,
            solid,
            faceIndex,
            modelMatrix,
            modelViewProjection,
            camera,
        );
    }

    public static async drawDebugEdges(
        gl: WebGL2RenderingContext | null,
        solid: PolyhedralBoundedSolid | null,
        camera: Camera | null,
        edgeIndex: number,
        modelViewProjection: Matrix4x4d | null,
    ): Promise<void> {
        await WebGLPolyhedralBoundedSolidDebugRenderer.drawDebugEdges(
            gl,
            solid,
            camera,
            edgeIndex,
            modelViewProjection,
        );
    }

    /**
    Java's private six-argument `draw` overload, which the public five-argument
    one calls after computing the model-view-projection matrix. TypeScript has
    no overloading on arity with distinct bodies, so it carries its own name.
    */
    private static async drawWithModelViewProjection(
        gl: WebGL2RenderingContext,
        solid: PolyhedralBoundedSolid | null,
        camera: Camera | null,
        quality: RendererConfiguration | null,
        modelMatrix: Matrix4x4d | null,
        modelViewProjection: Matrix4x4d | null,
    ): Promise<void> {
        if (
            solid === null ||
            quality === null ||
            camera === null ||
            modelMatrix === null ||
            modelViewProjection === null
        ) {
            return;
        }

        await WebGLPolyhedralBoundedSolidRenderer.ensureInitialized(gl);

        const modelViewITLocal: Matrix4x4d = modelMatrix.invert().transpose();
        const smoothNormals: boolean =
            quality.getShadingType() !== RendererConfiguration.SHADING_TYPE_FLAT &&
            quality.getShadingType() !== RendererConfiguration.SHADING_TYPE_NOLIGHT;
        const mesh: WebGLPolyhedralBoundedSolidRenderer.MeshData = WebGLPolyhedralBoundedSolidRenderer.buildMesh(
            solid,
            smoothNormals,
            quality,
        );
        const material: SimpleMaterial = WebGLSimpleMaterialRenderer.getActiveMaterial(gl);
        const activeLights: Light[] = WebGLLightRenderer.getActiveLights(gl);
        const cameraPosition: Vector3Dd = camera.getPosition();

        if (quality.isSurfacesSet() && mesh.getVertexCount() > 0) {
            gl.enable(gl.DEPTH_TEST);
            gl.depthMask(true);
            gl.depthFunc(gl.LESS);
            gl.enable(gl.POLYGON_OFFSET_FILL);
            gl.polygonOffset(
                WebGLPolyhedralBoundedSolidRenderer.SURFACE_POLYGON_OFFSET_FACTOR,
                WebGLPolyhedralBoundedSolidRenderer.SURFACE_POLYGON_OFFSET_UNITS,
            );
            if (material.isDoubleSided()) {
                gl.disable(gl.CULL_FACE);
            } else {
                gl.enable(gl.CULL_FACE);
                gl.cullFace(gl.BACK);
            }

            if (quality.getShadingType() === RendererConfiguration.SHADING_TYPE_FLAT) {
                const flatSurfaces: PolyhedralBoundedSolidShading.FlatShadedTriangles =
                    PolyhedralBoundedSolidShading.buildFlatShadedTriangles(
                        mesh.getPositions(),
                        mesh.getNormals(),
                        modelMatrix,
                        modelViewITLocal,
                        material,
                        activeLights,
                        cameraPosition,
                    );
                if (flatSurfaces.getPositions().length > 0) {
                    await WebGLPolyhedralBoundedSolidRenderer.drawColoredPrimitives(
                        gl,
                        modelViewProjection,
                        flatSurfaces.getPositions(),
                        flatSurfaces.getColors(),
                        gl.TRIANGLES,
                        1.0,
                        0.0,
                    );
                }
            } else {
                const programId: WebGLProgram =
                    await WebGLRendererConfigurationShaderSelector.selectSurfaceShaderProgram(
                        gl,
                        quality,
                        false,
                        false,
                    );
                WebGLPolyhedralBoundedSolidRenderer.configureSurfaceProgram(
                    gl,
                    programId,
                    modelViewProjection,
                    modelMatrix,
                    modelViewITLocal,
                    material,
                    activeLights,
                    quality,
                    cameraPosition,
                );
                await WebGLPolyhedralBoundedSolidRenderer.renderMesh(gl, mesh, gl.TRIANGLES);
                WebGLRendererConfigurationShaderSelector.deactivateShader(gl);
            }

            gl.disable(gl.POLYGON_OFFSET_FILL);
        }

        await WebGLPolyhedralBoundedSolidDebugRenderer.drawDebugOverlays(
            gl,
            solid,
            camera,
            quality,
            modelViewProjection,
        );
    }

    public static async ensureInitialized(
        gl: WebGL2RenderingContext,
    ): Promise<PolyhedralBoundedSolidRendererResources> {
        const existing = WebGLPolyhedralBoundedSolidRenderer.resources.get(gl);
        if (existing !== undefined) {
            return existing;
        }

        const colorProgramId: WebGLProgram = await WebGLShaderProgramUtil.createProgramFromFiles(
            gl,
            "lineVertexShader.glsl",
            "linePixelShader.glsl",
        );

        // A concurrent caller may have finished initialization while this one
        // was awaiting its shader sources; keep the first set installed.
        const installed = WebGLPolyhedralBoundedSolidRenderer.resources.get(gl);
        if (installed !== undefined) {
            gl.deleteProgram(colorProgramId);
            return installed;
        }

        const meshVaoId = gl.createVertexArray();
        const meshPositionVboId = gl.createBuffer();
        const meshNormalVboId = gl.createBuffer();
        const meshUvVboId = gl.createBuffer();

        const colorVaoId = gl.createVertexArray();
        const colorPositionVboId = gl.createBuffer();
        const colorDataVboId = gl.createBuffer();

        if (
            meshVaoId === null ||
            meshPositionVboId === null ||
            meshNormalVboId === null ||
            meshUvVboId === null ||
            colorVaoId === null ||
            colorPositionVboId === null ||
            colorDataVboId === null
        ) {
            throw new Error("Failed to create polyhedral bounded solid renderer buffers");
        }

        const resources: PolyhedralBoundedSolidRendererResources = {
            meshVaoId,
            meshPositionVboId,
            meshNormalVboId,
            meshUvVboId,
            colorVaoId,
            colorPositionVboId,
            colorDataVboId,
            colorProgramId,
        };
        WebGLPolyhedralBoundedSolidRenderer.resources.set(gl, resources);
        return resources;
    }

    public static release(gl: WebGL2RenderingContext): void {
        const resources = WebGLPolyhedralBoundedSolidRenderer.resources.get(gl);
        if (resources === undefined) {
            return;
        }

        gl.deleteBuffer(resources.meshPositionVboId);
        gl.deleteBuffer(resources.meshNormalVboId);
        gl.deleteBuffer(resources.meshUvVboId);
        gl.deleteBuffer(resources.colorPositionVboId);
        gl.deleteBuffer(resources.colorDataVboId);
        gl.deleteVertexArray(resources.meshVaoId);
        gl.deleteVertexArray(resources.colorVaoId);
        gl.deleteProgram(resources.colorProgramId);

        WebGLPolyhedralBoundedSolidRenderer.resources.delete(gl);
    }

    /** Package-private in Java; shared with the debug renderer. */
    public static configureSurfaceProgram(
        gl: WebGL2RenderingContext,
        programId: WebGLProgram,
        modelViewProjection: Matrix4x4d,
        modelViewLocal: Matrix4x4d,
        modelViewITLocal: Matrix4x4d,
        material: SimpleMaterial,
        lights: Light[] | null,
        quality: RendererConfiguration,
        cameraPosition: Vector3Dd,
    ): void {
        const kd: ColorRgb = material.getDiffuse();
        WebGLRendererConfigurationShaderSelector.activateShader(
            gl,
            programId,
            modelViewProjection,
            quality,
            kd.r(),
            kd.g(),
            kd.b(),
        );

        WebGLShaderUniforms.setMatrix(gl, programId, "modelViewLocal", modelViewLocal);
        WebGLShaderUniforms.setMatrix(gl, programId, "modelViewITLocal", modelViewITLocal);
        WebGLShaderUniforms.setVector3(gl, programId, "cameraPositionGlobal", cameraPosition);
        WebGLShaderUniforms.setVector3(gl, programId, "ambientColor", material.getAmbient());
        WebGLShaderUniforms.setVector3(gl, programId, "diffuseColor", material.getDiffuse());
        WebGLShaderUniforms.setVector3(gl, programId, "specularColor", material.getSpecular());
        WebGLShaderUniforms.setFloat(gl, programId, "phongExponent", Math.fround(material.getPhongExponent()));
        WebGLShaderUniforms.setInt(gl, programId, "withTexture", 0);
        WebGLShaderUniforms.setInt(gl, programId, "withBumpMap", 0);

        WebGLIlluminationUniforms.setSceneLights(gl, programId, lights);
    }

    /** Package-private in Java; shared with the debug renderer. */
    public static async renderMesh(
        gl: WebGL2RenderingContext,
        mesh: WebGLPolyhedralBoundedSolidRenderer.MeshData,
        mode: number,
    ): Promise<void> {
        const resources = await WebGLPolyhedralBoundedSolidRenderer.ensureInitialized(gl);
        gl.bindVertexArray(resources.meshVaoId);

        gl.bindBuffer(gl.ARRAY_BUFFER, resources.meshPositionVboId);
        WebGLPolyhedralBoundedSolidRenderer.upload(gl, mesh.getPositions());
        gl.enableVertexAttribArray(0);
        gl.vertexAttribPointer(0, 4, gl.FLOAT, false, 0, 0);

        gl.bindBuffer(gl.ARRAY_BUFFER, resources.meshNormalVboId);
        WebGLPolyhedralBoundedSolidRenderer.upload(gl, mesh.getNormals());
        gl.enableVertexAttribArray(1);
        gl.vertexAttribPointer(1, 3, gl.FLOAT, false, 0, 0);

        gl.bindBuffer(gl.ARRAY_BUFFER, resources.meshUvVboId);
        WebGLPolyhedralBoundedSolidRenderer.upload(gl, mesh.getUvs());
        gl.enableVertexAttribArray(2);
        gl.vertexAttribPointer(2, 2, gl.FLOAT, false, 0, 0);

        gl.drawArrays(mode, 0, mesh.getVertexCount());

        gl.disableVertexAttribArray(0);
        gl.disableVertexAttribArray(1);
        gl.disableVertexAttribArray(2);
        gl.bindBuffer(gl.ARRAY_BUFFER, null);
        gl.bindVertexArray(null);
    }

    /** Package-private in Java; shared with the debug renderer. */
    public static async drawColoredPrimitives(
        gl: WebGL2RenderingContext,
        mvp: Matrix4x4d,
        positions: Float32Array,
        colors: Float32Array,
        mode: number,
        size: number,
        depthBiasNdc: number,
    ): Promise<void> {
        if (positions.length === 0 || colors.length === 0) {
            return;
        }

        const resources = await WebGLPolyhedralBoundedSolidRenderer.ensureInitialized(gl);
        const colorProgramId: WebGLProgram = resources.colorProgramId;

        gl.useProgram(colorProgramId);
        const mvpLoc = gl.getUniformLocation(colorProgramId, "modelViewProjectionLocal");
        if (mvpLoc !== null) {
            gl.uniformMatrix4fv(mvpLoc, false, mvp.exportToFloatArrayColumnOrder());
        }
        const depthBiasLoc = gl.getUniformLocation(colorProgramId, "depthBiasNdc");
        if (depthBiasLoc !== null) {
            gl.uniform1f(depthBiasLoc, depthBiasNdc);
        }

        gl.bindVertexArray(resources.colorVaoId);

        gl.bindBuffer(gl.ARRAY_BUFFER, resources.colorPositionVboId);
        WebGLPolyhedralBoundedSolidRenderer.upload(gl, positions);
        gl.enableVertexAttribArray(0);
        gl.vertexAttribPointer(0, 3, gl.FLOAT, false, 0, 0);

        gl.bindBuffer(gl.ARRAY_BUFFER, resources.colorDataVboId);
        WebGLPolyhedralBoundedSolidRenderer.upload(gl, colors);
        gl.enableVertexAttribArray(1);
        gl.vertexAttribPointer(1, 3, gl.FLOAT, false, 0, 0);

        if (mode === gl.POINTS) {
            WebGLShaderUniforms.setFloat(gl, colorProgramId, "pointSizeLocal", size);
        } else if (mode === gl.LINES) {
            gl.lineWidth(size);
        }
        gl.drawArrays(mode, 0, positions.length / 3);

        gl.disableVertexAttribArray(0);
        gl.disableVertexAttribArray(1);
        gl.bindBuffer(gl.ARRAY_BUFFER, null);
        gl.bindVertexArray(null);
        gl.useProgram(null);
    }

    private static upload(gl: WebGL2RenderingContext, data: Float32Array): void {
        gl.bufferData(gl.ARRAY_BUFFER, data, gl.STREAM_DRAW);
    }

    private static buildMesh(
        solid: PolyhedralBoundedSolid,
        smoothNormals: boolean,
        quality: RendererConfiguration,
    ): WebGLPolyhedralBoundedSolidRenderer.MeshData {
        const positions: number[] = [];
        const normals: number[] = [];
        const uvs: number[] = [];
        const vertexNormals: Map<string, Vector3Dd[]> | null = smoothNormals
            ? PolyhedralBoundedSolidShading.buildSmoothedVertexNormals(solid)
            : null;

        for (let i = 0; i < solid.getPolygonsList().size(); i++) {
            const face: _PolyhedralBoundedSolidFace | null = solid.getPolygonsList().get(i);
            WebGLPolyhedralBoundedSolidRenderer.appendFaceMesh(
                face,
                positions,
                normals,
                uvs,
                vertexNormals,
                quality.getVertexNormalSmoothingThresholdDegrees(),
            );
        }
        return new WebGLPolyhedralBoundedSolidRenderer.MeshData(
            new Float32Array(positions),
            new Float32Array(normals),
            new Float32Array(uvs),
        );
    }

    /** Package-private in Java; shared with the debug renderer. */
    public static buildFaceMesh(
        solid: PolyhedralBoundedSolid,
        faceIndex: number,
    ): WebGLPolyhedralBoundedSolidRenderer.MeshData {
        const positions: number[] = [];
        const normals: number[] = [];
        const uvs: number[] = [];

        if (faceIndex >= 0 && faceIndex < solid.getPolygonsList().size()) {
            WebGLPolyhedralBoundedSolidRenderer.appendFaceMesh(
                solid.getPolygonsList().get(faceIndex),
                positions,
                normals,
                uvs,
                null,
                0.0,
            );
        }
        return new WebGLPolyhedralBoundedSolidRenderer.MeshData(
            new Float32Array(positions),
            new Float32Array(normals),
            new Float32Array(uvs),
        );
    }

    private static appendFaceMesh(
        face: _PolyhedralBoundedSolidFace | null,
        positions: number[],
        normals: number[],
        uvs: number[],
        vertexNormals: Map<string, Vector3Dd[]> | null,
        smoothingThresholdDegrees: number,
    ): void {
        if (face === null || !PolyhedralBoundedSolidShading.isShadedFace(face)) {
            return;
        }
        const normal: Vector3Dd = PolyhedralBoundedSolidShading.calculateFaceNormal(face);
        const faceTriangles: number[] = WebGLPolyhedralBoundedSolidRenderer.tessellateFace(face);
        for (let i = 0; i + 3 < faceTriangles.length; i += 4) {
            const px: number = faceTriangles[i]!;
            const py: number = faceTriangles[i + 1]!;
            const pz: number = faceTriangles[i + 2]!;
            const vertexNormal: Vector3Dd = PolyhedralBoundedSolidShading.resolveVertexNormal(
                vertexNormals,
                px,
                py,
                pz,
                normal,
                smoothingThresholdDegrees,
            );
            positions.push(faceTriangles[i]!);
            positions.push(faceTriangles[i + 1]!);
            positions.push(faceTriangles[i + 2]!);
            positions.push(1.0);
            normals.push(Math.fround(vertexNormal.x()));
            normals.push(Math.fround(vertexNormal.y()));
            normals.push(Math.fround(vertexNormal.z()));
            uvs.push(0.0);
            uvs.push(0.0);
        }
    }

    /**
    Java's `tessellateFace` with its `FaceTessellationCollector`: four floats a
    vertex, `(x, y, z, 1)`, three vertices a triangle. See the class comment
    for why the triangulation runs through `MonotoneDecompositionTriangulator`
    rather than GLU, and for what is kept of GLU's output. The loops are fed
    starting at the half-edge after `boundaryStartHalfEdge`, as Java feeds GLU.
    */
    private static tessellateFace(face: _PolyhedralBoundedSolidFace | null): number[] {
        const out: number[] = [];
        if (face === null) {
            return out;
        }

        const plane: InfinitePlane | null = face.getContainingPlane();
        if (plane === null) {
            return out;
        }
        const normal: Vector3Dd = plane.getNormal().normalized();
        const referenceAxis: Vector3Dd = WebGLPolyhedralBoundedSolidRenderer.chooseReferenceAxis(normal);
        const u: Vector3Dd = referenceAxis.crossProduct(normal).normalized();
        const v: Vector3Dd = normal.crossProduct(u).normalized();

        const polygon = new Polygon2D();
        polygon.getLoops().length = 0;
        const originalVertices: Vector3Dd[] = [];
        let origin: Vector3Dd | null = null;

        for (let i = 0; i < face.getBoundariesList().size(); i++) {
            const loop: _PolyhedralBoundedSolidLoop | null = face.getBoundariesList().get(i);
            if (loop === null || loop.getBoundaryStartHalfEdge() === null) {
                continue;
            }
            polygon.nextLoop();
            let he: _PolyhedralBoundedSolidHalfEdge | null = loop.getBoundaryStartHalfEdge()!;
            const start: _PolyhedralBoundedSolidHalfEdge = he;
            do {
                he = he!.next();
                if (he === null) {
                    break;
                }
                const p: Vector3Dd = he.getStartingVertex().getPosition();
                if (origin === null) {
                    origin = p;
                }
                const delta: Vector3Dd = p.subtract(origin);
                polygon.addVertex(delta.dotProduct(u), delta.dotProduct(v));
                originalVertices.push(p);
            } while (he !== start);
        }
        if (originalVertices.length < 3) {
            return out;
        }

        const triangles: MonotoneDecompositionTriangulator.Triangle[] = [];
        try {
            new MonotoneDecompositionTriangulator().triangulate(polygon, triangles);
        } catch {
            // GLU_TESS_ERROR: the collector discards what it was gathering.
            return out;
        }

        for (const triangle of triangles) {
            const a: Vector3Dd | undefined = originalVertices[triangle.getPoint0()];
            let b: Vector3Dd | undefined = originalVertices[triangle.getPoint1()];
            let c: Vector3Dd | undefined = originalVertices[triangle.getPoint2()];
            if (a === undefined || b === undefined || c === undefined) {
                continue;
            }
            if (b.subtract(a).crossProduct(c.subtract(a)).dotProduct(normal) < 0.0) {
                const temp: Vector3Dd = b;
                b = c;
                c = temp;
            }
            WebGLPolyhedralBoundedSolidRenderer.emitVertex(out, a);
            WebGLPolyhedralBoundedSolidRenderer.emitVertex(out, b);
            WebGLPolyhedralBoundedSolidRenderer.emitVertex(out, c);
        }
        return out;
    }

    private static emitVertex(out: number[], p: Vector3Dd): void {
        out.push(Math.fround(p.x()));
        out.push(Math.fround(p.y()));
        out.push(Math.fround(p.z()));
        out.push(1.0);
    }

    /** The reference-axis choice of `_StlFaceTriangulator.chooseReferenceAxis`. */
    private static chooseReferenceAxis(normal: Vector3Dd): Vector3Dd {
        const ax: number = Math.abs(normal.x());
        const ay: number = Math.abs(normal.y());
        const az: number = Math.abs(normal.z());
        if (ax <= ay && ax <= az) {
            return new Vector3Dd(1.0, 0.0, 0.0);
        }
        if (ay <= az) {
            return new Vector3Dd(0.0, 1.0, 0.0);
        }
        return new Vector3Dd(0.0, 0.0, 1.0);
    }
}

export namespace WebGLPolyhedralBoundedSolidRenderer {
    /** Java's package-private `MeshData`: four position, three normal and two texture floats a vertex. */
    export class MeshData {
        private readonly vertexCount: number;

        public constructor(
            private readonly positions: Float32Array,
            private readonly normals: Float32Array,
            private readonly uvs: Float32Array,
        ) {
            this.vertexCount = positions.length / 4;
        }

        public getVertexCount(): number {
            return this.vertexCount;
        }

        public getPositions(): Float32Array {
            return this.positions;
        }

        public getNormals(): Float32Array {
            return this.normals;
        }

        public getUvs(): Float32Array {
            return this.uvs;
        }
    }
}
