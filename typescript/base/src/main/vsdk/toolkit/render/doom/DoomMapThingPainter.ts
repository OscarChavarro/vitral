import { ArrayList } from "../../../../java/util/ArrayList.js";
import { ColorRgb } from "../../common/color/ColorRgb.js";
import { Matrix4x4d } from "../../common/linealAlgebra/Matrix4x4d.js";
import { Vector3Dd } from "../../common/linealAlgebra/Vector3Dd.js";
import { DoomMapThingCategory } from "../../environment/geometry/doom/DoomMapThingCategory.js";
import { PolyhedralBoundedSolid } from "../../environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.js";
import { PolyhedralBoundedSolidEulerConstructions } from "../../environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidEulerConstructions.js";
import { PolyhedralBoundedSolidEulerOperators } from "../../environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidEulerOperators.js";
import { RendererConfiguration } from "../../environment/material/RendererConfiguration.js";
import { SimpleMaterial } from "../../environment/material/SimpleMaterial.js";
import { DoomMapThingShape } from "./DoomMapThingShape.js";

/**
Port of `vsdk.toolkit.render.doom.DoomMapThingPainter`.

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

The backends that draw the blocks are the `DoomMapThingRenderer`s of each adapter (`WebGLDoomMapThingRenderer`...),
with the polyhedral bounded solid renderer of the adapter.
*/
export class DoomMapThingPainter {
    /** The height of the base of a block over the floor, so that it does not cut it */
    public static readonly LIFT = 2.0;
    /** The light is this far west of a block, twice as far south and four times as far up, in map units */
    public static readonly LIGHT_DISTANCE = 100.0;

    private readonly size: number;
    private readonly solids = new Map<DoomMapThingShape, PolyhedralBoundedSolid>();
    private readonly quality: RendererConfiguration;

    /**
    @param inSize the length of the blocks, from the tail to the tip of an arrow, in map units
    */
    public constructor(inSize: number) {
        this.size = inSize;
        this.quality = DoomMapThingPainter.createQuality();
    }

    public getSize(): number {
        return this.size;
    }

    /** The height of the blocks: a sixth of their length */
    public getThickness(): number {
        return this.size / 6.0;
    }

    /** The block of a shape, or of the things of a category, made the first time it is asked for */
    public getSolid(shapeOrCategory: DoomMapThingShape | DoomMapThingCategory): PolyhedralBoundedSolid {
        const shape = DoomMapThingPainter.isShape(shapeOrCategory)
            ? shapeOrCategory
            : DoomMapThingPainter.getShape(shapeOrCategory);
        let solid = this.solids.get(shape);
        if (solid === undefined) {
            solid = DoomMapThingPainter.createSolid(
                DoomMapThingPainter.createOutline(shape, this.size),
                this.getThickness(),
            );
            this.solids.set(shape, solid);
        }
        return solid;
    }

    private static isShape(value: DoomMapThingShape | DoomMapThingCategory): value is DoomMapThingShape {
        return Object.values(DoomMapThingShape).includes(value as DoomMapThingShape);
    }

    /** Flat faces, each with one color, so that the top and the sides of a block look different */
    public getQuality(): RendererConfiguration {
        return this.quality;
    }

    private static createQuality(): RendererConfiguration {
        const blockQuality = new RendererConfiguration();
        blockQuality.setShadingType(RendererConfiguration.SHADING_TYPE_FLAT);
        blockQuality.setSurfaces(true);
        blockQuality.setWires(false);
        blockQuality.setTexture(false);
        return blockQuality;
    }

    public static getShape(category: DoomMapThingCategory): DoomMapThingShape {
        switch (category) {
            case DoomMapThingCategory.PLAYER_START:
            case DoomMapThingCategory.DEATHMATCH_START:
            case DoomMapThingCategory.MONSTER:
                return DoomMapThingShape.ARROW;
            case DoomMapThingCategory.TELEPORT_DESTINATION:
                return DoomMapThingShape.STAR;
            case DoomMapThingCategory.HEALTH:
            case DoomMapThingCategory.POWER_UP:
                return DoomMapThingShape.CROSS;
            case DoomMapThingCategory.ARMOR:
            case DoomMapThingCategory.KEY:
                return DoomMapThingShape.DIAMOND;
            case DoomMapThingCategory.WEAPON:
            case DoomMapThingCategory.AMMUNITION:
                return DoomMapThingShape.SQUARE;
            case DoomMapThingCategory.OBSTACLE:
            case DoomMapThingCategory.DECORATION:
                return DoomMapThingShape.OCTAGON;
            default:
                return DoomMapThingShape.TRIANGLE;
        }
    }

    public static getColor(category: DoomMapThingCategory): ColorRgb {
        switch (category) {
            case DoomMapThingCategory.PLAYER_START:
                return new ColorRgb(1.0, 0.85, 0.0);
            case DoomMapThingCategory.DEATHMATCH_START:
                return new ColorRgb(1.0, 0.5, 0.0);
            case DoomMapThingCategory.MONSTER:
                return new ColorRgb(0.9, 0.05, 0.05);
            case DoomMapThingCategory.TELEPORT_DESTINATION:
                return new ColorRgb(0.0, 0.85, 1.0);
            case DoomMapThingCategory.HEALTH:
                return new ColorRgb(0.1, 0.85, 0.2);
            case DoomMapThingCategory.POWER_UP:
                return new ColorRgb(0.85, 0.2, 0.9);
            case DoomMapThingCategory.ARMOR:
                return new ColorRgb(0.2, 0.4, 1.0);
            case DoomMapThingCategory.KEY:
                return new ColorRgb(1.0, 1.0, 1.0);
            case DoomMapThingCategory.WEAPON:
                return new ColorRgb(0.7, 0.7, 0.75);
            case DoomMapThingCategory.AMMUNITION:
                return new ColorRgb(0.6, 0.4, 0.2);
            case DoomMapThingCategory.OBSTACLE:
                return new ColorRgb(0.55, 0.55, 0.55);
            case DoomMapThingCategory.DECORATION:
                return new ColorRgb(0.3, 0.2, 0.15);
            case DoomMapThingCategory.GAME_CONTROL:
                return new ColorRgb(0.55, 0.3, 1.0);
            default:
                return new ColorRgb(0.9, 0.9, 0.9);
        }
    }

    /** The color of a category: dark where the light does not reach, bright where it does */
    public static getMaterial(category: DoomMapThingCategory): SimpleMaterial {
        const color = DoomMapThingPainter.getColor(category);
        const dark = color.multiply(0.45);
        return new SimpleMaterial(
            "doomMapThing" + category,
            dark,
            color,
            new ColorRgb(0.0, 0.0, 0.0),
            false,
            0.0,
            0.0,
            1.0,
            1.0,
        );
    }

    /** The outline of a shape, counterclockwise seen from +Z, centered at the origin and pointing to +X, `size` long */
    public static createOutline(shape: DoomMapThingShape, size: number): ArrayList<Vector3Dd> {
        const half = size / 2.0;
        const outline = new ArrayList<Vector3Dd>();
        switch (shape) {
            case DoomMapThingShape.ARROW: {
                // The shaft is a quarter of the length wide, the head two thirds wide and five twelfths long
                const shaft = size / 8.0;
                const head = size / 3.0;
                const headBase = half - (5.0 * size) / 12.0;
                outline.add(new Vector3Dd(-half, -shaft, 0.0));
                outline.add(new Vector3Dd(headBase, -shaft, 0.0));
                outline.add(new Vector3Dd(headBase, -head, 0.0));
                outline.add(new Vector3Dd(half, 0.0, 0.0));
                outline.add(new Vector3Dd(headBase, head, 0.0));
                outline.add(new Vector3Dd(headBase, shaft, 0.0));
                outline.add(new Vector3Dd(-half, shaft, 0.0));
                break;
            }
            case DoomMapThingShape.STAR:
                // Two triangles: the inner corners are at the radius over the square root of three
                DoomMapThingPainter.addPolygon(outline, 12, half, half / Math.sqrt(3.0), 0.0);
                break;
            case DoomMapThingShape.CROSS: {
                const arm = size / 6.0;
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
            }
            case DoomMapThingShape.DIAMOND:
                outline.add(new Vector3Dd(half, 0.0, 0.0));
                outline.add(new Vector3Dd(0.0, 0.6 * half, 0.0));
                outline.add(new Vector3Dd(-half, 0.0, 0.0));
                outline.add(new Vector3Dd(0.0, -0.6 * half, 0.0));
                break;
            case DoomMapThingShape.SQUARE:
                DoomMapThingPainter.addPolygon(outline, 4, half, half, Math.PI / 4.0);
                break;
            case DoomMapThingShape.OCTAGON:
                DoomMapThingPainter.addPolygon(outline, 8, half, half, Math.PI / 8.0);
                break;
            default:
                DoomMapThingPainter.addPolygon(outline, 3, half, half, 0.0);
                break;
        }
        return outline;
    }

    /**
    Adds the corners of a polygon centered at the origin, counterclockwise from the angle `first` (radians from +X),
    alternating the radius `outer` and the radius `inner`
    */
    private static addPolygon(
        outline: ArrayList<Vector3Dd>,
        corners: number,
        outer: number,
        inner: number,
        first: number,
    ): void {
        for (let i = 0; i < corners; i++) {
            const angle = first + (2.0 * Math.PI * i) / corners;
            const radius = i % 2 === 0 ? outer : inner;
            outline.add(new Vector3Dd(radius * Math.cos(angle), radius * Math.sin(angle), 0.0));
        }
    }

    /**
    The block of an outline: the outline, counterclockwise seen from +Z, is a lamina of one face (vertex 1 with
    `mvfs`, the next ones with `smev` and the face closed with `smef`), whose face 1 is swept up `thickness` units
    */
    public static createSolid(outline: ArrayList<Vector3Dd>, thickness: number): PolyhedralBoundedSolid {
        const count = outline.size();
        const block = new PolyhedralBoundedSolid();
        PolyhedralBoundedSolidEulerOperators.mvfs(block, outline.get(0), 1, 1);
        for (let i = 1; i < count; i++) {
            PolyhedralBoundedSolidEulerOperators.smev(block, 1, i, i + 1, outline.get(i));
        }
        PolyhedralBoundedSolidEulerOperators.smef(block, 1, count, 1, 2);
        const sweep = new Matrix4x4d().translation(0.0, 0.0, thickness);
        PolyhedralBoundedSolidEulerConstructions.translationalSweepExtrudeFacePlanar(block, block.findFace(1), sweep);
        return block;
    }

    /**
    The model matrix of a block: turned to an angle (radians counterclockwise from +X) and moved to a place, LIFT
    units over it
    */
    public static getModelMatrix(x: number, y: number, z: number, angle: number): Matrix4x4d {
        const translation = new Matrix4x4d().translation(x, y, z + DoomMapThingPainter.LIFT);
        const rotation = new Matrix4x4d().axisRotation(angle, 0.0, 0.0, 1.0);
        return translation.multiply(rotation);
    }

    /**
    Where the light of a block at a place is: over it and to the south west of it, where the free camera looks
    from, so that it lights the top and the sides that face the camera, and the others are darker
    */
    public static getLightPosition(x: number, y: number, z: number): Vector3Dd {
        const distance = DoomMapThingPainter.LIGHT_DISTANCE;
        return new Vector3Dd(x - distance, y - 2.0 * distance, z + 4.0 * distance);
    }
}
