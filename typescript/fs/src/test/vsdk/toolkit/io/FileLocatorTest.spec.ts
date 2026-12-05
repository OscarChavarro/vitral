import * as fs from "node:fs";
import * as os from "node:os";
import * as path from "node:path";
import { afterEach, beforeEach, describe, expect, it } from "vitest";
import { File } from "../../../../main/java/io/File";
import { FileLocator } from "../../../../main/vsdk/toolkit/io/FileLocator";

// Files found by their name or in the folders of the search paths.

describe("FileLocatorTest", () => {
    let temporary = "";

    beforeEach(() => {
        temporary = fs.mkdtempSync(path.join(os.tmpdir(), "vitral-"));
    });

    afterEach(() => {
        fs.rmSync(temporary, { recursive: true, force: true });
    });

    function folder(name: string): string {
        const created = path.join(temporary, name);
        fs.mkdirSync(created);
        return created;
    }

    it("given_searchPaths_when_locatingAFile_then_givesItInTheFirstFolderThatHasIt", () => {
        // 1. Arrange
        const empty = folder("empty");
        const first = folder("first");
        const second = folder("second");
        fs.writeFileSync(path.join(first, "mfile.txt"), "x");
        fs.writeFileSync(path.join(second, "mfile.txt"), "x");
        const locator = new FileLocator();
        locator.addSearchPath(empty);
        locator.addSearchPath(first);
        locator.addSearchPath(second);

        // Action
        const located = locator.locate("mfile.txt");
        const missing = locator.locate("nofile.txt");

        // Assert
        expect(locator.getSearchPaths().size()).toBe(3);
        expect(located!.getPath().toString()).toBe(first + File.separator + "mfile.txt");
        expect(missing).toBeNull();
    });

    it("given_readableName_when_locating_then_givesItWithoutSearching", () => {
        // 1. Arrange
        const searched = folder("folder");
        const file = path.join(temporary, "mfile.txt");
        fs.writeFileSync(file, "x");
        fs.writeFileSync(path.join(searched, "mfile.txt"), "x");
        const locator = new FileLocator();
        locator.addSearchPath(searched);

        // Action
        const located = locator.locate(file);

        // Assert
        expect(located!.getPath().toString()).toBe(file);
    });

    it("given_clearedSearchPaths_when_locatingAFileOfThem_then_givesNull", () => {
        // 1. Arrange
        const searched = folder("folder");
        fs.writeFileSync(path.join(searched, "mfile.txt"), "x");
        const locator = new FileLocator();
        locator.addSearchPath(searched);

        // Action
        locator.clearSearchPaths();
        const located = locator.locate("mfile.txt");

        // Assert
        expect(locator.getSearchPaths().size()).toBe(0);
        expect(located).toBeNull();
    });
});
