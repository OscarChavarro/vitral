import * as fs from "node:fs";
import * as os from "node:os";
import * as path from "node:path";
import { describe, expect, it } from "vitest";
import { FilePersistenceElement } from "vsdk/toolkit/io/FilePersistenceElement.js";
import { MgfError } from "vsdk/toolkit/io/geometry/mgf/MgfError.js";
import { MgfReader } from "vsdk/toolkit/io/geometry/mgf/MgfReader.js";
import { MgfReaderConfiguration } from "vsdk/toolkit/io/geometry/mgf/MgfReaderConfiguration.js";
import { MgfFileIncludeResolver } from "../../../../../../main/vsdk/toolkit/io/geometry/mgf/MgfFileIncludeResolver.js";
import { MgfSceneRecord } from "../../../../../../../../base/src/test/vsdk/toolkit/io/geometry/mgf/MgfReaderTestSupport.js";
import { VITRAL_REPOSITORY_ROOT } from "../../../ReaderTestPaths.js";

function ofText(text: string): FilePersistenceElement {
    return FilePersistenceElement.ofBytes(new TextEncoder().encode(text));
}

/**
TypeScript port note: the other cases of this test are in `@vitral/base`; this
one reads files.
*/
describe("MgfReaderErrorsTest", () => {
    // Included files are found beside the one that includes them
    it("IncludesFromFiles", () => {
        const folder = fs.mkdtempSync(path.join(os.tmpdir(), "mgf"));
        try {
            const part = folder + "/part.mgf";
            fs.writeFileSync(part, "v a =\n p 0 0 0\nv b =\n p 1 0 0\nv c =\n p 0 1 0\nf a b c\n");
            const files = new MgfFileIncludeResolver();
            const main = folder + "/main.mgf";
            const scene = new MgfSceneRecord();
            const read = (record: MgfSceneRecord): number =>
                MgfReader.read(ofText("i part.mgf\n"), main, files, new MgfReaderConfiguration(), record);
            const found = read(scene);
            fs.rmSync(part);
            const missing = read(new MgfSceneRecord());

            expect(found).toBe(MgfError.MGF_OK);
            expect(scene.faces).toHaveLength(1);
            expect(missing).toBe(MgfError.MGF_ERROR_CAN_NOT_OPEN_INPUT_FILE);

            // A gzip file is read inflated
            const compressed = files.open(VITRAL_REPOSITORY_ROOT + "/etc/geometry/vrml/earth.wrl.gz")!;
            const first = new Uint8Array(1);
            compressed.readBytes(first, 0, first.length);
            compressed.close();
            expect(first[0]).toBe("#".charCodeAt(0));
        } finally {
            fs.rmSync(folder, { recursive: true });
        }
    });
});
