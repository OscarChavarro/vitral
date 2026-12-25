import type { Camera } from "@vitral/base";
import { WebGLColoredPrimitiveRenderer } from "../../../render/webgl/WebGLColoredPrimitiveRenderer.js";

/** The selected triangles and their edges, in world coordinates: three and two vertices of x, y, z each. */
export interface ViewerSelectionPrimitives {
    getTriangles(): Float32Array;
    getEdges(): Float32Array;
}

/**
Draws the selection of a viewer (`Md2AssetViewer`, `MeshAssetViewer`) in two
passes around the model, which the renderer of the viewer draws between them
with an opacity of {@link SURFACE_OPACITY}:

- {@link drawUnderlay}, before the model: the triangles in red and their
  edges, which the translucent model lets through where it hides them. They
  write their depth, so the parts of the model behind the selection are not
  drawn over it; their fill is pushed back further than the polygon offset of
  the model, so the selected triangles of the model itself are still drawn,
  with their texture, over it.
- {@link draw}, after the model: the triangles in translucent red and their
  edges, where they are visible.

The selection has no depth bias of its own: the renderer of the model pushes
its surface back with a polygon offset, so the selected triangles,
which have the same vertices, pass a `LEQUAL` test where they are visible and
fail it where the model hides them. A bias in normalized device coordinates
would not do: with the near plane of the viewer (0.05) and the camera about
100 units away, 0.0002 of depth is about 20 units, which brought triangles
hidden by the model in front of it.
*/
export class WebGLViewerSelectionRenderer {
    /** The opacity of the surface of the model while an element is selected. */
    public static readonly SURFACE_OPACITY = 0.8;

    private static readonly FILL = [0.9, 0.05, 0.05, 0.35];
    private static readonly EDGE = [0.9, 0.0, 0.0, 1.0];
    private static readonly UNDERLAY_FILL = [1.0, 0.0, 0.0, 1.0];
    private static readonly UNDERLAY_POLYGON_OFFSET = 2.0;

    private constructor() {}

    public static async prepare(gl: WebGL2RenderingContext): Promise<void> {
        await WebGLColoredPrimitiveRenderer.prepare(gl);
    }

    /** The pass before the model, seen through it where the model hides the selection. */
    public static async drawUnderlay(
        gl: WebGL2RenderingContext,
        camera: Camera,
        geometry: ViewerSelectionPrimitives,
    ): Promise<void> {
        const self = WebGLViewerSelectionRenderer;
        gl.enable(gl.DEPTH_TEST);
        gl.depthFunc(gl.LESS);
        gl.depthMask(true);
        gl.disable(gl.CULL_FACE);
        gl.enable(gl.POLYGON_OFFSET_FILL);
        gl.polygonOffset(self.UNDERLAY_POLYGON_OFFSET, self.UNDERLAY_POLYGON_OFFSET);
        await self.drawTriangles(gl, camera, geometry, self.UNDERLAY_FILL, self.EDGE);
        gl.polygonOffset(0, 0);
        gl.disable(gl.POLYGON_OFFSET_FILL);
    }

    /** The pass after the model, where the selection is visible. */
    public static async draw(
        gl: WebGL2RenderingContext,
        camera: Camera,
        geometry: ViewerSelectionPrimitives,
    ): Promise<void> {
        const self = WebGLViewerSelectionRenderer;
        gl.enable(gl.BLEND);
        gl.blendFunc(gl.SRC_ALPHA, gl.ONE_MINUS_SRC_ALPHA);
        gl.disable(gl.CULL_FACE);
        gl.enable(gl.DEPTH_TEST);
        gl.depthFunc(gl.LEQUAL);
        gl.depthMask(false);
        await self.drawTriangles(gl, camera, geometry, self.FILL, self.EDGE);
        gl.depthFunc(gl.LESS);
        gl.depthMask(true);
        gl.blendFunc(gl.ONE, gl.ZERO);
        gl.disable(gl.BLEND);
    }

    /** Makes the surface drawn next translucent, with an opacity of {@link SURFACE_OPACITY}. */
    public static beginTranslucentSurface(gl: WebGL2RenderingContext): void {
        gl.enable(gl.BLEND);
        gl.blendColor(0, 0, 0, WebGLViewerSelectionRenderer.SURFACE_OPACITY);
        gl.blendFunc(gl.CONSTANT_ALPHA, gl.ONE_MINUS_CONSTANT_ALPHA);
    }

    public static endTranslucentSurface(gl: WebGL2RenderingContext): void {
        gl.blendFunc(gl.ONE, gl.ZERO);
        gl.disable(gl.BLEND);
    }

    private static async drawTriangles(
        gl: WebGL2RenderingContext,
        camera: Camera,
        geometry: ViewerSelectionPrimitives,
        fill: readonly number[],
        edge: readonly number[],
    ): Promise<void> {
        const self = WebGLViewerSelectionRenderer;
        const mvp = camera.calculateProjectionMatrix();
        await WebGLColoredPrimitiveRenderer.draw(
            gl,
            mvp,
            gl.TRIANGLES,
            geometry.getTriangles(),
            self.colors(geometry.getTriangles(), fill),
        );
        await WebGLColoredPrimitiveRenderer.draw(
            gl,
            mvp,
            gl.LINES,
            geometry.getEdges(),
            self.colors(geometry.getEdges(), edge),
        );
    }

    private static colors(positions: Float32Array, color: readonly number[]): Float32Array {
        const colors = new Float32Array((positions.length / 3) * 4);
        for (let i = 0; i < colors.length; i += 4) {
            colors.set(color, i);
        }
        return colors;
    }
}
