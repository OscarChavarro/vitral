import { ArrayList } from "../../../../java/util/ArrayList.js";
import type { DoomMapDynamicState } from "../../environment/geometry/doom/DoomMapDynamicState.js";

/**
The groups in which a renderer splits the meshes of the surfaces of a map,
so that it builds again only what changes: group 0 holds the sectors that do
not move, and each sector that may move has a group of its own (1, 2, ...).
It follows the versions of the sectors in a DoomMapDynamicState: a sector
that changes without a group of its own gets one.
*/
export class DoomSectorMeshGroups {
    // The group of each sector
    private readonly groupOf: ArrayList<number>;
    private groupCount: number;
    // The version of each sector at the last update
    private readonly versions: ArrayList<number>;

    /**
    A group for each sector that may move (the flags of movable, as the specials of a game say), at the versions of
    the state
    */
    public constructor(state: DoomMapDynamicState, movable: ArrayList<boolean>) {
        this.groupOf = new ArrayList<number>();
        this.groupCount = 1;
        this.versions = new ArrayList<number>();
        for (let i = 0; i < state.getSectorCount(); i++) {
            this.versions.add(state.getVersion(i));
            if (i < movable.size() && movable.get(i)) {
                this.groupOf.add(this.groupCount);
                this.groupCount++;
            } else {
                this.groupOf.add(0);
            }
        }
    }

    public getGroupCount(): number {
        return this.groupCount;
    }

    public getGroupOf(sector: number): number {
        return this.groupOf.get(sector);
    }

    /**
    Takes the versions of the state: adds to changed the sectors whose version
    changed since the last update, and returns true when one of them got a
    group of its own (then the surfaces of every group may have moved)
    */
    public update(state: DoomMapDynamicState, changed: ArrayList<number>): boolean {
        let regrouped = false;
        for (let i = 0; i < state.getSectorCount(); i++) {
            if (state.getVersion(i) === this.versions.get(i)) {
                continue;
            }
            this.versions.set(i, state.getVersion(i));
            changed.add(i);
            if (this.groupOf.get(i) === 0) {
                // A sector that was not expected to change
                this.groupOf.set(i, this.groupCount);
                this.groupCount++;
                regrouped = true;
            }
        }
        return regrouped;
    }
}
