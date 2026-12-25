import {
    ColorRgb,
    Logger,
    Matrix4x4d,
    MeshNormalLines,
    MicroFacetedMaterial,
    PointLight,
    RendererConfiguration,
    SimpleMaterial,
    Vector3Dd,
    VSDK,
    type Camera,
    type Geometry,
    type Light,
    type RGBImageUncompressed,
} from "@vitral/base";
import { WebGLShaderUniforms } from "./WebGLShaderUniforms.js";
import { WebGLIlluminationUniforms } from "./WebGLIlluminationUniforms.js";
import { WebGLImageRenderer } from "./WebGLImageRenderer.js";
import { WebGLLineRenderer } from "./WebGLLineRenderer.js";
import { WebGLMinMaxRenderer } from "./WebGLMinMaxRenderer.js";
import { WebGLRendererConfigurationShaderSelector } from "./WebGLRendererConfigurationShaderSelector.js";
import { WebGLSelectionCornersRenderer } from "./WebGLSelectionCornersRenderer.js";
import { _WebGLContextCache } from "./_WebGLContextCache.js";

interface MeshGpuResources {
    vertexArray: WebGLVertexArrayObject;
    buffers: WebGLBuffer[];
    /// Index buffer of the edges of every triangle (see `renderWireMesh`)
    wireIndexBuffer: WebGLBuffer;
    wireIndexCount: number;
}

/**
A triangle mesh and the WebGL objects that hold it in the GPU (Java's
`Jogl4MeshRenderer.Mesh`). As a page can own several contexts, the GPU
objects are kept per context.
*/
export class WebGLMesh {
    private readonly positions: Float32Array;
    private readonly normals: Float32Array;
    private readonly uvs: Float32Array;
    private readonly tangents: Float32Array;
    private readonly biNormals: Float32Array;
    private readonly vertexCount: number;
    /// Vertices of the sides the geometry defines; the rest (if any) are
    /// back sides added to see open surfaces from both sides
    private frontVertexCount: number;
    private readonly characteristicSize: number;

    /** @internal */
    private readonly gpu = new _WebGLContextCache<MeshGpuResources>();

    /** @internal */
    private vertexNormalLinePositions: Float32Array | null = null;
    /** @internal */
    private vertexNormalLineColors: Float32Array | null = null;
    /** @internal */
    private triangleNormalLinePositions: Float32Array | null = null;
    /** @internal */
    private triangleNormalLineColors: Float32Array | null = null;

    /**
    @param positions x,y,z of each vertex; three consecutive vertices
    make a triangle
    @param normals x,y,z of the normal of each vertex
    @param uvs u,v of each vertex
    @param tangents x,y,z of the tangent of each vertex
    @param biNormals x,y,z of the binormal of each vertex
    @param characteristicSize approximate size of the mesh, used to scale
    the normal overlays
    */
    public constructor(
        positions: Float32Array,
        normals: Float32Array,
        uvs: Float32Array,
        tangents: Float32Array,
        biNormals: Float32Array,
        characteristicSize: number,
    ) {
        this.positions = positions;
        this.normals = normals;
        this.uvs = uvs;
        this.tangents = tangents;
        this.biNormals = biNormals;
        this.vertexCount = Math.trunc(positions.length / 3);
        this.frontVertexCount = this.vertexCount;
        this.characteristicSize = characteristicSize;
    }

    /**
    Marks the vertices after the first `count` ones as back sides of open
    surfaces: they are drawn as surfaces and wires, but their points and
    normals are not shown again.
    @param count number of vertices of the front sides
    */
    public setFrontVertexCount(count: number): void {
        this.frontVertexCount = Math.max(0, Math.min(count, this.vertexCount));
    }

    public getFrontVertexCount(): number {
        return this.frontVertexCount;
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

    public getTangents(): Float32Array {
        return this.tangents;
    }

    public getBiNormals(): Float32Array {
        return this.biNormals;
    }

    public getVertexCount(): number {
        return this.vertexCount;
    }

    public getCharacteristicSize(): number {
        return this.characteristicSize;
    }

    public getGpu(): _WebGLContextCache<MeshGpuResources> {
        return this.gpu;
    }

    public getVertexNormalLinePositions(): Float32Array | null {
        return this.vertexNormalLinePositions;
    }

    public setVertexNormalLinePositions(value: Float32Array | null): void {
        this.vertexNormalLinePositions = value;
    }

    public getVertexNormalLineColors(): Float32Array | null {
        return this.vertexNormalLineColors;
    }

    public setVertexNormalLineColors(value: Float32Array | null): void {
        this.vertexNormalLineColors = value;
    }

    public getTriangleNormalLinePositions(): Float32Array | null {
        return this.triangleNormalLinePositions;
    }

    public setTriangleNormalLinePositions(value: Float32Array | null): void {
        this.triangleNormalLinePositions = value;
    }

    public getTriangleNormalLineColors(): Float32Array | null {
        return this.triangleNormalLineColors;
    }

    public setTriangleNormalLineColors(value: Float32Array | null): void {
        this.triangleNormalLineColors = value;
    }
}

/**
Port of `vsdk.toolkit.render.jogl.Jogl4MeshRenderer`.

Renders any triangle mesh (given as non indexed arrays of positions, normals,
texture coordinates, tangents and binormals) honoring every bit of a
`RendererConfiguration` (surfaces, wires, points, normals, bounding volume,
texture, bump map and shading type), with the GLSL programs selected by
`WebGLRendererConfigurationShaderSelector`. It is the common flow shared by
the renderers of each geometry (see `WebGLSphereRenderer` and
`WebGLGeometryRenderer`).

The WebGL objects of a mesh are created the first time it is drawn in a
context, and must be released with `release` while that context is alive.

The runtime boundaries are the ones recorded in `WebGLSphereRenderer`: WebGL
has no `glPolygonMode`, so the wires pass draws the three edges of every
triangle as `LINES` (through an index buffer built once per mesh) instead of
asking the rasterizer to outline a filled primitive, and `POLYGON_OFFSET_LINE`
is equally absent, leaving the pass its depth state; WebGL has no
`glPointSize`, so the point size travels to the vertex shader as the
`pointSizeLocal` uniform; and a GLSL source arrives over `fetch`, so drawing is
asynchronous.
*/
export class WebGLMeshRenderer {
    private static readonly SURFACE_POLYGON_OFFSET_FACTOR = 1.0;
    private static readonly SURFACE_POLYGON_OFFSET_UNITS = 1.0;
    private static readonly NORMAL_LINE_DEPTH_BIAS_NDC = Math.fround(-1.0e-4);
    // [BLIN1978b] bump scales used by both shader and raytracer examples.
    private static readonly DEFAULT_BUMP_SCALE = new Vector3Dd(1.0, 1.0, 1.0);

    /// Size of the light arrays of the GLSL programs
    public static readonly MAX_LIGHTS = 8;
    private static tooManyLightsReported = false;

    // Every Phong/Gouraud/Cook-Torrance shader declares a `sTexture` sampler
    // even when the material has no diffuse texture (`withTexture` is set to
    // 0, and the shader does not sample it then). A 1x1 white texture is
    // bound to unit 0 instead, whenever the material has none, so nothing is
    // ever unbound while such a shader is active.
    private static readonly dummyTextures = new _WebGLContextCache<WebGLTexture>();

    private constructor() {}

    private static reportTooManyLights(count: number): void {
        if (WebGLMeshRenderer.tooManyLightsReported) {
            return;
        }
        WebGLMeshRenderer.tooManyLightsReported = true;
        Logger.reportMessage(
            null,
            VSDK.WARNING,
            "WebGLMeshRenderer",
            "Scene has " + count + " direct lights, but shaders use only the first " + WebGLMeshRenderer.MAX_LIGHTS,
        );
    }

    /**
    Draws a mesh, with the passes selected by the configuration. Java's two
    overloads are taken by the kind of the `lights` argument: a single light
    (or null, for a light at the camera) or a list of them.

    @param gl WebGL context
    @param mesh mesh to draw
    @param geometry geometry the mesh comes from, used for the bounding volume
    @param camera camera that views the mesh
    @param lights lights of the scene (at most `MAX_LIGHTS` are used), a single
    light, or null or empty to use a light at the camera
    @param material material of the surfaces
    @param quality bits of rendering configuration
    @param textureMap texture of the surfaces, or null
    @param normalMap normal (bump) map of the surfaces, or null
    @param localTransform transformation from the mesh space to world space
    */
    public static async draw(
        gl: WebGL2RenderingContext,
        mesh: WebGLMesh | null,
        geometry: Geometry | null,
        camera: Camera | null,
        lights: Light | Iterable<Light | null> | null,
        material: SimpleMaterial | null,
        quality: RendererConfiguration | null,
        textureMap: RGBImageUncompressed | null,
        normalMap: RGBImageUncompressed | null,
        localTransform: Matrix4x4d | null,
    ): Promise<void> {
        if (mesh === null || camera === null || material === null || quality === null) {
            return;
        }
        let lightList: readonly (Light | null)[] = WebGLMeshRenderer.toLightList(lights);
        if (lightList.length === 0) {
            lightList = [new PointLight(camera.getPosition(), new ColorRgb(1, 1, 1))];
        }

        WebGLMeshRenderer.upload(gl, mesh);

        const hasTexture: boolean = textureMap !== null;
        const hasNormalMap: boolean = normalMap !== null;
        const textureId: WebGLTexture | null = hasTexture ? WebGLImageRenderer.activate(gl, textureMap) : null;
        const normalMapId: WebGLTexture | null =
            hasNormalMap && quality.isBumpMapSet() ? WebGLImageRenderer.activate(gl, normalMap) : null;

        const localTransformNotNull: Matrix4x4d =
            localTransform !== null ? localTransform : Matrix4x4d.identityMatrix();
        await WebGLMeshRenderer.drawPasses(
            gl,
            mesh,
            geometry,
            camera,
            lightList,
            material,
            quality,
            textureId,
            normalMapId,
            hasTexture,
            localTransformNotNull,
        );
    }

    /**
    @return the lights of Java's two overloads as one list: a single light,
    or a list of them (i.e. the `ArrayList` of a scene)
    */
    public static toLightList(lights: Light | Iterable<Light | null> | null): (Light | null)[] {
        if (lights === null) {
            return [];
        }
        if (typeof (lights as Partial<Iterable<Light | null>>)[Symbol.iterator] === "function") {
            return Array.from(lights as Iterable<Light | null>);
        }
        return [lights as Light];
    }

    private static async drawPasses(
        gl: WebGL2RenderingContext,
        mesh: WebGLMesh,
        geometry: Geometry | null,
        camera: Camera,
        lights: readonly (Light | null)[],
        material: SimpleMaterial,
        quality: RendererConfiguration,
        textureId: WebGLTexture | null,
        normalMapId: WebGLTexture | null,
        hasTexture: boolean,
        localTransform: Matrix4x4d,
    ): Promise<void> {
        const modelViewProjection: Matrix4x4d = camera.calculateProjectionMatrix().multiply(localTransform);
        const modelViewITLocal: Matrix4x4d = localTransform.invert().transpose();
        const resources: MeshGpuResources = mesh.getGpu().get(gl)!;

        if (quality.isSurfacesSet()) {
            const program: WebGLProgram = await WebGLRendererConfigurationShaderSelector.selectSurfaceShaderProgram(
                gl,
                quality,
                hasTexture,
                normalMapId !== null,
            );
            WebGLMeshRenderer.configureProgram(
                gl,
                program,
                modelViewProjection,
                localTransform,
                modelViewITLocal,
                camera,
                lights,
                material,
                quality,
                textureId,
                normalMapId,
            );

            // Pass 1: Surfaces. Push slightly backwards to avoid z-fighting
            // with overlay passes (wireframe/points).
            gl.enable(gl.DEPTH_TEST);
            gl.depthMask(true);
            gl.depthFunc(gl.LESS);
            gl.enable(gl.POLYGON_OFFSET_FILL);
            gl.polygonOffset(
                WebGLMeshRenderer.SURFACE_POLYGON_OFFSET_FACTOR,
                WebGLMeshRenderer.SURFACE_POLYGON_OFFSET_UNITS,
            );
            gl.enable(gl.CULL_FACE);
            gl.cullFace(gl.BACK);
            WebGLMeshRenderer.renderMesh(gl, mesh, resources);
            gl.disable(gl.POLYGON_OFFSET_FILL);

            WebGLRendererConfigurationShaderSelector.deactivateShader(gl);
        }

        if (quality.isWiresSet()) {
            const wireQuality = new RendererConfiguration();
            wireQuality.setTexture(false);
            wireQuality.setUseVertexColors(false);
            wireQuality.setShadingType(RendererConfiguration.SHADING_TYPE_NOLIGHT);

            const wireProgram: WebGLProgram = await WebGLRendererConfigurationShaderSelector.selectSurfaceShaderProgram(
                gl,
                wireQuality,
                false,
                false,
            );

            let wireMaterial = new SimpleMaterial(material);
            wireMaterial = wireMaterial.withDiffuse(new ColorRgb(1, 1, 1));
            wireMaterial = wireMaterial.withSpecular(new ColorRgb(0, 0, 0));
            wireMaterial = wireMaterial.withAmbient(new ColorRgb(0, 0, 0));

            WebGLMeshRenderer.configureProgram(
                gl,
                wireProgram,
                modelViewProjection,
                localTransform,
                modelViewITLocal,
                camera,
                lights,
                wireMaterial,
                wireQuality,
                null,
                null,
            );

            // Pass 2: Wires. Keep depth test but bias in front of surfaces.
            gl.enable(gl.DEPTH_TEST);
            gl.depthMask(false);
            gl.depthFunc(gl.LEQUAL);
            gl.disable(gl.CULL_FACE);
            gl.lineWidth(1.0);
            WebGLMeshRenderer.renderWireMesh(gl, resources);

            WebGLRendererConfigurationShaderSelector.deactivateShader(gl);
        }

        if (quality.isPointsSet()) {
            const pointQuality = new RendererConfiguration();
            pointQuality.setTexture(false);
            pointQuality.setUseVertexColors(false);
            pointQuality.setShadingType(RendererConfiguration.SHADING_TYPE_NOLIGHT);

            const pointsProgram: WebGLProgram =
                await WebGLRendererConfigurationShaderSelector.selectSurfaceShaderProgram(
                    gl,
                    pointQuality,
                    false,
                    false,
                );

            let pointMaterial = new SimpleMaterial(material);
            pointMaterial = pointMaterial.withAmbient(new ColorRgb(0, 0, 0));
            pointMaterial = pointMaterial.withDiffuse(new ColorRgb(1, 0, 0)); // #ff0000
            pointMaterial = pointMaterial.withSpecular(new ColorRgb(0, 0, 0));

            WebGLMeshRenderer.configureProgram(
                gl,
                pointsProgram,
                modelViewProjection,
                localTransform,
                modelViewITLocal,
                camera,
                lights,
                pointMaterial,
                pointQuality,
                null,
                null,
            );

            // Pass 3: Points. Draw last with depth test against surfaces
            // (and no depth writes), so points appear above wireframe.
            gl.enable(gl.DEPTH_TEST);
            gl.depthMask(false);
            gl.depthFunc(gl.LEQUAL);
            gl.disable(gl.CULL_FACE);
            WebGLShaderUniforms.setFloat(gl, pointsProgram, "pointSizeLocal", 4.0);
            gl.bindVertexArray(resources.vertexArray);
            gl.drawArrays(gl.POINTS, 0, mesh.getFrontVertexCount());
            gl.bindVertexArray(null);

            WebGLRendererConfigurationShaderSelector.deactivateShader(gl);
        }

        if (quality.isNormalsSet() || quality.isTrianglesNormalsSet()) {
            await WebGLMeshRenderer.drawNormalOverlays(gl, mesh, quality, modelViewProjection);
        }

        if (quality.isBoundingVolumeSet()) {
            await WebGLMinMaxRenderer.draw(gl, geometry, camera, localTransform);
        }

        if (quality.isSelectionCornersSet()) {
            await WebGLSelectionCornersRenderer.draw(gl, geometry, camera, localTransform);
        }

        gl.depthMask(true);
        gl.depthFunc(gl.LESS);
        gl.bindTexture(gl.TEXTURE_2D, null);
    }

    /**
    Releases the WebGL objects of a mesh in a context. PRE: the context is
    alive.
    */
    public static release(gl: WebGL2RenderingContext, mesh: WebGLMesh | null): void {
        const resources: MeshGpuResources | undefined = mesh === null ? undefined : mesh.getGpu().get(gl);

        if (mesh === null || resources === undefined) {
            return;
        }
        for (const buffer of resources.buffers) {
            gl.deleteBuffer(buffer);
        }
        gl.deleteBuffer(resources.wireIndexBuffer);
        gl.deleteVertexArray(resources.vertexArray);
        mesh.getGpu().delete(gl);
    }

    /**
    Releases the resources shared by all the meshes.
    */
    public static dispose(gl: WebGL2RenderingContext): void {
        WebGLMinMaxRenderer.dispose(gl);
        const dummy: WebGLTexture | undefined = WebGLMeshRenderer.dummyTextures.get(gl);
        if (dummy !== undefined) {
            gl.deleteTexture(dummy);
            WebGLMeshRenderer.dummyTextures.delete(gl);
        }
    }

    /**
    @return the 1x1 white texture, created the first time it is needed
    */
    private static ensureDummyTexture(gl: WebGL2RenderingContext): WebGLTexture | null {
        const existing: WebGLTexture | undefined = WebGLMeshRenderer.dummyTextures.get(gl);

        if (existing !== undefined) {
            return existing;
        }

        const texture: WebGLTexture | null = gl.createTexture();

        if (texture === null) {
            return null;
        }
        gl.bindTexture(gl.TEXTURE_2D, texture);
        gl.pixelStorei(gl.UNPACK_ALIGNMENT, 1);
        gl.texImage2D(gl.TEXTURE_2D, 0, gl.RGB8, 1, 1, 0, gl.RGB, gl.UNSIGNED_BYTE, new Uint8Array([255, 255, 255]));
        gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_MAG_FILTER, gl.NEAREST);
        gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_MIN_FILTER, gl.NEAREST);
        gl.bindTexture(gl.TEXTURE_2D, null);
        WebGLMeshRenderer.dummyTextures.set(gl, texture);

        return texture;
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
        textureId: WebGLTexture | null,
        normalMapId: WebGLTexture | null,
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
        const directLights: number = WebGLIlluminationUniforms.setSceneLights(gl, program, lights);
        if (directLights > WebGLMeshRenderer.MAX_LIGHTS) {
            WebGLMeshRenderer.reportTooManyLights(directLights);
        }

        WebGLShaderUniforms.setVector3(gl, program, "ambientColor", material.getAmbient());
        WebGLShaderUniforms.setVector3(gl, program, "diffuseColor", material.getDiffuse());
        WebGLShaderUniforms.setVector3(gl, program, "specularColor", material.getSpecular());
        WebGLShaderUniforms.setVector3(gl, program, "bumpScale", WebGLMeshRenderer.DEFAULT_BUMP_SCALE);
        WebGLShaderUniforms.setFloat(gl, program, "phongExponent", material.getPhongExponent());
        WebGLMeshRenderer.configureMicroFacetUniforms(gl, program, material);
        WebGLShaderUniforms.setInt(gl, program, "withTexture", quality.isTextureSet() && textureId !== null ? 1 : 0);
        WebGLShaderUniforms.setInt(gl, program, "withBumpMap", quality.isBumpMapSet() && normalMapId !== null ? 1 : 0);

        gl.activeTexture(gl.TEXTURE0);
        gl.bindTexture(gl.TEXTURE_2D, textureId !== null ? textureId : WebGLMeshRenderer.ensureDummyTexture(gl));

        if (normalMapId !== null) {
            gl.activeTexture(gl.TEXTURE1);
            gl.bindTexture(gl.TEXTURE_2D, normalMapId);
            gl.activeTexture(gl.TEXTURE0);
        }
    }

    private static configureMicroFacetUniforms(
        gl: WebGL2RenderingContext,
        program: WebGLProgram,
        material: SimpleMaterial,
    ): void {
        let roughness = 0.35;
        let alpha: number = roughness * roughness;
        let fresnelF0: ColorRgb = material.getSpecular();
        let kd = 1.0;
        let ks = 1.0;
        let fresnelModel: number = MicroFacetedMaterial.FRESNEL_MODEL_SCHLICK;
        let ndfModel: number = MicroFacetedMaterial.NDF_MODEL_BECKMANN;
        let geometryModel: number = MicroFacetedMaterial.GEOMETRY_MODEL_SMITH;
        let eta = new ColorRgb(1.5, 1.5, 1.5);
        let kappa = new ColorRgb(0.0, 0.0, 0.0);

        if (material instanceof MicroFacetedMaterial) {
            roughness = material.getRoughness();
            alpha = material.getAlpha();
            fresnelF0 = material.getFresnelF0();
            kd = material.getKd();
            ks = material.getKs();
            fresnelModel = material.getFresnelModel();
            ndfModel = material.getNdfModel();
            geometryModel = material.getGeometryModel();
            eta = material.getEta();
            kappa = material.getKappa();
        }

        WebGLShaderUniforms.setFloat(gl, program, "cookRoughness", roughness);
        WebGLShaderUniforms.setFloat(gl, program, "cookAlpha", alpha);
        WebGLShaderUniforms.setFloat(gl, program, "cookKd", kd);
        WebGLShaderUniforms.setFloat(gl, program, "cookKs", ks);
        WebGLShaderUniforms.setVector3(gl, program, "cookF0", fresnelF0);
        WebGLShaderUniforms.setVector3(gl, program, "cookEta", eta);
        WebGLShaderUniforms.setVector3(gl, program, "cookKappa", kappa);
        WebGLShaderUniforms.setInt(gl, program, "cookFresnelModel", fresnelModel);
        WebGLShaderUniforms.setInt(gl, program, "cookNdfModel", ndfModel);
        WebGLShaderUniforms.setInt(gl, program, "cookGeometryModel", geometryModel);
    }

    private static renderMesh(gl: WebGL2RenderingContext, mesh: WebGLMesh, resources: MeshGpuResources): void {
        gl.bindVertexArray(resources.vertexArray);
        gl.drawArrays(gl.TRIANGLES, 0, mesh.getVertexCount());
        gl.bindVertexArray(null);
    }

    /**
    The stand-in for Java's `glPolygonMode(GL_FRONT_AND_BACK, GL_LINE)` over
    the same mesh: `LINES` over the three edges of every triangle.
    */
    private static renderWireMesh(gl: WebGL2RenderingContext, resources: MeshGpuResources): void {
        gl.bindVertexArray(resources.vertexArray);
        gl.bindBuffer(gl.ELEMENT_ARRAY_BUFFER, resources.wireIndexBuffer);
        gl.drawElements(gl.LINES, resources.wireIndexCount, gl.UNSIGNED_INT, 0);
        gl.bindVertexArray(null);
        gl.bindBuffer(gl.ELEMENT_ARRAY_BUFFER, null);
    }

    private static upload(gl: WebGL2RenderingContext, mesh: WebGLMesh): void {
        if (mesh.getGpu().has(gl)) {
            return;
        }
        const vertexArray: WebGLVertexArrayObject | null = gl.createVertexArray();
        const wireIndexBuffer: WebGLBuffer | null = gl.createBuffer();

        if (vertexArray === null || wireIndexBuffer === null) {
            throw new Error("WebGLMeshRenderer: cannot create the GL objects of a mesh");
        }
        const buffers: WebGLBuffer[] = [];

        gl.bindVertexArray(vertexArray);
        buffers.push(WebGLMeshRenderer.uploadFloatBuffer(gl, 0, 3, mesh.getPositions()));
        buffers.push(WebGLMeshRenderer.uploadFloatBuffer(gl, 1, 3, mesh.getNormals()));
        buffers.push(WebGLMeshRenderer.uploadFloatBuffer(gl, 2, 2, mesh.getUvs()));
        buffers.push(WebGLMeshRenderer.uploadFloatBuffer(gl, 3, 3, mesh.getTangents()));
        buffers.push(WebGLMeshRenderer.uploadFloatBuffer(gl, 4, 3, mesh.getBiNormals()));
        gl.bindBuffer(gl.ARRAY_BUFFER, null);
        gl.bindVertexArray(null);

        const triangleCount: number = Math.trunc(mesh.getVertexCount() / 3);
        const indices = new Uint32Array(triangleCount * 6);
        let out = 0;
        for (let triangle = 0; triangle < triangleCount; triangle++) {
            const base: number = triangle * 3;
            indices[out++] = base;
            indices[out++] = base + 1;
            indices[out++] = base + 1;
            indices[out++] = base + 2;
            indices[out++] = base + 2;
            indices[out++] = base;
        }
        gl.bindBuffer(gl.ELEMENT_ARRAY_BUFFER, wireIndexBuffer);
        gl.bufferData(gl.ELEMENT_ARRAY_BUFFER, indices, gl.STATIC_DRAW);
        gl.bindBuffer(gl.ELEMENT_ARRAY_BUFFER, null);

        mesh.getGpu().set(gl, { vertexArray, buffers, wireIndexBuffer, wireIndexCount: indices.length });
    }

    private static uploadFloatBuffer(
        gl: WebGL2RenderingContext,
        attribIndex: number,
        coordinatesSize: number,
        data: Float32Array,
    ): WebGLBuffer {
        const buffer: WebGLBuffer | null = gl.createBuffer();

        if (buffer === null) {
            throw new Error("WebGLMeshRenderer: cannot create a vertex buffer");
        }
        gl.bindBuffer(gl.ARRAY_BUFFER, buffer);
        gl.bufferData(gl.ARRAY_BUFFER, data, gl.STATIC_DRAW);
        gl.enableVertexAttribArray(attribIndex);
        gl.vertexAttribPointer(attribIndex, coordinatesSize, gl.FLOAT, false, 0, 0);
        return buffer;
    }

    private static async drawNormalOverlays(
        gl: WebGL2RenderingContext,
        mesh: WebGLMesh,
        quality: RendererConfiguration,
        modelViewProjection: Matrix4x4d,
    ): Promise<void> {
        gl.enable(gl.DEPTH_TEST);
        gl.depthMask(false);
        gl.depthFunc(gl.LEQUAL);
        gl.disable(gl.CULL_FACE);

        if (quality.isNormalsSet()) {
            if (mesh.getVertexNormalLinePositions() === null || mesh.getVertexNormalLineColors() === null) {
                mesh.setVertexNormalLinePositions(
                    MeshNormalLines.buildVertexNormalLines(
                        mesh.getPositions(),
                        mesh.getNormals(),
                        mesh.getFrontVertexCount(),
                        mesh.getCharacteristicSize(),
                    ),
                );
                mesh.setVertexNormalLineColors(
                    MeshNormalLines.buildUniformColors(
                        mesh.getVertexNormalLinePositions()!.length / 3,
                        MeshNormalLines.VERTEX_NORMAL_COLOR,
                    ),
                );
            }
            await WebGLLineRenderer.drawLines(
                gl,
                modelViewProjection,
                mesh.getVertexNormalLinePositions()!,
                mesh.getVertexNormalLineColors()!,
                1.0,
                WebGLMeshRenderer.NORMAL_LINE_DEPTH_BIAS_NDC,
            );
        }

        if (quality.isTrianglesNormalsSet()) {
            if (mesh.getTriangleNormalLinePositions() === null || mesh.getTriangleNormalLineColors() === null) {
                mesh.setTriangleNormalLinePositions(
                    MeshNormalLines.buildTriangleNormalLines(
                        mesh.getPositions(),
                        mesh.getFrontVertexCount(),
                        mesh.getCharacteristicSize(),
                    ),
                );
                mesh.setTriangleNormalLineColors(
                    MeshNormalLines.buildUniformColors(
                        mesh.getTriangleNormalLinePositions()!.length / 3,
                        MeshNormalLines.TRIANGLE_NORMAL_COLOR,
                    ),
                );
            }
            await WebGLLineRenderer.drawLines(
                gl,
                modelViewProjection,
                mesh.getTriangleNormalLinePositions()!,
                mesh.getTriangleNormalLineColors()!,
                1.0,
                WebGLMeshRenderer.NORMAL_LINE_DEPTH_BIAS_NDC,
            );
        }
    }
}
