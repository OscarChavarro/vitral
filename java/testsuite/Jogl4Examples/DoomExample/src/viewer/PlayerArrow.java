package viewer;

import java.util.ArrayList;

import com.jogamp.opengl.GL4;

import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.common.linealAlgebra.Matrix4x4d;
import vsdk.toolkit.common.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.camera.Camera;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolid;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolidEulerConstructions;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolidEulerOperators;
import vsdk.toolkit.environment.light.Light;
import vsdk.toolkit.environment.light.PointLight;
import vsdk.toolkit.environment.material.RendererConfiguration;
import vsdk.toolkit.environment.material.SimpleMaterial;
import vsdk.toolkit.numericalAnalysis.fixedPointArithmetic.FixedPointDefs;
import vsdk.toolkit.physics.doom.DoomBody;
import vsdk.toolkit.physics.doom.DoomPlayerMotion;
import vsdk.toolkit.render.jogl.volume.polyhedralBoundedSolid.Jogl4PolyhedralBoundedSolidRenderer;

/**
A yellow block in the shape of an arrow that shows where the player is and where it looks, for the free camera
over the map. The block is a polygon of seven vertices made with the Euler operators of VITRAL (`mvfs`, `smev`,
`smef`, [MANT1988] 12.2) and extruded with a translational sweep of its face ([MANT1988] 12.3.1). It points to +X
from the origin, at the middle of its shaft, and its base is on the plane z = 0; drawn, it is moved to the feet of
the player and turned to the angle the player faces.
*/
public class PlayerArrow
{
    /// The length of the arrow, from its tail to its tip, in map units
    private static final double LENGTH = 192.0;
    /// The width of the shaft of the arrow
    private static final double SHAFT_WIDTH = 48.0;
    /// The width of the head of the arrow, at its base
    private static final double HEAD_WIDTH = 128.0;
    /// The length of the head of the arrow
    private static final double HEAD_LENGTH = 80.0;
    /// The height of the block
    private static final double THICKNESS = 32.0;
    /// The height of the base of the block over the feet of the player, so that it does not cut the floor
    private static final double LIFT = 2.0;
    /// The light is this far west of the arrow, twice as far south and four times as far up, in map units
    private static final double LIGHT_DISTANCE = 100.0;

    private final PolyhedralBoundedSolid solid;
    private final SimpleMaterial material;
    private final RendererConfiguration quality;

    public PlayerArrow()
    {
        solid = createSolid();
        material = createMaterial();
        quality = createQuality();
    }

    /**
    The outline of the arrow, counterclockwise seen from +Z, is a lamina of one face (vertex 1 with `mvfs`, the next
    ones with `smev` and the face closed with `smef`), whose face 1 is swept up to make the block
    */
    private static PolyhedralBoundedSolid createSolid()
    {
        final double tail = -LENGTH / 2.0;
        final double tip = LENGTH / 2.0;
        final double headBase = tip - HEAD_LENGTH;
        ArrayList<Vector3Dd> outline = new ArrayList<Vector3Dd>();

        outline.add(new Vector3Dd(tail, -SHAFT_WIDTH / 2.0, 0.0));
        outline.add(new Vector3Dd(headBase, -SHAFT_WIDTH / 2.0, 0.0));
        outline.add(new Vector3Dd(headBase, -HEAD_WIDTH / 2.0, 0.0));
        outline.add(new Vector3Dd(tip, 0.0, 0.0));
        outline.add(new Vector3Dd(headBase, HEAD_WIDTH / 2.0, 0.0));
        outline.add(new Vector3Dd(headBase, SHAFT_WIDTH / 2.0, 0.0));
        outline.add(new Vector3Dd(tail, SHAFT_WIDTH / 2.0, 0.0));

        final int count = outline.size();
        PolyhedralBoundedSolid arrow = new PolyhedralBoundedSolid();

        PolyhedralBoundedSolidEulerOperators.mvfs(arrow, outline.get(0), 1, 1);
        for ( int i = 1; i < count; i++ ) {
            PolyhedralBoundedSolidEulerOperators.smev(arrow, 1, i, i + 1, outline.get(i));
        }
        PolyhedralBoundedSolidEulerOperators.smef(arrow, 1, count, 1, 2);

        Matrix4x4d sweep = new Matrix4x4d();
        sweep = sweep.translation(0.0, 0.0, THICKNESS);
        PolyhedralBoundedSolidEulerConstructions.translationalSweepExtrudeFacePlanar(arrow, arrow.findFace(1), sweep);
        return arrow;
    }

    /**
    Yellow: dark where the light does not reach, bright where it does
    */
    private static SimpleMaterial createMaterial()
    {
        final ColorRgb yellow = new ColorRgb(1.0, 0.85, 0.0);

        return new SimpleMaterial("playerArrow", new ColorRgb(0.45, 0.38, 0.0), yellow, new ColorRgb(0.0, 0.0, 0.0),
            false, 0.0, 0.0, 1.0, 1.0);
    }

    /**
    Flat faces, each with one color, so that the top and the sides of the block look different
    */
    private static RendererConfiguration createQuality()
    {
        RendererConfiguration arrowQuality = new RendererConfiguration();

        arrowQuality.setShadingType(RendererConfiguration.SHADING_TYPE_FLAT);
        arrowQuality.setSurfaces(true);
        arrowQuality.setWires(false);
        arrowQuality.setTexture(false);
        return arrowQuality;
    }

    /**
    Draws the arrow at the feet of the player, facing its angle, over what was drawn before: the depth buffer is
    cleared first, so that the walls and the ceilings do not hide it. PRE: an OpenGL 4 context is current.

    The model matrix turns the arrow to the angle of the player (a turn is 2^32 units of `angle_t`) and moves it to
    its feet. A white light over the arrow and to the south west of it, where the free camera looks from, lights the
    top and the sides that face the camera; the others are darker
    */
    public void draw(GL4 gl, Camera camera, DoomPlayerMotion player)
    {
        final DoomBody body = player.getBody();
        final double unit = (double)FixedPointDefs.FRACUNIT;
        // angle_t is unsigned
        final double angle = (double)(body.getAngle() & 0xFFFFFFFFL) * 2.0 * Math.acos(-1.0) / 4294967296.0;
        Matrix4x4d translation = new Matrix4x4d();
        Matrix4x4d rotation = new Matrix4x4d();

        translation = translation.translation(body.getX() / unit, body.getY() / unit, body.getZ() / unit + LIFT);
        rotation = rotation.axisRotation(angle, 0.0, 0.0, 1.0);
        PointLight light = new PointLight(new Vector3Dd(body.getX() / unit - LIGHT_DISTANCE,
            body.getY() / unit - 2.0 * LIGHT_DISTANCE, body.getZ() / unit + 4.0 * LIGHT_DISTANCE),
            new ColorRgb(1.0, 1.0, 1.0));
        ArrayList<Light> lights = new ArrayList<Light>();

        lights.add(light);
        gl.glClear(GL4.GL_DEPTH_BUFFER_BIT);
        Jogl4PolyhedralBoundedSolidRenderer.draw(gl, solid, camera, lights, material, quality,
            translation.multiply(rotation));
    }

    /**
    Releases the GPU objects of the solids. PRE: the OpenGL context that drew them is current.
    */
    public void dispose(GL4 gl)
    {
        Jogl4PolyhedralBoundedSolidRenderer.release(gl);
    }
}
