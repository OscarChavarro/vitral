package vsdk.toolkit.render.jogl;

// JOGL classes
import com.jogamp.opengl.GL2;

// VSDK classes
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.camera.Camera;
import vsdk.toolkit.environment.geometry.doom.DoomMapThingCategory;
import vsdk.toolkit.render.doom.DoomMapThingPainter;
import vsdk.toolkit.render.jogl.volume.polyhedralBoundedSolid.Jogl2PolyhedralBoundedSolidRenderer;

/**
The JOGL 2 (fixed pipeline) member of the family of the `DoomMapThingRenderer`s (`Jogl4DoomMapThingRenderer`,
`Jogl2DoomMapThingRenderer`, `WebGLDoomMapThingRenderer`, `OpenGL4DoomMapThingRenderer`,
`OpenGL1DoomMapThingRenderer`).

Draws a thing of a map of the Doom engine in the scene of the map: the block that `DoomMapThingPainter` makes for its
category, turned to its angle and standing at its place, with `Jogl2PolyhedralBoundedSolidRenderer`. A white light
over the block and to the south west of it, where the free camera looks from, lights the top and the sides that face
the camera; the others are darker. It draws with the depth buffer as it is: whoever calls it clears it first to draw
the block over what was drawn before. The fixed pipeline takes the light, the material and the model matrix from
its state: the light is placed in the coordinates of the map (under the view of the camera, which the caller has
loaded with `Jogl2CameraRenderer`), and the state is restored after the block.
*/
public final class Jogl2DoomMapThingRenderer extends Jogl2Renderer
{
    private Jogl2DoomMapThingRenderer()
    {
    }

    /**
    Draws the block of a category at a place, facing an angle. PRE: the projection and the view of the camera are
    the current matrices of the OpenGL 2 context.
    @param painter the blocks, of the size to draw
    @param category the category of the thing
    @param x where the thing is, in map units
    @param y where the thing is, in map units
    @param z the height of the floor under the thing, in map units
    @param angle the angle the thing faces, in radians counterclockwise from +X
    */
    public static void draw(GL2 gl, Camera camera, DoomMapThingPainter painter, DoomMapThingCategory category,
                            double x, double y, double z, double angle)
    {
        final Vector3Dd light = DoomMapThingPainter.getLightPosition(x, y, z);
        final float[] position = {(float)light.x(), (float)light.y(), (float)light.z(), 1.0f};
        final float[] black = {0.0f, 0.0f, 0.0f, 1.0f};
        final float[] white = {1.0f, 1.0f, 1.0f, 1.0f};

        gl.glPushAttrib(GL2.GL_ENABLE_BIT | GL2.GL_LIGHTING_BIT);
        gl.glEnable(GL2.GL_LIGHTING);
        gl.glLightModelfv(GL2.GL_LIGHT_MODEL_AMBIENT, black, 0);
        for ( int i = 1; i < 8; i++ ) {
            gl.glDisable(GL2.GL_LIGHT0 + i);
        }
        gl.glEnable(GL2.GL_LIGHT0);
        gl.glMatrixMode(GL2.GL_MODELVIEW);
        gl.glLightfv(GL2.GL_LIGHT0, GL2.GL_POSITION, position, 0);
        gl.glLightfv(GL2.GL_LIGHT0, GL2.GL_AMBIENT, black, 0);
        gl.glLightfv(GL2.GL_LIGHT0, GL2.GL_DIFFUSE, white, 0);
        gl.glLightfv(GL2.GL_LIGHT0, GL2.GL_SPECULAR, black, 0);
        Jogl2SimpleMaterialRenderer.activate(gl, DoomMapThingPainter.getMaterial(category));
        gl.glPushMatrix();
        Jogl2MatrixRenderer.activate(gl, DoomMapThingPainter.getModelMatrix(x, y, z, angle));
        Jogl2PolyhedralBoundedSolidRenderer.draw(gl, painter.getSolid(category), camera, painter.getQuality());
        gl.glPopMatrix();
        gl.glPopAttrib();
    }
}
