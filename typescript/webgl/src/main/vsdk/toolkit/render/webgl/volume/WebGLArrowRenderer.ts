import {
    Arrow,
    Camera,
    ColorRgb,
    GeometryTessellator,
    Light,
    Matrix4x4d,
    RendererConfiguration,
    SimpleMaterial,
    TriangleArrayBuilder,
} from "@vitral/base";
import { WebGLShaderUniforms } from "../WebGLShaderUniforms.js";
import { WebGLRendererConfigurationShaderSelector } from "../WebGLRendererConfigurationShaderSelector.js";
import { _WebGLContextCache } from "../_WebGLContextCache.js";

interface ArrowResources {
    vertexArray: WebGLVertexArrayObject;
    positionBuffer: WebGLBuffer;
    normalBuffer: WebGLBuffer;
    uvBuffer: WebGLBuffer;
    vertexCount: number;
    baseRadius: number;
    headRadius: number;
    baseLength: number;
    headLength: number;
}

/**
Port of `vsdk.toolkit.render.jogl.volume.Jogl4ArrowRenderer`.

Renders an `Arrow` with the WebGL pipeline, in two ways: `draw` with its own
mesh of `SLICES` divisions (as needed by the gizmos, see
`GeometryTessellator.tessellateArrow`), and, through
`WebGLGeometryRenderer`, from the mesh built by `GeometryTessellator` (cached
by its parameters), that honors every bit of the `RendererConfiguration` as
the other geometries.

The runtime boundaries are this package's recurring ones: the mesh and its
buffers are held per `WebGL2RenderingContext` in a `WeakMap` instead of in
static fields, since a page can own several contexts; a GLSL source arrives
over `fetch`, so `draw` is asynchronous; and `glGetUniformLocation`'s negative
sentinel becomes `null`. One is specific here: WebGL has no `glPolygonMode`,
so Java's `GL_FILL` call before the draw has no counterpart — WebGL rasterizes
filled polygons and nothing else.

The mesh of `draw` is built again when it is asked for an arrow of other
proportions (Java's `matchesMesh`).
*/
export class WebGLArrowRenderer {
    private static readonly SLICES = 16;
    private static readonly SURFACE_POLYGON_OFFSET_FACTOR = 1.0;
    private static readonly SURFACE_POLYGON_OFFSET_UNITS = 1.0;

    private static readonly resources = new _WebGLContextCache<ArrowResources>();

    private constructor() {}

    /**
    Draws a single arrow instance.

    @param gl          WebGL2 context
    @param arrow       source geometry (defines radii and lengths for mesh generation)
    @param modelMatrix object-to-world matrix (T x R x S)
    @param projection  pre-computed view-projection matrix
    @param camera      active camera
    @param lights      scene lights
    @param material    surface material
    @param quality     renderer configuration flags
    */
    public static async draw(
        gl: WebGL2RenderingContext,
        arrow: Arrow | null,
        modelMatrix: Matrix4x4d | null,
        projection: Matrix4x4d | null,
        camera: Camera | null,
        lights: readonly (Light | null)[] | null,
        material: SimpleMaterial | null,
        quality: RendererConfiguration,
    ): Promise<void> {
        if (arrow === null || modelMatrix === null || projection === null) {
            return;
        }
        if (camera === null || lights === null || lights.length === 0 || material === null) {
            return;
        }

        const resources: ArrowResources = WebGLArrowRenderer.ensureMesh(gl, arrow);

        const mvp: Matrix4x4d = projection.multiply(modelMatrix);
        const modelIt: Matrix4x4d = modelMatrix.invert().transpose();

        const program: WebGLProgram = await WebGLRendererConfigurationShaderSelector.selectSurfaceShaderProgram(
            gl,
            quality,
            false,
            false,
        );

        WebGLArrowRenderer.configureProgram(gl, program, mvp, modelMatrix, modelIt, camera, lights, material, quality);

        gl.enable(gl.DEPTH_TEST);
        gl.depthMask(true);
        gl.depthFunc(gl.LESS);
        gl.enable(gl.CULL_FACE);
        gl.cullFace(gl.BACK);
        gl.enable(gl.POLYGON_OFFSET_FILL);
        gl.polygonOffset(
            WebGLArrowRenderer.SURFACE_POLYGON_OFFSET_FACTOR,
            WebGLArrowRenderer.SURFACE_POLYGON_OFFSET_UNITS,
        );

        gl.bindVertexArray(resources.vertexArray);
        gl.drawArrays(gl.TRIANGLES, 0, resources.vertexCount);
        gl.bindVertexArray(null);

        gl.disable(gl.POLYGON_OFFSET_FILL);
        gl.disable(gl.CULL_FACE);

        WebGLRendererConfigurationShaderSelector.deactivateShader(gl);
    }

    public static dispose(gl: WebGL2RenderingContext): void {
        const resources = WebGLArrowRenderer.resources.get(gl);
        if (resources === undefined) {
            return;
        }

        gl.deleteBuffer(resources.positionBuffer);
        gl.deleteBuffer(resources.normalBuffer);
        gl.deleteBuffer(resources.uvBuffer);
        gl.deleteVertexArray(resources.vertexArray);

        WebGLArrowRenderer.resources.delete(gl);
    }

    public static ensureMesh(gl: WebGL2RenderingContext, arrow: Arrow): ArrowResources {
        const existing = WebGLArrowRenderer.resources.get(gl);
        if (existing !== undefined && WebGLArrowRenderer.matchesMesh(existing, arrow)) {
            return existing;
        }

        if (existing !== undefined) {
            WebGLArrowRenderer.dispose(gl);
        }

        const mesh: TriangleArrayBuilder.TriangleArrays = GeometryTessellator.tessellateArrow(
            arrow,
            WebGLArrowRenderer.SLICES,
            false,
        );

        return WebGLArrowRenderer.uploadMesh(gl, mesh, arrow);
    }

    private static matchesMesh(resources: ArrowResources, arrow: Arrow): boolean {
        return (
            Object.is(resources.baseRadius, arrow.getBaseRadius()) &&
            Object.is(resources.headRadius, arrow.getHeadRadius()) &&
            Object.is(resources.baseLength, arrow.getBaseLength()) &&
            Object.is(resources.headLength, arrow.getHeadLength())
        );
    }

    private static configureProgram(
        gl: WebGL2RenderingContext,
        program: WebGLProgram,
        modelViewProjection: Matrix4x4d,
        modelViewLocal: Matrix4x4d,
        modelViewITLocal: Matrix4x4d,
        camera: Camera,
        lights: readonly (Light | null)[],
        material: SimpleMaterial,
        quality: RendererConfiguration,
    ): void {
        const kd: ColorRgb = material.getDiffuse();
        WebGLRendererConfigurationShaderSelector.activateShader(
            gl,
            program,
            modelViewProjection,
            quality,
            kd.r(),
            kd.g(),
            kd.b(),
        );

        WebGLShaderUniforms.setMatrix(gl, program, "modelViewLocal", modelViewLocal);
        WebGLShaderUniforms.setMatrix(gl, program, "modelViewITLocal", modelViewITLocal);
        WebGLShaderUniforms.setVector3(gl, program, "cameraPositionGlobal", camera.getPosition());

        let lightCount = 0;
        for (const light of lights) {
            if (light === null) {
                continue;
            }
            WebGLShaderUniforms.setVector3(
                gl,
                program,
                "lightPositionsGlobal[" + lightCount + "]",
                light.getPosition(),
            );
            WebGLShaderUniforms.setVector3(gl, program, "lightColorsGlobal[" + lightCount + "]", light.getEmission());
            lightCount++;
        }
        WebGLShaderUniforms.setInt(gl, program, "numberOfLights", lightCount);
        WebGLShaderUniforms.setVector3(gl, program, "ambientColor", material.getAmbient());
        WebGLShaderUniforms.setVector3(gl, program, "diffuseColor", material.getDiffuse());
        WebGLShaderUniforms.setVector3(gl, program, "specularColor", material.getSpecular());
        WebGLShaderUniforms.setFloat(gl, program, "phongExponent", material.getPhongExponent());
        WebGLShaderUniforms.setInt(gl, program, "withTexture", 0);
        WebGLShaderUniforms.setInt(gl, program, "withBumpMap", 0);
    }

    private static uploadMesh(
        gl: WebGL2RenderingContext,
        mesh: TriangleArrayBuilder.TriangleArrays,
        arrow: Arrow,
    ): ArrowResources {
        const vertexArray = gl.createVertexArray();
        const positionBuffer = gl.createBuffer();
        const normalBuffer = gl.createBuffer();
        const uvBuffer = gl.createBuffer();
        if (vertexArray === null || positionBuffer === null || normalBuffer === null || uvBuffer === null) {
            throw new Error("Failed to create arrow renderer buffers");
        }

        gl.bindVertexArray(vertexArray);

        WebGLArrowRenderer.uploadBuffer(gl, positionBuffer, 0, 3, mesh.getPositions());
        WebGLArrowRenderer.uploadBuffer(gl, normalBuffer, 1, 3, mesh.getNormals());
        WebGLArrowRenderer.uploadBuffer(gl, uvBuffer, 2, 2, mesh.getUvs());

        gl.bindBuffer(gl.ARRAY_BUFFER, null);
        gl.bindVertexArray(null);

        const resources: ArrowResources = {
            vertexArray,
            positionBuffer,
            normalBuffer,
            uvBuffer,
            vertexCount: mesh.getVertexCount(),
            baseRadius: arrow.getBaseRadius(),
            headRadius: arrow.getHeadRadius(),
            baseLength: arrow.getBaseLength(),
            headLength: arrow.getHeadLength(),
        };
        WebGLArrowRenderer.resources.set(gl, resources);
        return resources;
    }

    private static uploadBuffer(
        gl: WebGL2RenderingContext,
        buffer: WebGLBuffer,
        attrib: number,
        size: number,
        data: Float32Array,
    ): void {
        gl.bindBuffer(gl.ARRAY_BUFFER, buffer);
        gl.bufferData(gl.ARRAY_BUFFER, data, gl.STATIC_DRAW);
        gl.enableVertexAttribArray(attrib);
        gl.vertexAttribPointer(attrib, size, gl.FLOAT, false, 0, 0);
    }
}
