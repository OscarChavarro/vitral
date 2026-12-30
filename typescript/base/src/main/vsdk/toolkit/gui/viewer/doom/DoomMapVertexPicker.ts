import { ArrayList } from "../../../../../java/util/ArrayList.js";
import { Vector3Dd } from "../../../mathCore/linealAlgebra/Vector3Dd.js";
import type { Camera } from "../../../environment/camera/Camera.js";
import type { DoomMapVertexColumn } from "../../../environment/geometry/doom/DoomMapVertexColumn.js";
import { DoomSurface } from "../../../environment/scene/doom/DoomSurface.js";
import { DoomMapVertexPick } from "./DoomMapVertexPick.js";

/**
Port of `vsdk.toolkit.gui.viewer.doom.DoomMapVertexPicker`.

The vertices of the 3D model of a map of the Doom engine, to find the one the user points to in a view of the map: the
ones that come from a vertex of its VERTEXES lump (DoomMapVertexColumn) and the ones that only the model has, which are
the corners of the polygons of the leaves of the BSP, cut by its partition lines, and the ends of the pieces of the
textures with holes.

pick has gravity: it gives the vertex whose pixel is the nearest to the pointer, up to GRAVITY pixels from it. A vertex
of the lump wins a tie, and a vertex of the model at less than SAME_PLACE map units of it in the plan is that vertex.
*/
export class DoomMapVertexPicker {
    /** The greatest distance from the pointer to the vertex it picks, in pixels */
    public static readonly GRAVITY = 24.0;
    /** The distance in the plan under which two vertices are the same, in map units */
    public static readonly SAME_PLACE = 0.5;

    private readonly columns: ArrayList<DoomMapVertexColumn>;
    private readonly modelVertices: ArrayList<DoomMapVertexPick>;

    /**
    @param inColumns the columns of all the vertices of the map
    */
    public constructor(inColumns: ArrayList<DoomMapVertexColumn>) {
        this.columns = inColumns;
        this.modelVertices = new ArrayList<DoomMapVertexPick>();
    }

    /**
    Adds the vertices of a surface of the map that only the model has.
    */
    public addSurface(surface: DoomSurface): void {
        const kind =
            surface.getKind() === DoomSurface.WALL ? DoomMapVertexPick.TEXTURE_VERTEX : DoomMapVertexPick.BSP_VERTEX;
        for (let i = 0; i < surface.getVertices().size(); i++) {
            const position = surface.getVertices().get(i);
            if (!this.isOfTheMap(position)) {
                this.modelVertices.add(new DoomMapVertexPick(kind, -1, position));
            }
        }
    }

    private isOfTheMap(position: Vector3Dd): boolean {
        const samePlace = DoomMapVertexPicker.SAME_PLACE;
        for (let i = 0; i < this.columns.size(); i++) {
            const dx = this.columns.get(i).getPosition().x() - position.x();
            const dy = this.columns.get(i).getPosition().y() - position.y();
            if (dx * dx + dy * dy < samePlace * samePlace) {
                return true;
            }
        }
        return false;
    }

    /**
    @param cameraRef the camera that shows the map
    @param x the pointer in the viewport of the camera, in pixels from its left
    @param y the pointer in the viewport of the camera, in pixels from its top
    @return the nearest vertex to the pointer, or null when none is near
    */
    /// BORROW: `cameraRef`: valid during the call
    public pick(cameraRef: Camera, x: number, y: number): DoomMapVertexPick | null {
        let picked: DoomMapVertexPick | null = null;
        let nearest = DoomMapVertexPicker.GRAVITY * DoomMapVertexPicker.GRAVITY;

        cameraRef.updateVectors();
        for (let i = 0; i < this.columns.size(); i++) {
            const column = this.columns.get(i);
            for (let j = column.getHeightCount() - 1; j >= 0; j--) {
                const position = new Vector3Dd(column.getPosition().x(), column.getPosition().y(), column.getHeight(j));
                const distance = DoomMapVertexPicker.squaredDistance(cameraRef, position, x, y);
                if (distance < nearest) {
                    nearest = distance;
                    picked = new DoomMapVertexPick(DoomMapVertexPick.MAP_VERTEX, column.getIndex(), position);
                }
            }
        }
        for (let i = 0; i < this.modelVertices.size(); i++) {
            const distance = DoomMapVertexPicker.squaredDistance(
                cameraRef,
                this.modelVertices.get(i).getPosition(),
                x,
                y,
            );
            if (distance < nearest) {
                nearest = distance;
                picked = this.modelVertices.get(i);
            }
        }
        return picked;
    }

    /// BORROW: `cameraRef`: valid during the call
    private static squaredDistance(cameraRef: Camera, position: Vector3Dd, x: number, y: number): number {
        const pixel = cameraRef.projectPoint(position);
        if (pixel === null) {
            return Number.MAX_VALUE;
        }
        return (pixel.x() - x) * (pixel.x() - x) + (pixel.y() - y) * (pixel.y() - y);
    }
}
