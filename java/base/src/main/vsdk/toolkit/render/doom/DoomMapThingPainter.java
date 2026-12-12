package vsdk.toolkit.render.doom;

// Java classes
import java.util.ArrayList;

// VSDK classes
import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.common.linealAlgebra.Matrix4x4d;
import vsdk.toolkit.common.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.doom.DoomMapThingCategory;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolid;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolidEulerConstructions;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolidEulerOperators;
import vsdk.toolkit.environment.material.RendererConfiguration;
import vsdk.toolkit.environment.material.SimpleMaterial;

/**
Presents the things of a map of the Doom engine (DoomMapThing) as blocks in the scene of the map: each category
(DoomMapThingCategory) has a shape (DoomMapThingShape) and a color. The starts of the players are yellow arrows, the
starts of the deathmatch orange arrows and the monsters red arrows, all pointing where the thing faces; the
destinations of the teleports are cyan stars of six points, the health green crosses and the power ups magenta
ones, the armors blue diamonds and the keys white ones, the weapons gray squares and the ammunition brown ones, the
obstacles gray octagons and the decorations dark ones, and the points of the game and the unknown things triangles.

Each block is a polygon made with the Euler operators of VITRAL (`mvfs`, `smev`, `smef`, [MANT1988] 12.2) and
extruded with a translational sweep of its face ([MANT1988] 12.3.1). It points to +X from the origin, at its middle,
its base is on the plane z = 0 and it is `size` long; drawn, it is turned to the angle of the thing and moved to its
place (getModelMatrix), a little over the floor so that it does not cut it. The block of each shape is made once.

The backends that draw the blocks are the `DoomMapThingRenderer`s of each adapter (`Jogl4DoomMapThingRenderer`,
`WebGLDoomMapThingRenderer`...), with the polyhedral bounded solid renderer of the adapter.
*/
public final class DoomMapThingPainter
{
    /// The height of the base of a block over the floor, so that it does not cut it
    public static final double LIFT = 2.0;
    /// The light is this far west of a block, twice as far south and four times as far up, in map units
    public static final double LIGHT_DISTANCE = 100.0;

    private final double size;
    private final PolyhedralBoundedSolid[] solids;
    private final RendererConfiguration quality;

    /**
    @param inSize the length of the blocks, from the tail to the tip of an arrow, in map units
    */
    public DoomMapThingPainter(double inSize)
    {
        size = inSize;
        solids = new PolyhedralBoundedSolid[DoomMapThingShape.values().length];
        quality = createQuality();
    }

    public double getSize()
    {
        return size;
    }

    /**
    The height of the blocks: a sixth of their length
    */
    public double getThickness()
    {
        return size / 6.0;
    }

    /**
    The block of a shape, made the first time it is asked for
    */
    public PolyhedralBoundedSolid getSolid(DoomMapThingShape shape)
    {
        final int index = shape.ordinal();
        if ( solids[index] == null ) {
            solids[index] = createSolid(createOutline(shape, size), getThickness());
        }
        return solids[index];
    }

    /**
    The block of the things of a category
    */
    public PolyhedralBoundedSolid getSolid(DoomMapThingCategory category)
    {
        return getSolid(getShape(category));
    }

    /**
    Flat faces, each with one color, so that the top and the sides of a block look different
    */
    public RendererConfiguration getQuality()
    {
        return quality;
    }

    private static RendererConfiguration createQuality()
    {
        RendererConfiguration blockQuality = new RendererConfiguration();

        blockQuality.setShadingType(RendererConfiguration.SHADING_TYPE_FLAT);
        blockQuality.setSurfaces(true);
        blockQuality.setWires(false);
        blockQuality.setTexture(false);
        return blockQuality;
    }

    public static DoomMapThingShape getShape(DoomMapThingCategory category)
    {
        switch ( category ) {
            case PLAYER_START:
            case DEATHMATCH_START:
            case MONSTER:
                return DoomMapThingShape.ARROW;
            case TELEPORT_DESTINATION:
                return DoomMapThingShape.STAR;
            case HEALTH:
            case POWER_UP:
                return DoomMapThingShape.CROSS;
            case ARMOR:
            case KEY:
                return DoomMapThingShape.DIAMOND;
            case WEAPON:
            case AMMUNITION:
                return DoomMapThingShape.SQUARE;
            case OBSTACLE:
            case DECORATION:
                return DoomMapThingShape.OCTAGON;
            default:
                return DoomMapThingShape.TRIANGLE;
        }
    }

    public static ColorRgb getColor(DoomMapThingCategory category)
    {
        switch ( category ) {
            case PLAYER_START:
                return new ColorRgb(1.0, 0.85, 0.0);
            case DEATHMATCH_START:
                return new ColorRgb(1.0, 0.5, 0.0);
            case MONSTER:
                return new ColorRgb(0.9, 0.05, 0.05);
            case TELEPORT_DESTINATION:
                return new ColorRgb(0.0, 0.85, 1.0);
            case HEALTH:
                return new ColorRgb(0.1, 0.85, 0.2);
            case POWER_UP:
                return new ColorRgb(0.85, 0.2, 0.9);
            case ARMOR:
                return new ColorRgb(0.2, 0.4, 1.0);
            case KEY:
                return new ColorRgb(1.0, 1.0, 1.0);
            case WEAPON:
                return new ColorRgb(0.7, 0.7, 0.75);
            case AMMUNITION:
                return new ColorRgb(0.6, 0.4, 0.2);
            case OBSTACLE:
                return new ColorRgb(0.55, 0.55, 0.55);
            case DECORATION:
                return new ColorRgb(0.3, 0.2, 0.15);
            case GAME_CONTROL:
                return new ColorRgb(0.55, 0.3, 1.0);
            default:
                return new ColorRgb(0.9, 0.9, 0.9);
        }
    }

    /**
    The color of a category: dark where the light does not reach, bright where it does
    */
    public static SimpleMaterial getMaterial(DoomMapThingCategory category)
    {
        final ColorRgb color = getColor(category);
        final ColorRgb dark = color.multiply(0.45);

        return new SimpleMaterial("doomMapThing" + category.name(), dark, color, new ColorRgb(0.0, 0.0, 0.0),
            false, 0.0, 0.0, 1.0, 1.0);
    }

    /**
    The outline of a shape, counterclockwise seen from +Z, centered at the origin and pointing to +X, `size` long
    */
    public static ArrayList<Vector3Dd> createOutline(DoomMapThingShape shape, double size)
    {
        final double half = size / 2.0;
        ArrayList<Vector3Dd> outline = new ArrayList<Vector3Dd>();

        switch ( shape ) {
            case ARROW:
                // The shaft is a quarter of the length wide, the head two thirds wide and five twelfths long
                final double shaft = size / 8.0;
                final double head = size / 3.0;
                final double headBase = half - 5.0 * size / 12.0;
                outline.add(new Vector3Dd(-half, -shaft, 0.0));
                outline.add(new Vector3Dd(headBase, -shaft, 0.0));
                outline.add(new Vector3Dd(headBase, -head, 0.0));
                outline.add(new Vector3Dd(half, 0.0, 0.0));
                outline.add(new Vector3Dd(headBase, head, 0.0));
                outline.add(new Vector3Dd(headBase, shaft, 0.0));
                outline.add(new Vector3Dd(-half, shaft, 0.0));
                break;
            case STAR:
                // Two triangles: the inner corners are at the radius over the square root of three
                addPolygon(outline, 12, half, half / Math.sqrt(3.0), 0.0);
                break;
            case CROSS:
                final double arm = size / 6.0;
                outline.add(new Vector3Dd(half, -arm, 0.0));
                outline.add(new Vector3Dd(half, arm, 0.0));
                outline.add(new Vector3Dd(arm, arm, 0.0));
                outline.add(new Vector3Dd(arm, half, 0.0));
                outline.add(new Vector3Dd(-arm, half, 0.0));
                outline.add(new Vector3Dd(-arm, arm, 0.0));
                outline.add(new Vector3Dd(-half, arm, 0.0));
                outline.add(new Vector3Dd(-half, -arm, 0.0));
                outline.add(new Vector3Dd(-arm, -arm, 0.0));
                outline.add(new Vector3Dd(-arm, -half, 0.0));
                outline.add(new Vector3Dd(arm, -half, 0.0));
                outline.add(new Vector3Dd(arm, -arm, 0.0));
                break;
            case DIAMOND:
                outline.add(new Vector3Dd(half, 0.0, 0.0));
                outline.add(new Vector3Dd(0.0, 0.6 * half, 0.0));
                outline.add(new Vector3Dd(-half, 0.0, 0.0));
                outline.add(new Vector3Dd(0.0, -0.6 * half, 0.0));
                break;
            case SQUARE:
                addPolygon(outline, 4, half, half, Math.PI / 4.0);
                break;
            case OCTAGON:
                addPolygon(outline, 8, half, half, Math.PI / 8.0);
                break;
            default:
                addPolygon(outline, 3, half, half, 0.0);
                break;
        }
        return outline;
    }

    /**
    Adds the corners of a polygon centered at the origin, counterclockwise from the angle `first` (radians from +X),
    alternating the radius `outer` and the radius `inner`
    */
    private static void addPolygon(ArrayList<Vector3Dd> outline, int corners, double outer, double inner,
                                   double first)
    {
        for ( int i = 0; i < corners; i++ ) {
            final double angle = first + 2.0 * Math.PI * i / corners;
            final double radius = (i % 2 == 0) ? outer : inner;
            outline.add(new Vector3Dd(radius * Math.cos(angle), radius * Math.sin(angle), 0.0));
        }
    }

    /**
    The block of an outline: the outline, counterclockwise seen from +Z, is a lamina of one face (vertex 1 with
    `mvfs`, the next ones with `smev` and the face closed with `smef`), whose face 1 is swept up `thickness` units
    */
    public static PolyhedralBoundedSolid createSolid(ArrayList<Vector3Dd> outline, double thickness)
    {
        final int count = outline.size();
        PolyhedralBoundedSolid block = new PolyhedralBoundedSolid();

        PolyhedralBoundedSolidEulerOperators.mvfs(block, outline.get(0), 1, 1);
        for ( int i = 1; i < count; i++ ) {
            PolyhedralBoundedSolidEulerOperators.smev(block, 1, i, i + 1, outline.get(i));
        }
        PolyhedralBoundedSolidEulerOperators.smef(block, 1, count, 1, 2);

        Matrix4x4d sweep = new Matrix4x4d();
        sweep = sweep.translation(0.0, 0.0, thickness);
        PolyhedralBoundedSolidEulerConstructions.translationalSweepExtrudeFacePlanar(block, block.findFace(1), sweep);
        return block;
    }

    /**
    The model matrix of a block: turned to an angle (radians counterclockwise from +X) and moved to a place, LIFT
    units over it
    */
    public static Matrix4x4d getModelMatrix(double x, double y, double z, double angle)
    {
        Matrix4x4d translation = new Matrix4x4d();
        Matrix4x4d rotation = new Matrix4x4d();

        translation = translation.translation(x, y, z + LIFT);
        rotation = rotation.axisRotation(angle, 0.0, 0.0, 1.0);
        return translation.multiply(rotation);
    }

    /**
    Where the light of a block at a place is: over it and to the south west of it, where the free camera looks
    from, so that it lights the top and the sides that face the camera, and the others are darker
    */
    public static Vector3Dd getLightPosition(double x, double y, double z)
    {
        return new Vector3Dd(x - LIGHT_DISTANCE, y - 2.0 * LIGHT_DISTANCE, z + 4.0 * LIGHT_DISTANCE);
    }
}

//===========================================================================
//= EOF                                                                     =
//===========================================================================
