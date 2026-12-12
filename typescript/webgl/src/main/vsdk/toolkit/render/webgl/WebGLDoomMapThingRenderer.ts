import {
    ArrayList,
    ColorRgb,
    DoomMapThingPainter,
    PointLight,
    type Camera,
    type DoomMapThingCategory,
} from "@vitral/base";
import { WebGLPolyhedralBoundedSolidRenderer } from "./volume/polyhedralBoundedSolid/WebGLPolyhedralBoundedSolidRenderer.js";

/**
Port of `vsdk.toolkit.render.jogl.Jogl4DoomMapThingRenderer`, the WebGL member of the family of the
`DoomMapThingRenderer`s (`Jogl4DoomMapThingRenderer`, `Jogl2DoomMapThingRenderer`, `OpenGL4DoomMapThingRenderer`,
`OpenGL1DoomMapThingRenderer`).

Draws a thing of a map of the Doom engine in the scene of the map: the block that `DoomMapThingPainter` makes for its
category, turned to its angle and standing at its place, with `WebGLPolyhedralBoundedSolidRenderer`. A white light
over the block and to the south west of it, where the free camera looks from, lights the top and the sides that face
the camera; the others are darker. It draws with the depth buffer as it is: whoever calls it clears it first to draw
the block over what was drawn before.
*/
export class WebGLDoomMapThingRenderer {
    private constructor() {}

    /** Compiles the shader programs of the blocks before the first frame. */
    public static async prepare(gl: WebGL2RenderingContext): Promise<void> {
        await WebGLPolyhedralBoundedSolidRenderer.prepare(gl);
    }

    /**
    Draws the block of a category at a place, facing an angle.
    @param painter the blocks, of the size to draw
    @param category the category of the thing
    @param x where the thing is, in map units
    @param y where the thing is, in map units
    @param z the height of the floor under the thing, in map units
    @param angle the angle the thing faces, in radians counterclockwise from +X
    */
    public static async draw(
        gl: WebGL2RenderingContext,
        camera: Camera,
        painter: DoomMapThingPainter,
        category: DoomMapThingCategory,
        x: number,
        y: number,
        z: number,
        angle: number,
    ): Promise<void> {
        const lights = new ArrayList<PointLight>();
        lights.add(new PointLight(DoomMapThingPainter.getLightPosition(x, y, z), new ColorRgb(1.0, 1.0, 1.0)));
        await WebGLPolyhedralBoundedSolidRenderer.draw(
            gl,
            painter.getSolid(category),
            camera,
            lights,
            DoomMapThingPainter.getMaterial(category),
            painter.getQuality(),
            DoomMapThingPainter.getModelMatrix(x, y, z, angle),
        );
    }

    /** Releases the GPU objects of the blocks. PRE: the context that drew them is the given one. */
    public static release(gl: WebGL2RenderingContext): void {
        WebGLPolyhedralBoundedSolidRenderer.release(gl);
    }
}
