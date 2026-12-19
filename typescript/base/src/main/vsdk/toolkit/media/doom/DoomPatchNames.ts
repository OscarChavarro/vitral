import { ArrayList } from "../../../../java/util/ArrayList.js";

/**
The names of the patches of the walls (the PNAMES lump of the Doom engine): the number of patches, an unsigned
integer of 32 bits, and that many names of NAME_SIZE characters, a shorter one ended by null characters. Each name is
the one of a lump, in capitals or not, and the patches of the textures of TEXTURE1 and TEXTURE2 say it by its place
here (DoomPatchPlacement).
*/
export class DoomPatchNames {
    /// The characters of each name
    public static readonly NAME_SIZE = 8;

    private readonly names: ArrayList<string>;

    /**
    No names: they are given with add
    */
    public constructor() {
        this.names = new ArrayList<string>();
    }

    /**
    Adds the name of a patch after the others
    */
    public add(name: string): void {
        this.names.add(name);
    }

    /**
    Adds the names of another table after the others
    */
    public addAll(other: DoomPatchNames): void {
        this.names.addAll(other.names);
    }

    /**
    The number of patches
    */
    public getCount(): number {
        return this.names.size();
    }

    /**
    The name of a patch, from its place in the table (0 to getCount() - 1)
    */
    public getName(patch: number): string {
        return this.names.get(patch);
    }
}
