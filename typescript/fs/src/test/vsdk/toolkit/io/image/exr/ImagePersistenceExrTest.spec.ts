import * as fs from "node:fs";
import * as os from "node:os";
import * as path from "node:path";
import { afterEach, beforeEach, describe, expect, it } from "vitest";
import { File } from "../../../../../../main/java/io/File.js";
import { ImagePersistence } from "../../../../../../main/vsdk/toolkit/io/image/ImagePersistence.js";

// The tests of the C++ port for the files that need the library of OpenEXR are
// not here, as this port does not have it.

describe("ImagePersistenceExrTest", () => {
    let temporary: string;

    beforeEach(() => {
        temporary = fs.mkdtempSync(path.join(os.tmpdir(), "vitralExr"));
    });

    afterEach(() => {
        fs.rmSync(temporary, { recursive: true, force: true });
    });

    it("given files that are not exr when imported then there is no image", () => {
        // 1. Arrange
        fs.writeFileSync(path.join(temporary, "wrong.exr"), "This is not a picture");

        // Action
        const wrong = ImagePersistence.importRGBAHDR(new File(path.join(temporary, "wrong.exr")));
        const missing = ImagePersistence.importRGBAHDR(new File(path.join(temporary, "missing.exr")));
        const other = ImagePersistence.importRGBAHDR(new File(path.join(temporary, "other.png")));

        // Assert
        expect(wrong).toBeNull();
        expect(missing).toBeNull();
        expect(other).toBeNull();
    });
});
