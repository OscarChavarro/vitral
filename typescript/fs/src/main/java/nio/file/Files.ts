import * as fs from "node:fs";
import { IOException } from "@vitral/base/java/io/IOException";
import type { Path } from "./Path.js";

/** Node-only TypeScript port of the part of `java.nio.file.Files` used by VITRAL. */
export class Files {
    private constructor() {}

    /**
    Reads a whole UTF-8 text file.
    @throws IOException if the file could not be read or is not UTF-8 text
    */
    public static readString(path: Path): string {
        let bytes: Uint8Array;
        try {
            bytes = fs.readFileSync(Files.systemName(path));
        } catch (error) {
            throw Files.forNodeError(path, error);
        }
        try {
            return new TextDecoder("utf-8", { fatal: true, ignoreBOM: true }).decode(bytes);
        } catch {
            // Java's MalformedInputException
            throw new IOException(path.toString() + ": malformed input");
        }
    }

    /**
    Deletes a file, a symbolic link (not its target) or an empty directory.
    @return false if the file did not exist
    @throws IOException if the file could not be deleted
    */
    public static deleteIfExists(path: Path): boolean {
        const name = Files.systemName(path);
        try {
            if (fs.lstatSync(name).isDirectory()) {
                fs.rmdirSync(name);
            } else {
                fs.unlinkSync(name);
            }
            return true;
        } catch (error) {
            if ((error as { code?: string }).code === "ENOENT") {
                return false;
            }
            throw Files.forNodeError(path, error);
        }
    }

    /** As in Java, the empty path is the current directory. */
    private static systemName(path: Path): string {
        const name = path.toString();
        return name.length === 0 ? "." : name;
    }

    /** The message of the JDK: the path, followed by the reason when the class of its exception does not tell it. */
    private static forNodeError(path: Path, error: unknown): IOException {
        const name = path.toString();
        switch ((error as { code?: string }).code) {
            case "ENOENT": // NoSuchFileException
            case "EACCES": // AccessDeniedException
            case "ENOTEMPTY": // DirectoryNotEmptyException
                return new IOException(name);
            case "EISDIR":
                return new IOException("Is a directory");
            case "ENOTDIR":
                return new IOException(name + ": Not a directory");
            default:
                return new IOException(name + ": " + (error instanceof Error ? error.message : String(error)));
        }
    }
}
