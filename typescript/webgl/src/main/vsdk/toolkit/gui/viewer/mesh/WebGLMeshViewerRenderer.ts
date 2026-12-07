import {
    ColorRgb,
    LightGizmoStyle,
    RendererConfiguration,
    SimpleMaterial,
    TriangleMesh,
    TriangleMeshGroup,
    Viewport,
    ViewportSet,
    type Camera,
    type Image,
    type LabelImageProvider,
    type Light,
    type Matrix4x4d,
    type SimpleBody,
    type Vector3Dd,
} from "@vitral/base";
import { WebGLCameraRenderer } from "../../../render/webgl/WebGLCameraRenderer.js";
import { WebGLImageRenderer } from "../../../render/webgl/WebGLImageRenderer.js";
import { WebGLLightRenderer } from "../../../render/webgl/WebGLLightRenderer.js";
import { WebGLRayGizmoRenderer } from "../../../render/webgl/WebGLRayGizmoRenderer.js";
import { WebGLRendererConfigurationShaderSelector } from "../../../render/webgl/WebGLRendererConfigurationShaderSelector.js";
import { WebGLViewportWindow } from "../../../render/webgl/viewport/WebGLViewportWindow.js";
import { WebGLViewerSelectionRenderer } from "../common/WebGLViewerSelectionRenderer.js";
import type { MeshViewerModel } from "./MeshViewerModel.js";

interface MeshFrame {
    readonly positions: Float32Array;
    readonly normals: Float32Array;
    readonly uvs: Float32Array;
}

interface MeshFrames {
    readonly surface: MeshFrame;
    readonly wire: MeshFrame;
}

interface MeshBuffers {
    readonly vertexArray: WebGLVertexArrayObject;
    readonly positionBuffer: WebGLBuffer;
    readonly normalBuffer: WebGLBuffer;
    readonly uvBuffer: WebGLBuffer;
}

/** A run of consecutive triangles of a mesh drawn with one material and texture. */
interface MaterialRange {
    readonly firstTriangle: number;
    readonly endTriangle: number;
    readonly material: SimpleMaterial;
    readonly texture: Image | null;
}

/**
Draws the scene of `MeshAssetViewer`, from the `Jogl4DebuggerRenderer` of
`java/testsuite/Jogl4Examples/MeshExample` (and its TypeScript port in the
testsuite): the triangle meshes of the bodies as surfaces, wires and points,
as the renderer configuration selects, the lights as billboards, and the ray
gizmo with its input boxes. While an element is selected, the surfaces are
drawn with an opacity of `WebGLViewerSelectionRenderer.SURFACE_OPACITY`
between the two passes of the selection, as the MD2 viewer does.

Unlike the example, which draws every mesh with the material of its body,
the triangles of a mesh with material ranges (those of a 3DS file, ordered by
material by `Reader3ds`) are drawn with the material and texture of their
range. WebGL has no polygon mode nor point size: the wires are the edges of
the triangles drawn as `LINES`, and the size of the points goes to the
`pointSizeLocal` uniform. The vertex arrays of each mesh are built once.
*/
export class WebGLMeshViewerRenderer {
    private static readonly SURFACE_POLYGON_OFFSET_FACTOR = 1.0;
    private static readonly SURFACE_POLYGON_OFFSET_UNITS = 1.0;
    private static readonly BACKGROUND = new ColorRgb(0.5, 0.5, 0.9);

    private readonly frames = new WeakMap<TriangleMesh, MeshFrames | null>();
    private surfaceBuffers: MeshBuffers | null = null;
    private wireBuffers: MeshBuffers | null = null;
    private readonly viewportSet = new ViewportSet();
    private readonly viewport = new Viewport();
    private readonly viewportWindow: WebGLViewportWindow;

    public constructor(
        private readonly model: MeshViewerModel,
        labelImageProvider: LabelImageProvider,
    ) {
        this.viewport.setBorder(0);
        this.viewportSet.addViewport(this.viewport);
        this.viewportWindow = new WebGLViewportWindow(this.viewportSet, this.viewport, labelImageProvider);
    }

    /** The viewport set where the input boxes of the ray gizmo are drawn. */
    public getViewportSet(): ViewportSet {
        return this.viewportSet;
    }

    public async init(gl: WebGL2RenderingContext): Promise<void> {
        this.surfaceBuffers = WebGLMeshViewerRenderer.createBuffers(gl);
        this.wireBuffers = WebGLMeshViewerRenderer.createBuffers(gl);
        await WebGLViewerSelectionRenderer.prepare(gl);
    }

    public reshape(gl: WebGL2RenderingContext, width: number, height: number): void {
        gl.viewport(0, 0, width, height);
        this.model.getCamera().updateViewportResize(width, height);
        this.viewportSet.resize(width, height);
    }

    public async display(gl: WebGL2RenderingContext): Promise<void> {
        const background = WebGLMeshViewerRenderer.BACKGROUND;
        gl.enable(gl.DEPTH_TEST);
        gl.depthMask(true);
        gl.depthFunc(gl.LESS);
        gl.disable(gl.CULL_FACE);
        gl.clearColor(background.r(), background.g(), background.b(), 1.0);
        gl.clear(gl.COLOR_BUFFER_BIT | gl.DEPTH_BUFFER_BIT);

        const lights = this.model.getLights();
        const camera = this.model.getCamera();
        const bodies = this.model.getScene().getSimpleBodies();
        const selection = this.model.getSelectionGeometry();
        if (selection !== null) {
            await WebGLViewerSelectionRenderer.drawUnderlay(gl, camera, selection);
            WebGLViewerSelectionRenderer.beginTranslucentSurface(gl);
        }
        for (let i = 0; i < bodies.size(); i++) {
            await this.drawSimpleBody(gl, bodies.get(i), camera, lights, this.model.getQualitySelection());
        }
        if (selection !== null) {
            WebGLViewerSelectionRenderer.endTranslucentSurface(gl);
            await WebGLViewerSelectionRenderer.draw(gl, camera, selection);
        }
        for (const light of lights) {
            await WebGLLightRenderer.draw(gl, light, camera, LightGizmoStyle.OMNI_BILLBOARD);
        }
        const rayGizmo = this.model.getRayGizmo();
        rayGizmo.acquireSnapshot();
        await WebGLRayGizmoRenderer.draw(gl, rayGizmo, camera, lights);
        if (rayGizmo.isVisible()) {
            await this.viewportWindow.drawInputGizmo(gl, rayGizmo.getInputGizmo());
        }
    }

    public dispose(gl: WebGL2RenderingContext): void {
        WebGLRendererConfigurationShaderSelector.dispose(gl);
        WebGLCameraRenderer.dispose(gl);
        WebGLRayGizmoRenderer.dispose(gl);
        this.viewportWindow.disposeGlResources(gl);
        WebGLMeshViewerRenderer.deleteBuffers(gl, this.surfaceBuffers);
        WebGLMeshViewerRenderer.deleteBuffers(gl, this.wireBuffers);
        this.surfaceBuffers = null;
        this.wireBuffers = null;
    }

    private async drawSimpleBody(
        gl: WebGL2RenderingContext,
        body: SimpleBody,
        camera: Camera,
        lights: Light[],
        quality: RendererConfiguration,
    ): Promise<void> {
        const meshes = WebGLMeshViewerRenderer.meshesOf(body);
        if (meshes.length === 0 || this.surfaceBuffers === null || this.wireBuffers === null) {
            return;
        }
        const modelMatrix = body.getTransformationMatrix();
        const projection = WebGLCameraRenderer.activate(gl, camera);
        const modelViewProjection = projection.multiply(modelMatrix);
        const modelIt = modelMatrix.invert().transpose();
        const transforms = { modelViewProjection, modelMatrix, modelIt };
        const bodyMaterial = body.getMaterial() ?? WebGLMeshViewerRenderer.defaultMaterial();

        for (const mesh of meshes) {
            const frames = this.framesOf(mesh);
            if (frames === null) {
                continue;
            }
            WebGLMeshViewerRenderer.uploadInto(gl, this.surfaceBuffers, frames.surface);
            WebGLMeshViewerRenderer.uploadInto(gl, this.wireBuffers, frames.wire);
            const vertexCount = Math.trunc(frames.surface.positions.length / 3);

            if (quality.isSurfacesSet()) {
                for (const range of WebGLMeshViewerRenderer.materialRanges(mesh, body, bodyMaterial)) {
                    let textureId: WebGLTexture | null = null;
                    if (range.texture !== null && quality.isTextureSet()) {
                        textureId = WebGLImageRenderer.activate(gl, range.texture);
                    }
                    const withTexture = textureId !== null;
                    const program = await WebGLRendererConfigurationShaderSelector.selectSurfaceShaderProgram(
                        gl,
                        quality,
                        withTexture,
                        false,
                    );
                    WebGLMeshViewerRenderer.configureProgram(
                        gl,
                        program,
                        transforms,
                        camera,
                        lights,
                        range.material,
                        quality,
                        textureId,
                    );
                    gl.enable(gl.POLYGON_OFFSET_FILL);
                    gl.polygonOffset(
                        WebGLMeshViewerRenderer.SURFACE_POLYGON_OFFSET_FACTOR,
                        WebGLMeshViewerRenderer.SURFACE_POLYGON_OFFSET_UNITS,
                    );
                    gl.depthMask(true);
                    gl.depthFunc(gl.LESS);
                    gl.bindVertexArray(this.surfaceBuffers.vertexArray);
                    gl.drawArrays(gl.TRIANGLES, 3 * range.firstTriangle, 3 * (range.endTriangle - range.firstTriangle));
                    gl.bindVertexArray(null);
                    gl.disable(gl.POLYGON_OFFSET_FILL);
                    WebGLRendererConfigurationShaderSelector.deactivateShader(gl);
                    gl.bindTexture(gl.TEXTURE_2D, null);
                }
            }
            if (quality.isWiresSet()) {
                const program = await this.unlitProgram(gl);
                WebGLMeshViewerRenderer.configureProgram(
                    gl,
                    program,
                    transforms,
                    camera,
                    lights,
                    WebGLMeshViewerRenderer.flatMaterial(new ColorRgb(1, 1, 1)),
                    WebGLMeshViewerRenderer.unlitQuality(),
                    null,
                );
                gl.depthMask(false);
                gl.depthFunc(gl.LEQUAL);
                gl.bindVertexArray(this.wireBuffers.vertexArray);
                gl.drawArrays(gl.LINES, 0, Math.trunc(frames.wire.positions.length / 3));
                gl.bindVertexArray(null);
                WebGLRendererConfigurationShaderSelector.deactivateShader(gl);
            }
            if (quality.isPointsSet()) {
                const program = await this.unlitProgram(gl);
                WebGLMeshViewerRenderer.configureProgram(
                    gl,
                    program,
                    transforms,
                    camera,
                    lights,
                    WebGLMeshViewerRenderer.flatMaterial(new ColorRgb(1, 0, 0)),
                    WebGLMeshViewerRenderer.unlitQuality(),
                    null,
                );
                const pointSize = gl.getUniformLocation(program, "pointSizeLocal");
                if (pointSize !== null) {
                    gl.uniform1f(pointSize, 4.0);
                }
                gl.depthMask(false);
                gl.depthFunc(gl.LEQUAL);
                gl.bindVertexArray(this.surfaceBuffers.vertexArray);
                gl.drawArrays(gl.POINTS, 0, vertexCount);
                gl.bindVertexArray(null);
                WebGLRendererConfigurationShaderSelector.deactivateShader(gl);
            }
            gl.depthMask(true);
            gl.depthFunc(gl.LESS);
        }
    }

    private unlitProgram(gl: WebGL2RenderingContext): Promise<WebGLProgram> {
        return WebGLRendererConfigurationShaderSelector.selectSurfaceShaderProgram(
            gl,
            WebGLMeshViewerRenderer.unlitQuality(),
            false,
            false,
        );
    }

    private framesOf(mesh: TriangleMesh): MeshFrames | null {
        let frames = this.frames.get(mesh);
        if (frames === undefined) {
            const surface = WebGLMeshViewerRenderer.buildFrame(mesh);
            frames = surface === null ? null : { surface, wire: WebGLMeshViewerRenderer.buildWireFrame(surface) };
            this.frames.set(mesh, frames);
        }
        return frames;
    }

    private static meshesOf(body: SimpleBody): TriangleMesh[] {
        const geometry = body.getGeometry();
        if (geometry instanceof TriangleMesh) {
            return [geometry];
        }
        if (geometry instanceof TriangleMeshGroup) {
            return geometry.getMeshes().filter((mesh): mesh is TriangleMesh => mesh instanceof TriangleMesh);
        }
        return [];
    }

    /**
    The runs of triangles of a mesh by material: those of its material
    ranges (each one `[end triangle, material index]`), or the whole mesh
    with the material and texture of the body.
    */
    private static materialRanges(mesh: TriangleMesh, body: SimpleBody, bodyMaterial: SimpleMaterial): MaterialRange[] {
        const numTriangles = mesh.getNumTriangles();
        const ranges = mesh.getMaterialRanges();
        const materials = mesh.getMaterials();
        const textures = mesh.getTextures();
        const bodyTexture = body.getTexture() ?? textures?.[0] ?? null;
        if (ranges === null || ranges.length === 0 || materials === null) {
            return [{ firstTriangle: 0, endTriangle: numTriangles, material: bodyMaterial, texture: bodyTexture }];
        }
        const result: MaterialRange[] = [];
        let first = 0;
        for (const [end, index] of ranges) {
            const endTriangle = Math.min(end!, numTriangles);
            if (endTriangle > first) {
                result.push({
                    firstTriangle: first,
                    endTriangle,
                    material: materials[index!] ?? bodyMaterial,
                    texture: textures?.[index!] ?? null,
                });
            }
            first = Math.max(first, endTriangle);
        }
        return result;
    }

    private static configureProgram(
        gl: WebGL2RenderingContext,
        program: WebGLProgram,
        transforms: { modelViewProjection: Matrix4x4d; modelMatrix: Matrix4x4d; modelIt: Matrix4x4d },
        camera: Camera,
        lights: Light[],
        material: SimpleMaterial,
        quality: RendererConfiguration,
        textureId: WebGLTexture | null,
    ): void {
        const kd = material.getDiffuse();
        WebGLRendererConfigurationShaderSelector.activateShader(
            gl,
            program,
            transforms.modelViewProjection,
            quality,
            kd.r(),
            kd.g(),
            kd.b(),
        );
        const uniform = (name: string): WebGLUniformLocation | null => gl.getUniformLocation(program, name);
        const setMatrix = (name: string, matrix: Matrix4x4d): void => {
            gl.uniformMatrix4fv(uniform(name), false, matrix.exportToFloatArrayColumnOrder());
        };
        const setVector = (name: string, v: Vector3Dd): void => gl.uniform3f(uniform(name), v.x(), v.y(), v.z());
        const setColor = (name: string, c: ColorRgb): void => gl.uniform3f(uniform(name), c.r(), c.g(), c.b());

        setMatrix("modelViewLocal", transforms.modelMatrix);
        setMatrix("modelViewITLocal", transforms.modelIt);
        setVector("cameraPositionGlobal", camera.getPosition());
        lights.forEach((light, i) => {
            setVector("lightPositionsGlobal[" + i + "]", light.getPosition());
            setColor("lightColorsGlobal[" + i + "]", light.getEmission());
        });
        gl.uniform1i(uniform("numberOfLights"), lights.length);
        setColor("ambientColor", material.getAmbient());
        setColor("diffuseColor", material.getDiffuse());
        setColor("specularColor", material.getSpecular());
        gl.uniform1f(uniform("phongExponent"), material.getPhongExponent());
        gl.uniform1i(uniform("withTexture"), textureId !== null ? 1 : 0);
        gl.uniform1i(uniform("withBumpMap"), 0);
        if (textureId !== null) {
            gl.activeTexture(gl.TEXTURE0);
            gl.bindTexture(gl.TEXTURE_2D, textureId);
        }
    }

    /** The vertices of the triangles of a mesh, three for each triangle, in the order of its triangles. */
    private static buildFrame(mesh: TriangleMesh): MeshFrame | null {
        const indices = mesh.getTriangleIndexes();
        const vertices = mesh.getVertexPositions();
        if (indices === null || vertices === null || indices.length === 0 || vertices.length === 0) {
            return null;
        }
        const normals = mesh.getVertexNormals();
        const uvs = mesh.getVertexUvs();
        const hasNormals = normals !== null && normals.length >= vertices.length;
        const hasUvs = uvs !== null && Math.trunc(uvs.length / 2) >= Math.trunc(vertices.length / 3);
        const positions = new Float32Array(indices.length * 3);
        const outNormals = new Float32Array(indices.length * 3);
        const outUvs = new Float32Array(indices.length * 2);

        indices.forEach((index, k) => {
            for (let c = 0; c < 3; c++) {
                positions[3 * k + c] = vertices[3 * index + c]!;
                outNormals[3 * k + c] = hasNormals ? normals[3 * index + c]! : c === 2 ? 1.0 : 0.0;
            }
            if (hasUvs) {
                outUvs[2 * k] = uvs[2 * index]!;
                outUvs[2 * k + 1] = uvs[2 * index + 1]!;
            }
        });
        return { positions, normals: outNormals, uvs: outUvs };
    }

    /** The three edges of every triangle of a frame, which the wire pass draws as `LINES`. */
    private static buildWireFrame(frame: MeshFrame): MeshFrame {
        const triangleCount = Math.trunc(frame.positions.length / 9);
        const positions = new Float32Array(triangleCount * 18);
        const normals = new Float32Array(triangleCount * 18);
        const uvs = new Float32Array(triangleCount * 12);
        const corners = [0, 1, 1, 2, 2, 0];
        let out = 0;
        for (let triangle = 0; triangle < triangleCount; triangle++) {
            for (const corner of corners) {
                const vertex = triangle * 3 + corner;
                positions.set(frame.positions.subarray(3 * vertex, 3 * vertex + 3), 3 * out);
                normals.set(frame.normals.subarray(3 * vertex, 3 * vertex + 3), 3 * out);
                uvs.set(frame.uvs.subarray(2 * vertex, 2 * vertex + 2), 2 * out);
                out++;
            }
        }
        return { positions, normals, uvs };
    }

    private static unlitQuality(): RendererConfiguration {
        const quality = new RendererConfiguration();
        quality.setShadingType(RendererConfiguration.SHADING_TYPE_NOLIGHT);
        quality.setTexture(false);
        quality.setBumpMap(false);
        return quality;
    }

    private static defaultMaterial(): SimpleMaterial {
        return new SimpleMaterial()
            .withAmbient(new ColorRgb(0.2, 0.2, 0.2))
            .withDiffuse(new ColorRgb(0.8, 0.8, 0.8))
            .withSpecular(new ColorRgb(1.0, 1.0, 1.0))
            .withPhongExponent(32.0);
    }

    private static flatMaterial(color: ColorRgb): SimpleMaterial {
        return new SimpleMaterial()
            .withAmbient(new ColorRgb(0, 0, 0))
            .withDiffuse(color)
            .withSpecular(new ColorRgb(0, 0, 0))
            .withPhongExponent(1.0);
    }

    private static uploadInto(gl: WebGL2RenderingContext, buffers: MeshBuffers, frame: MeshFrame): void {
        gl.bindVertexArray(buffers.vertexArray);
        const attribute = (location: number, buffer: WebGLBuffer, data: Float32Array, size: number): void => {
            gl.bindBuffer(gl.ARRAY_BUFFER, buffer);
            gl.bufferData(gl.ARRAY_BUFFER, data, gl.STREAM_DRAW);
            gl.enableVertexAttribArray(location);
            gl.vertexAttribPointer(location, size, gl.FLOAT, false, 0, 0);
        };
        attribute(0, buffers.positionBuffer, frame.positions, 3);
        attribute(1, buffers.normalBuffer, frame.normals, 3);
        attribute(2, buffers.uvBuffer, frame.uvs, 2);
        gl.bindBuffer(gl.ARRAY_BUFFER, null);
        gl.bindVertexArray(null);
    }

    private static createBuffers(gl: WebGL2RenderingContext): MeshBuffers {
        const vertexArray = gl.createVertexArray();
        const positionBuffer = gl.createBuffer();
        const normalBuffer = gl.createBuffer();
        const uvBuffer = gl.createBuffer();
        if (vertexArray === null || positionBuffer === null || normalBuffer === null || uvBuffer === null) {
            throw new Error("The mesh viewer could not create its WebGL buffers");
        }
        return { vertexArray, positionBuffer, normalBuffer, uvBuffer };
    }

    private static deleteBuffers(gl: WebGL2RenderingContext, buffers: MeshBuffers | null): void {
        if (buffers === null) {
            return;
        }
        gl.deleteBuffer(buffers.positionBuffer);
        gl.deleteBuffer(buffers.normalBuffer);
        gl.deleteBuffer(buffers.uvBuffer);
        gl.deleteVertexArray(buffers.vertexArray);
    }
}
