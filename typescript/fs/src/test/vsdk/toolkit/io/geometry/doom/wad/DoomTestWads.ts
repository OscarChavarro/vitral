// Translation of cpp/base/src/test/vsdk/toolkit/io/geometry/doom/wad/DoomTestWads.h
import * as fs from "node:fs";
import { FilePersistenceElement } from "../../../../../../../main/vsdk/toolkit/io/FilePersistenceElement.js";
import { VITRAL_REPOSITORY_ROOT } from "../../../../ReaderTestPaths.js";

/**
The WAD files that the tests read, in the folder etc/wad of the repository, where the user copies them: VITRAL does
not distribute any. They are doom.wad, the IWAD of The Ultimate Doom, and doomShareware.wad, freedoom1.wad of
Freedoom (https://freedoom.github.io/) renamed. A test that does not find its WAD file is skipped, with a message
that says where to copy it.

`open` stands for the C++ `FilePersistenceElement::open`, which gives null
for a file that is not there, where the TypeScript one throws.
*/
export class DoomTestWads {
    /**
    The folder of the WAD files of the tests, etc/wad of the repository
    */
    public static folder(): string {
        return VITRAL_REPOSITORY_ROOT + "/etc/wad";
    }

    /**
    The path of a WAD file of the tests
    */
    public static pathOf(fileName: string): string {
        return DoomTestWads.folder() + "/" + fileName;
    }

    /**
    The message of a test skipped because its WAD file is not there
    */
    public static notFound(fileName: string): string {
        return (
            DoomTestWads.pathOf(fileName) +
            " not found: copy your WAD files (doom.wad of The Ultimate Doom; doomShareware.wad, " +
            "which is freedoom1.wad of Freedoom) to the folder " +
            DoomTestWads.folder() +
            " to run this test"
        );
    }

    /**
    The file of a path open to read, or null when it is not there
    */
    public static open(path: string): FilePersistenceElement | null {
        if (!fs.existsSync(path)) {
            return null;
        }
        return FilePersistenceElement.open(path, "read");
    }
}
