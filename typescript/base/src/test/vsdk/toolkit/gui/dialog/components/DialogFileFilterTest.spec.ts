import { describe, expect, it } from "vitest";
import { DialogFileFilter } from "vsdk/toolkit/gui/dialog/components/DialogFileFilter.js";

/** Translation of `java/base/src/test/vsdk/toolkit/gui/dialog/components/DialogFileFilterTest.java`. */
describe("DialogFileFilterTest", () => {
    it("given_suffixInAnyCase_when_filteringPaths_then_acceptsTheFilesWithItAndTheDirectories", () => {
        // 1. Arrange
        const filter = new DialogFileFilter("OBJ", "obj Alias/Wavefront text mesh");

        // Action
        const accepted1 = filter.accepts("/a/b/model.Obj", false);
        const accepted2 = filter.accepts("/a/b/folder", true);
        const accepted3 = filter.accepts("/a/b/model.ply", false);
        const accepted4 = filter.accepts("/a/b/obj", false);
        // A name that only has the suffix or ends with the dot is not accepted
        const accepted5 = filter.accepts(".obj", false);
        const accepted6 = filter.accepts("model.", false);
        const description = filter.description();

        // Assert
        expect(accepted1).toBe(true);
        expect(accepted2).toBe(true);
        expect(accepted3).toBe(false);
        expect(accepted4).toBe(false);
        expect(accepted5).toBe(false);
        expect(accepted6).toBe(false);
        expect(description).toBe("obj Alias/Wavefront text mesh (*.obj)");
    });
});
