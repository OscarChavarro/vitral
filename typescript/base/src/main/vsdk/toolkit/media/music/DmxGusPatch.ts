/**
A line of the table of patches of the Gravis UltraSound of DMX (the DMXGUS lump): an instrument (the General MIDI
programs, then 128 plus the note of each percussion), the instrument whose patch plays it with each amount of
memory of the card (256, 512, 768 and 1024 KB), and the name of its patch

Without arguments, the instrument 0 played by itself without a name, for the lists.
*/
export class DmxGusPatch {
    /// The amounts of memory of the card
    public static readonly MEMORY_SIZES = 4;
    /// The first instrument of the percussion: 128 plus the note
    public static readonly FIRST_PERCUSSION = 128;

    private readonly instrument: number;
    private readonly patches: Int32Array;
    private readonly name: string;

    public constructor(inInstrument = 0, inPatches: ArrayLike<number> | null = null, inName = "") {
        this.instrument = inInstrument;
        this.patches = new Int32Array(DmxGusPatch.MEMORY_SIZES);
        this.name = inName;
        if (inPatches !== null) {
            for (let i = 0; i < DmxGusPatch.MEMORY_SIZES; i++) {
                this.patches[i] = inPatches[i]!;
            }
        }
    }

    public getInstrument(): number {
        return this.instrument;
    }

    /**
    The instrument whose patch plays this one with the memory memorySize: 0 for 256 KB to 3 for 1024 KB
    */
    public getPatch(memorySize: number): number {
        return this.patches[memorySize]!;
    }

    /**
    The name of the patch file, without its extension
    */
    public getName(): string {
        return this.name;
    }
}
