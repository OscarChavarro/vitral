import {
    ArrayList,
    DoomMapThingCategory,
    DoomMapThingPainter,
    FixedPointDefs,
    type Vector2Di,
    type Camera,
    type DoomMap,
    type DoomMapThing,
    type DoomPlayerMotion,
} from "@vitral/base";
import { WebGLDoomMapThingRenderer } from "./WebGLDoomMapThingRenderer.js";

/**
Port of `vsdk.toolkit.render.jogl.Jogl4DoomMapThingViewerRenderer`, the WebGL member of the family of the
`DoomMapThingViewerRenderer`s (`Jogl4DoomMapThingViewerRenderer`, `OpenGL4DoomMapThingViewerRenderer`,
`OpenGL1DoomMapThingViewerRenderer`).

The things of a map of the Doom engine in the scene of the map that a `DoomMapViewer` shows: the blocks of
`DoomMapThingPainter`, drawn with `WebGLDoomMapThingRenderer`, standing on the floor of the sector of each thing and
facing its angle. It draws the things that are selected (all of them, one of them or none) and, when it is given one,
the player that walks on the map: a yellow arrow three times as long as the arrow of a start of a player, where the
player is and facing where it looks. A host that shows the scene from above (the free camera) draws them over it,
clearing the depth buffer first so that the walls and the ceilings do not hide them; at the eyes of the player they
are in the scene, behind the walls that are in front of them.
*/
export class WebGLDoomMapThingViewerRenderer {
    /** The length of the arrow of the player, in map units */
    public static readonly PLAYER_SIZE = 192.0;
    /** The length of the block of a thing, in map units */
    public static readonly THING_SIZE = 64.0;

    private readonly playerPainter = new DoomMapThingPainter(WebGLDoomMapThingViewerRenderer.PLAYER_SIZE);
    private readonly thingPainter = new DoomMapThingPainter(WebGLDoomMapThingViewerRenderer.THING_SIZE);
    private things = new ArrayList<DoomMapThing>();
    /** The height of the floor under each thing */
    private floors: number[] = [];
    /** The indexes of the selected things, in the order of the map */
    private selected: number[] = [];

    /** Takes the things of a map, none of them selected */
    public setMap(map: DoomMap, inThings: ArrayList<DoomMapThing>): void {
        this.things = inThings;
        this.floors = [];
        for (let i = 0; i < inThings.size(); i++) {
            this.floors.push(WebGLDoomMapThingViewerRenderer.floorHeightAt(map, inThings.get(i).getPosition()));
        }
        this.selected = [];
    }

    /** The height of the floor of the sector where a point of a map is */
    public static floorHeightAt(map: DoomMap, point: Vector2Di): number {
        const sector = map.getLeafSector(map.leafAt(point));
        if (sector < 0 || sector >= map.getSectors().size()) {
            return 0;
        }
        return map.getSectors().get(sector).getFloorHeight();
    }

    public selectAllThings(): void {
        this.selected = [];
        for (let i = 0; i < this.things.size(); i++) {
            this.selected.push(i);
        }
    }

    /** Selects only a thing, by its index among the things of the map; an index out of them selects none */
    public selectThing(index: number): void {
        this.selected = index >= 0 && index < this.things.size() ? [index] : [];
    }

    public unselectAllThings(): void {
        this.selected = [];
    }

    public getSelectedThingCount(): number {
        return this.selected.length;
    }

    /**
    Draws the selected things and the player, if any.
    @param player the player that walks on the map, or null to draw no arrow for it
    @param overTheScene whether the depth buffer is cleared first, so that what was drawn before does not hide them
    */
    public async draw(
        gl: WebGL2RenderingContext,
        camera: Camera,
        player: DoomPlayerMotion | null,
        overTheScene: boolean,
    ): Promise<void> {
        if (this.selected.length === 0 && player === null) {
            return;
        }
        if (overTheScene) {
            gl.clear(gl.DEPTH_BUFFER_BIT);
        }
        for (const index of this.selected) {
            const thing = this.things.get(index);
            await WebGLDoomMapThingRenderer.draw(
                gl,
                camera,
                this.thingPainter,
                thing.getThingType().getCategory(),
                thing.getPosition().x(),
                thing.getPosition().y(),
                this.floors[index]!,
                (thing.getAngle() * Math.PI) / 180.0,
            );
        }
        if (player !== null) {
            const body = player.getBody();
            const unit = FixedPointDefs.FRACUNIT;
            // A turn is 2^32 units of angle_t
            const angle = (body.getAngle() * 2.0 * Math.PI) / 4294967296.0;
            await WebGLDoomMapThingRenderer.draw(
                gl,
                camera,
                this.playerPainter,
                DoomMapThingCategory.PLAYER_START,
                body.getX() / unit,
                body.getY() / unit,
                body.getZ() / unit,
                angle,
            );
        }
    }

    /** Releases the GPU objects of the blocks. PRE: the context that drew them is the given one. */
    public dispose(gl: WebGL2RenderingContext): void {
        WebGLDoomMapThingRenderer.release(gl);
    }
}
