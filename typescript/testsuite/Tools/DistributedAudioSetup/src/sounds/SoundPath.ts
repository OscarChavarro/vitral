import type { SoundEntry } from "./SoundEntry";

/** The path of a sound in its folder, which has one character for each byte of its name in the disk */
export class SoundPath {
    private constructor() {}

    /** @returns the whole path, to be read */
    public static textOf(path: string): string {
        return path.split("/").map(SoundPath.decoded).join("/");
    }

    /** @returns the name of its file, to be read */
    public static nameOf(path: string): string {
        return SoundPath.decoded(path.substring(path.lastIndexOf("/") + 1));
    }

    /** @param size bytes of the file, or null when it is not in the folder */
    public static entryOf(path: string, size: number | null): SoundEntry {
        return { name: SoundPath.nameOf(path), path, isFolder: false, size: size ?? 0, isLost: size === null };
    }

    /** A name that is not UTF-8 stays with a character for each byte */
    private static decoded(name: string): string {
        try {
            const bytes = Uint8Array.from(name, (letter) => letter.charCodeAt(0));
            return new TextDecoder("utf-8", { fatal: true }).decode(bytes);
        } catch {
            return name;
        }
    }
}
