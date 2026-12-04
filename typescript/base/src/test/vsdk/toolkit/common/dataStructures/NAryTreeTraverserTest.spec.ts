import { describe, expect, it } from "vitest";
import { NAryTreeTraverser } from "vsdk/toolkit/common/dataStructures/NAryTreeTraverser.js";

describe("NAryTreeTraverserTest", () => {
    it("formats traversal headers", () => {
        // 1. Arrange
        class T extends NAryTreeTraverser {
            public start() {}
            public end() {}
            public visit() {}
            public header(level: number) {
                return this.formatHeader(level);
            }
        }

        const t = new T();

        // Action
        const headers = [t.header(1), t.header(2), t.header(3), t.header(5)];

        // Assert
        expect(headers).toEqual(["", "  - ", "      . ", "          "]);
    });
});
