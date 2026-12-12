package vsdk.toolkit.render.jogl;

// Java classes
import java.util.ArrayList;

// JOGL classes
import com.jogamp.opengl.GL4;

// VSDK classes
import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.environment.camera.Camera;
import vsdk.toolkit.environment.geometry.doom.DoomMapThingCategory;
import vsdk.toolkit.environment.light.Light;
import vsdk.toolkit.environment.light.PointLight;
import vsdk.toolkit.render.doom.DoomMapThingPainter;
import vsdk.toolkit.render.jogl.volume.polyhedralBoundedSolid.Jogl4PolyhedralBoundedSolidRenderer;

/**
The JOGL 4 member of the family of the `DoomMapThingRenderer`s (`Jogl4DoomMapThingRenderer`,
`Jogl2DoomMapThingRenderer`, `WebGLDoomMapThingRenderer`, `OpenGL4DoomMapThingRenderer`,
`OpenGL1DoomMapThingRenderer`).

Draws a thing of a map of the Doom engine in the scene of the map: the block that `DoomMapThingPainter` makes for its
category, turned to its angle and standing at its place, with `Jogl4PolyhedralBoundedSolidRenderer`. A white light
over the block and to the south west of it, where the free camera looks from, lights the top and the sides that face
the camera; the others are darker. It draws with the depth buffer as it is: whoever calls it clears it first to draw
the block over what was drawn before.
*/
public final class Jogl4DoomMapThingRenderer
{
    private Jogl4DoomMapThingRenderer()
    {
    }

    /**
    Draws the block of a category at a place, facing an angle. PRE: an OpenGL 4 context is current.
    @param painter the blocks, of the size to draw
    @param category the category of the thing
    @param x where the thing is, in map units
    @param y where the thing is, in map units
    @param z the height of the floor under the thing, in map units
    @param angle the angle the thing faces, in radians counterclockwise from +X
    */
    public static void draw(GL4 gl, Camera camera, DoomMapThingPainter painter, DoomMapThingCategory category,
                            double x, double y, double z, double angle)
    {
        ArrayList<Light> lights = new ArrayList<Light>();

        lights.add(new PointLight(DoomMapThingPainter.getLightPosition(x, y, z), new ColorRgb(1.0, 1.0, 1.0)));
        Jogl4PolyhedralBoundedSolidRenderer.draw(gl, painter.getSolid(category), camera, lights,
            DoomMapThingPainter.getMaterial(category), painter.getQuality(),
            DoomMapThingPainter.getModelMatrix(x, y, z, angle));
    }

    /**
    Releases the GPU objects of the blocks. PRE: the OpenGL context that drew them is current.
    */
    public static void release(GL4 gl)
    {
        Jogl4PolyhedralBoundedSolidRenderer.release(gl);
    }
}
