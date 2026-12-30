/* global Buffer, TextDecoder */
import { promises as fs, realpathSync } from "node:fs";

const SLASH = 0x2f;
const DOT = 0x2e;

/**
A folder of sounds, as the program shows it: its folders and the files that a browser can decode, and nothing else.

A path is relative to the folder, with one character for each byte of its name in the disk (`latin1`), because the
names of an old collection are not always UTF-8. The empty path is the folder itself. A path never leaves the folder:
the hidden names, `.` and `..` are refused, and so is a symbolic link that goes out.
*/
export class SoundFolder {
    static MEDIA_TYPES = new Map([
        ["wav", "audio/wav"],
        ["mp3", "audio/mpeg"],
        ["ogg", "audio/ogg"],
        ["oga", "audio/ogg"],
        ["opus", "audio/ogg"],
        ["flac", "audio/flac"],
        ["m4a", "audio/mp4"],
        ["aac", "audio/aac"],
    ]);

    /** The folders that are read to know whether one has sounds; after them, it is shown without knowing it */
    static MAXIMUM_FOLDERS_LOOKED = 200;

    /** @param {string} root the folder, which exists */
    constructor(root) {
        this.root = realpathSync(root, "latin1");
    }

    /** The type of a sound from its extension, or null when it is not a sound */
    static mediaTypeOf(name) {
        const point = name.lastIndexOf(".");
        return SoundFolder.MEDIA_TYPES.get(name.substring(point + 1).toLowerCase()) ?? null;
    }

    /** The name as text: UTF-8, or the characters of its bytes when it is not */
    static textOf(name) {
        try {
            return new TextDecoder("utf-8", { fatal: true }).decode(Buffer.from(name, "latin1"));
        } catch {
            return name;
        }
    }

    /**
    The folders and the sounds of a folder: the folders first, each group by name. A folder without sounds inside,
    also in its own folders, is left out.
    @returns {Promise<{name: string, path: string, isFolder: boolean, size: number}[]>}
    */
    async list(path) {
        const folder = await this.resolve(path);
        const entries = await fs.readdir(Buffer.from(folder, "latin1"), { encoding: "latin1", withFileTypes: true });
        const described = await Promise.all(entries.map((entry) => this.#describe(path, entry.name)));
        const text = new Intl.Collator("en", { numeric: true });
        return described
            .filter((entry) => entry !== null)
            .sort((a, b) => (a.isFolder === b.isFolder ? text.compare(a.name, b.name) : a.isFolder ? -1 : 1));
    }

    /**
    The file of a sound, to be read.
    @returns {Promise<{file: Buffer, size: number, mediaType: string}>}
    */
    async find(path) {
        const mediaType = SoundFolder.mediaTypeOf(path);
        const file = Buffer.from(await this.resolve(path), "latin1");
        const status = await fs.stat(file);
        if (mediaType === null || !status.isFile()) {
            throw new Error("Not a sound");
        }
        return { file, size: status.size, mediaType };
    }

    /** The place in the disk of a path; it is rejected when the path is not in the folder */
    async resolve(path) {
        const bytes = Buffer.from(path, "latin1");
        if (bytes.includes(0) || bytes[0] === SLASH) {
            throw new Error("Wrong path");
        }
        for (let i = 0; i < bytes.length; i++) {
            if (bytes[i] === DOT && (i === 0 || bytes[i - 1] === SLASH)) {
                throw new Error("Wrong path");
            }
        }
        const place = await fs.realpath(Buffer.from(this.root + "/" + path, "latin1"), "latin1");
        if (place !== this.root && !place.startsWith(this.root === "/" ? "/" : this.root + "/")) {
            throw new Error("The path is out of the folder");
        }
        return place;
    }

    async #describe(folderPath, name) {
        if (name.startsWith(".")) {
            return null;
        }
        const path = folderPath === "" ? name : folderPath + "/" + name;
        try {
            const place = await this.resolve(path);
            const status = await fs.stat(Buffer.from(place, "latin1"));
            const isFolder = status.isDirectory();
            const isShown = isFolder
                ? await this.#mayHaveSounds(place)
                : status.isFile() && SoundFolder.mediaTypeOf(name) !== null;
            return isShown
                ? { name: SoundFolder.textOf(name), path, isFolder, size: isFolder ? 0 : status.size }
                : null;
        } catch {
            // A broken link, a link that goes out, or a folder of other user
            return null;
        }
    }

    /** False only when the folder was looked into whole, without its links, and has no sound */
    async #mayHaveSounds(place) {
        const pending = [place];
        for (let looked = 0; pending.length > 0; looked++) {
            if (looked === SoundFolder.MAXIMUM_FOLDERS_LOOKED) {
                return true;
            }
            const folder = pending.shift();
            let entries;
            try {
                entries = await fs.readdir(Buffer.from(folder, "latin1"), { encoding: "latin1", withFileTypes: true });
            } catch {
                continue;
            }
            for (const entry of entries) {
                if (entry.name.startsWith(".")) {
                    continue;
                }
                if (entry.isDirectory()) {
                    pending.push(folder + "/" + entry.name);
                } else if (SoundFolder.mediaTypeOf(entry.name) !== null) {
                    return true;
                }
            }
        }
        return false;
    }
}
