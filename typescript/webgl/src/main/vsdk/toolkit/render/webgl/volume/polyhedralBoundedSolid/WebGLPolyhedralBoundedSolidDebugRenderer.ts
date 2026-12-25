import {
    Camera,
    ColorRgb,
    Gizmo3DDrawList,
    Matrix4x4d,
    PolyhedralBoundedSolidDebugPainter,
    RendererConfiguration,
    SimpleMaterial,
    Vector3Dd,
    type PolyhedralBoundedSolid,
} from "@vitral/base";
import { WebGLLineRenderer } from "../../WebGLLineRenderer.js";
import { WebGLRendererConfigurationShaderSelector } from "../../WebGLRendererConfigurationShaderSelector.js";
import { WebGLSimpleMaterialRenderer } from "../../WebGLSimpleMaterialRenderer.js";
import { WebGLPolyhedralBoundedSolidRenderer } from "./WebGLPolyhedralBoundedSolidRenderer.js";

/**
Port of
`vsdk.toolkit.render.jogl.polyhedralBoundedSolid.Jogl4PolyhedralBoundedSolidDebugRenderer`.

Draws the debug presentations of a `PolyhedralBoundedSolid` with the WebGL2
pipeline: the lines and points built by `PolyhedralBoundedSolidDebugPainter`
(drawn with `WebGLLineRenderer.drawLineList`), and the surface of one face.

The runtime boundaries are the ones `WebGLPolyhedralBoundedSolidRenderer`
records: asynchronous drawing because a shader source arrives over `fetch`,
and the active material read for the context being drawn into.
*/
export class WebGLPolyhedralBoundedSolidDebugRenderer {
    private constructor() {}

    /**
    Draws the overlays asked for by a configuration (see
    `PolyhedralBoundedSolidDebugPainter.paint`).
    */
    public static async drawDebugOverlays(
        gl: WebGL2RenderingContext | null,
        solid: PolyhedralBoundedSolid | null,
        _camera: Camera | null,
        quality: RendererConfiguration | null,
        modelViewProjection: Matrix4x4d | null,
    ): Promise<void> {
        if (gl === null || solid === null || quality === null || modelViewProjection === null) {
            return;
        }
        const list = new Gizmo3DDrawList();

        PolyhedralBoundedSolidDebugPainter.paint(list, solid, quality);
        await WebGLLineRenderer.drawLineList(gl, modelViewProjection, list);
    }

    /**
    Draws the half edges of a face, or of all of them (see
    `PolyhedralBoundedSolidDebugPainter.paintFaceBoundaries`).
    */
    public static async drawDebugFaceBoundary(
        gl: WebGL2RenderingContext | null,
        solid: PolyhedralBoundedSolid | null,
        faceIndex: number,
        modelViewProjection: Matrix4x4d | null,
    ): Promise<void> {
        if (gl === null || solid === null || modelViewProjection === null) {
            return;
        }
        const list = new Gizmo3DDrawList();

        PolyhedralBoundedSolidDebugPainter.paintFaceBoundaries(list, solid, faceIndex);
        await WebGLLineRenderer.drawLineList(gl, modelViewProjection, list);
    }

    public static async drawDebugFace(
        gl: WebGL2RenderingContext | null,
        solid: PolyhedralBoundedSolid | null,
        faceIndex: number,
        modelMatrix: Matrix4x4d | null,
        modelViewProjection: Matrix4x4d | null,
        camera: Camera | null,
    ): Promise<void> {
        if (gl === null || solid === null || faceIndex < 0 || modelMatrix === null || modelViewProjection === null) {
            return;
        }

        await WebGLPolyhedralBoundedSolidRenderer.ensureInitialized(gl);

        const modelViewITLocal: Matrix4x4d = modelMatrix.invert().transpose();
        const material: SimpleMaterial = WebGLSimpleMaterialRenderer.getActiveMaterial(gl)
            .withDiffuse(new ColorRgb(1.0, 0.0, 0.0))
            .withAmbient(new ColorRgb(1.0, 0.0, 0.0))
            .withSpecular(new ColorRgb(0.0, 0.0, 0.0));

        const mesh: WebGLPolyhedralBoundedSolidRenderer.MeshData = WebGLPolyhedralBoundedSolidRenderer.buildFaceMesh(
            solid,
            faceIndex,
        );
        if (mesh.getVertexCount() === 0) {
            return;
        }

        const quality = new RendererConfiguration();
        quality.setTexture(false);
        quality.setUseVertexColors(false);
        quality.setShadingType(RendererConfiguration.SHADING_TYPE_NOLIGHT);

        const programId: WebGLProgram = await WebGLRendererConfigurationShaderSelector.selectSurfaceShaderProgram(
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
            null,
            quality,
            camera !== null ? camera.getPosition() : new Vector3Dd(0, 0, 0),
        );
        await WebGLPolyhedralBoundedSolidRenderer.renderMesh(gl, mesh, gl.TRIANGLES);
        WebGLRendererConfigurationShaderSelector.deactivateShader(gl);
    }

    /**
    Draws the edges classified as seen from a camera (see
    `PolyhedralBoundedSolidDebugPainter.paintEdgeVisibility`).
    */
    public static async drawDebugEdges(
        gl: WebGL2RenderingContext | null,
        solid: PolyhedralBoundedSolid | null,
        camera: Camera | null,
        edgeIndex: number,
        modelViewProjection: Matrix4x4d | null,
    ): Promise<void> {
        if (gl === null || solid === null || modelViewProjection === null) {
            return;
        }
        const list = new Gizmo3DDrawList();

        PolyhedralBoundedSolidDebugPainter.paintEdgeVisibility(list, solid, camera, edgeIndex);
        await WebGLLineRenderer.drawLineList(gl, modelViewProjection, list);
    }
}
