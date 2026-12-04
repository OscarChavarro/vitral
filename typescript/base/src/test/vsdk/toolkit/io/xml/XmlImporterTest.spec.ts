import { describe, expect, it } from "vitest";
import { NullPointerException } from "java/lang/NullPointerException.js";
import { XmlImporter } from "vsdk/toolkit/io/xml/XmlImporter.js";

describe("XmlImporterTest", () => {
    it("preserves source byte offsets, non-tag spans and the closed flag", () => {
        // Action
        const nodes = new XmlImporter().importFromLine("  <item label='niño' flag=\"ok\" /><next>text</next>tail");

        // Assert
        expect(nodes.toArray().map((node) => [node.toString(), node.getSourceStart(), node.getSourceEnd()])).toEqual([
            ["_NOTAG_: content=  ", 0, 1],
            ["item: label=niño, flag=ok", 2, 33],
            ["next", 34, 39],
            ["_NOTAG_: content=text", 40, 43],
            ["/next", 44, 50],
        ]);
        expect(nodes.get(0).isEmpty()).toBe(true);
        expect(nodes.get(1).isClosed()).toBe(true);

        // Action
        const value = nodes.get(1).value("label");

        // Assert
        expect(value).toBe("niño");
    });

    it("keeps a partially read tag and rejects an empty tag like Java", () => {
        // 1. Arrange
        const importer = new XmlImporter();

        // Action
        const node = importer.importFromLine("<a x='é'").get(0);

        // Assert
        expect(node.toString()).toBe("a: x=é");
        expect(node.getSourceEnd()).toBe(8);

        // Action / Assert
        expect(() => importer.importFromLine("<>")).toThrow(NullPointerException);
    });
});
