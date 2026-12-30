import type { SoundEntry } from "./SoundEntry";

/** A sound inside the data of a drag of the page */
export class SoundDrag {
    private static readonly TYPE = "application/x-vitral-sound";

    private constructor() {}

    public static write(data: DataTransfer, sound: SoundEntry): void {
        data.setData(SoundDrag.TYPE, JSON.stringify(sound));
        data.setData("text/plain", sound.name);
        data.effectAllowed = "copy";
    }

    /** Whether a drag has a sound; what it is can only be read when it is dropped */
    public static hasSound(data: DataTransfer | null): boolean {
        return data !== null && data.types.includes(SoundDrag.TYPE);
    }

    public static read(data: DataTransfer): SoundEntry {
        return JSON.parse(data.getData(SoundDrag.TYPE)) as SoundEntry;
    }
}
