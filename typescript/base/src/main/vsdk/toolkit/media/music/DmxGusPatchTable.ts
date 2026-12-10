import { ArrayList } from "../../../../java/util/ArrayList.js";
import type { DmxGusPatch } from "./DmxGusPatch.js";

/**
The table of patches of the Gravis UltraSound of DMX (the DMXGUS lump), in the order of its lines
*/
export class DmxGusPatchTable {
    private readonly patches: ArrayList<DmxGusPatch>;

    public constructor(inPatches: ArrayList<DmxGusPatch>) {
        this.patches = new ArrayList<DmxGusPatch>(inPatches);
    }

    public getCount(): number {
        return this.patches.size();
    }

    public getPatch(index: number): DmxGusPatch {
        return this.patches.get(index);
    }

    /**
    The index of the first line of the instrument, or -1 when the table does not have it
    */
    public find(instrument: number): number {
        for (let i = 0; i < this.getCount(); i++) {
            if (this.patches.get(i).getInstrument() === instrument) {
                return i;
            }
        }
        return -1;
    }
}
