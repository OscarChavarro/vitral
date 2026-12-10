import { ArrayList } from "../../../../../../java/util/ArrayList.js";
import type { WadLump } from "./WadLump.js";

/**
The directory of a WAD file, the archive of the games of the Doom engine: its
type and its lumps, in the order of the file.
*/
export class WadDirectory {
    // "IWAD" (the data of a game) or "PWAD" (a patch over it)
    private readonly identification: string;
    private readonly lumps: ArrayList<WadLump>;

    public constructor(inIdentification = "", inLumps: ArrayList<WadLump> = new ArrayList<WadLump>()) {
        this.identification = inIdentification;
        this.lumps = new ArrayList<WadLump>(inLumps);
    }

    public getIdentification(): string {
        return this.identification;
    }

    public getLumpCount(): number {
        return this.lumps.size();
    }

    public getLump(index: number): WadLump {
        return this.lumps.get(index);
    }

    /**
    The index of the last lump with the name, case ignored, as the games
    look for a lump: a later lump replaces an earlier one. -1 if none.
    */
    public findLump(name: string): number {
        for (let i = this.getLumpCount() - 1; i >= 0; i--) {
            if (this.lumps.get(i).getName().toUpperCase() === name.toUpperCase()) {
                return i;
            }
        }
        return -1;
    }
}
