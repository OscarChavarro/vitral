/** An entry of the folder of sounds, as `server/SoundFolder.mjs` gives it */
export interface SoundEntry {
    readonly name: string;
    /** The path in the folder of sounds, which identifies the entry */
    readonly path: string;
    readonly isFolder: boolean;
    /** Bytes of a file, 0 for a folder */
    readonly size: number;
    /** A source has it, and it is not in the folder */
    readonly isLost?: boolean;
}
